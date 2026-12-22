#include <binary_formatter.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- Мини-фреймворк ---------- */

static int checks_failed = 0;

static int check_impl(int ok, const char *expr, const char *ctx, int line)
{
    if (!ok)
    {
        fprintf(stderr, "  line %d [%s]: %s\n", line, ctx, expr);
        checks_failed++;
    }
    return ok;
}

/* CHECK фиксирует ошибку и идёт дальше, REQUIRE прерывает тест через cleanup */
#define CHECK(cond, ctx) check_impl(!!(cond), #cond, (ctx), __LINE__)
#define REQUIRE(cond, ctx)      \
    do                          \
    {                           \
        if (!CHECK(cond, ctx))  \
            goto cleanup;       \
    } while (0)

/* ---------- Сигнатуры десериализаторов библиотеки (менять только здесь) ---------- */

static int de_greetings(const unsigned char *data, size_t len, GreetingsPacket *out)
{
    return de_greetings_packet(data, len, out);
}

static int de_redirect(const unsigned char *data, size_t len, RedirectPacket *out, unsigned char **inner, size_t *inner_len_out)
{
    return de_redirect_packet(data, len, out, inner, inner_len_out);
}

/* ---------- Пакет со всеми примитивами ---------- */

typedef struct
{
    uint8_t f1;
    int8_t f2;
    char *text;
    uint16_t f3;
    int16_t f4;
    uint32_t f5;
    int32_t f6;
    uint64_t f7;
    float f8;
    double f9;
} TestPacket;

static unsigned char *ser_test_packet(const TestPacket *pk, size_t *out_size)
{
    if (out_size == NULL)
        return NULL;
    *out_size = 0;
    if (pk == NULL)
        return NULL;

    Writer w = writer_new();
    w_tag(&w, "TestPacket");
    w_u8(&w, pk->f1);
    w_i8(&w, pk->f2);
    w_str(&w, pk->text);
    w_u16(&w, pk->f3);
    w_i16(&w, pk->f4);
    w_u32(&w, pk->f5);
    w_i32(&w, pk->f6);
    w_u64(&w, pk->f7);
    w_f32(&w, pk->f8);
    w_f64(&w, pk->f9);
    return w_finish(&w, out_size);
}

static void free_test_packet(TestPacket *pk)
{
    if (pk == NULL)
        return;
    free(pk->text);
    pk->text = NULL;
}

static int de_test_packet(const unsigned char *data, size_t len, TestPacket *pk)
{
    if (pk == NULL)
        return -1;
    memset(pk, 0, sizeof *pk);
    if (data == NULL)
        return -1;

    Reader r = reader_new(data, len);
    r_tag(&r, "TestPacket");
    r_u8(&r, &pk->f1);
    r_i8(&r, &pk->f2);
    r_str(&r, &pk->text);
    r_u16(&r, &pk->f3);
    r_i16(&r, &pk->f4);
    r_u32(&r, &pk->f5);
    r_i32(&r, &pk->f6);
    r_u64(&r, &pk->f7);
    r_f32(&r, &pk->f8);
    r_f64(&r, &pk->f9);

    if (r.error || r.pos != r.size)
    {
        free_test_packet(pk);
        return -1;
    }
    return 0;
}

/* ---------- Тесты ---------- */

static void roundtrip_test_packet(const char *name, const TestPacket *in)
{
    unsigned char *buf = NULL, *again = NULL;
    size_t size = 0, again_size = 0;
    TestPacket out = {0};

    buf = ser_test_packet(in, &size);
    REQUIRE(buf != NULL, name);
    CHECK(size > 0, name);
    REQUIRE(de_test_packet(buf, size, &out) == 0, name);

    CHECK(out.f1 == in->f1, name);
    CHECK(out.f2 == in->f2, name);
    CHECK(out.f3 == in->f3, name);
    CHECK(out.f4 == in->f4, name);
    CHECK(out.f5 == in->f5, name);
    CHECK(out.f6 == in->f6, name);
    CHECK(out.f7 == in->f7, name);
    /* float и double сравниваем побитово: иначе NaN и -0.0 не проверить */
    CHECK(memcmp(&out.f8, &in->f8, sizeof out.f8) == 0, name);
    CHECK(memcmp(&out.f9, &in->f9, sizeof out.f9) == 0, name);
    REQUIRE(out.text != NULL, name);
    CHECK(strcmp(out.text, in->text) == 0, name);

    /* повторная сериализация должна давать те же байты */
    again = ser_test_packet(&out, &again_size);
    REQUIRE(again != NULL, name);
    REQUIRE(again_size == size, name);
    CHECK(memcmp(buf, again, size) == 0, name);

cleanup:
    free_test_packet(&out);
    free(again);
    free(buf);
}

static void test_primitives_roundtrip(void)
{
    static char long_text[4097], huge_text[60001];
    memset(long_text, 'a', sizeof long_text - 1);
    memset(huge_text, 'b', sizeof huge_text - 1);

    const struct
    {
        const char *name;
        TestPacket pk;
    } cases[] = {
        {"typical", {0xA5, -42, "hello", 0x1234, -1234, 0x5678, -2345, 0x0123456789ABCDEFULL, 3.14f, 2.718281828}},
        {"zeros, empty string", {0, 0, "", 0, 0, 0, 0, 0, 0.0f, 0.0}},
        {"max values", {UINT8_MAX, INT8_MAX, "x", UINT16_MAX, INT16_MAX, UINT32_MAX, INT32_MAX, UINT64_MAX, FLT_MAX, DBL_MAX}},
        {"min values", {0, INT8_MIN, "x", 0, INT16_MIN, 0, INT32_MIN, 0, -FLT_MAX, -DBL_MAX}},
        {"negative zero", {.text = "x", .f8 = -0.0f, .f9 = -0.0}},
        {"denormals", {.text = "x", .f8 = FLT_TRUE_MIN, .f9 = DBL_TRUE_MIN}},
        {"infinity", {.text = "x", .f8 = INFINITY, .f9 = -INFINITY}},
        {"nan", {.text = "x", .f8 = NAN, .f9 = NAN}},
        {"control chars", {.text = "not \b\b\b\breally\n\t\x01 text"}},
        {"utf-8", {.text = "Привет, мир 👋"}},
        {"long string", {.text = long_text}},
        {"near 64K limit", {.text = huge_text}},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++)
        roundtrip_test_packet(cases[i].name, &cases[i].pk);
}

/* Длина пакета лежит в uint16_t: то, что не влезает, сериализоваться не должно */
static void test_oversized_packet(void)
{
    static char text[70001];
    memset(text, 'a', sizeof text - 1);
    TestPacket in = {.text = text};
    size_t size = 0;

    unsigned char *buf = ser_test_packet(&in, &size);
    CHECK(buf == NULL, __func__);
    free(buf);
}

/* Формат float/double задан явно, поэтому проверяем сами байты */
static void test_float_wire_format(void)
{
    static const unsigned char f32_one[] = {0x00, 0x00, 0x80, 0x3F};
    static const unsigned char f64_minus_two[] = {0, 0, 0, 0, 0, 0, 0x00, 0xC0};
    size_t size = 0;

    Writer w = writer_new();
    w_f32(&w, 1.0f);
    w_f64(&w, -2.0);
    unsigned char *buf = w_finish(&w, &size);
    REQUIRE(buf != NULL, __func__);
    REQUIRE(size == 2 + sizeof f32_one + sizeof f64_minus_two, __func__);
    CHECK(memcmp(buf + 2, f32_one, sizeof f32_one) == 0, __func__);
    CHECK(memcmp(buf + 6, f64_minus_two, sizeof f64_minus_two) == 0, __func__);

cleanup:
    free(buf);
}

static void test_invalid_arguments(void)
{
    TestPacket in = {.text = "x"};
    TestPacket out;
    size_t size = 123;

    CHECK(ser_test_packet(NULL, &size) == NULL, __func__);
    CHECK(size == 0, __func__);
    CHECK(ser_test_packet(&in, NULL) == NULL, __func__);
    CHECK(de_test_packet(NULL, 0, &out) == -1, __func__);
    CHECK(de_test_packet((const unsigned char *)"", 1, NULL) == -1, __func__);
}

static void test_wrong_packet_type(void)
{
    GreetingsPacket greetings = {.name = "abc"};
    TestPacket test = {.text = "abc"};
    size_t greetings_size = 0, test_size = 0;
    unsigned char *greetings_buf = ser_greetings_packet(&greetings, &greetings_size);
    unsigned char *test_buf = ser_test_packet(&test, &test_size);
    REQUIRE(greetings_buf != NULL, __func__);
    REQUIRE(test_buf != NULL, __func__);

    TestPacket test_out;
    CHECK(de_test_packet(greetings_buf, greetings_size, &test_out) != 0, __func__);
    free_test_packet(&test_out);

    GreetingsPacket greetings_out = {0};
    int rc = de_greetings(test_buf, test_size, &greetings_out);
    CHECK(rc != 0, __func__);
    if (rc == 0)
        free_greetings_packet(&greetings_out);

cleanup:
    free(greetings_buf);
    free(test_buf);
}

static void roundtrip_greetings(const char *name)
{
    GreetingsPacket in = {.name = (char *)name};
    GreetingsPacket out = {0};
    size_t size = 0;
    unsigned char *buf = ser_greetings_packet(&in, &size);
    REQUIRE(buf != NULL, name);
    CHECK(size > 0, name);
    REQUIRE(de_greetings(buf, size, &out) == 0, name);

    CHECK(out.name != NULL && strcmp(out.name, name) == 0, name);
    free_greetings_packet(&out);

cleanup:
    free(buf);
}

static void test_greetings_roundtrip(void)
{
    roundtrip_greetings("abc");
    roundtrip_greetings("");
    roundtrip_greetings("Алиса");
}

static void test_redirect_roundtrip(void)
{
    GreetingsPacket greetings = {.name = "abc"};
    GreetingsPacket greetings_out = {0};
    RedirectPacket redirect_out = {0};
    unsigned char *greetings_buf = NULL, *redirect_buf = NULL, *inner = NULL;
    size_t greetings_size = 0, redirect_size = 0, redirect_inner_size;
    int redirect_ok = 0, greetings_ok = 0;

    greetings_buf = ser_greetings_packet(&greetings, &greetings_size);
    REQUIRE(greetings_buf != NULL, __func__);

    RedirectPacket redirect = {.receiver = "123", .pk = (char*)greetings_buf};
    redirect_buf = ser_redirect_packet(&redirect, &redirect_size, greetings_buf, greetings_size);
    REQUIRE(redirect_buf != NULL, __func__);
    CHECK(redirect_size > greetings_size, __func__);

    redirect_ok = de_redirect(redirect_buf, redirect_size, &redirect_out, &inner, &redirect_inner_size) == 0;
    REQUIRE(redirect_ok, __func__);
    CHECK(redirect_out.receiver != NULL && strcmp(redirect_out.receiver, "123") == 0, __func__);

    REQUIRE(inner != NULL, __func__);
    CHECK(memcmp(inner, greetings_buf, greetings_size) == 0, __func__);

    greetings_ok = de_greetings(inner, greetings_size, &greetings_out) == 0;
    REQUIRE(greetings_ok, __func__);
    CHECK(greetings_out.name != NULL && strcmp(greetings_out.name, "abc") == 0, __func__);

cleanup:
    if (greetings_ok)
        free_greetings_packet(&greetings_out);
    if (redirect_ok)
        free_redirect_packet(&redirect_out);
    free(inner);
    free(redirect_buf);
    free(greetings_buf);
}

/* ---------- Обрезанные и испорченные пакеты ---------- */

/* декодирует, освобождает результат и возвращает код ошибки */
typedef int (*DecodeFn)(const unsigned char *data, size_t len);

static int try_test_packet(const unsigned char *data, size_t len)
{
    TestPacket out;
    int rc = de_test_packet(data, len, &out);
    free_test_packet(&out);
    return rc;
}

static int try_greetings(const unsigned char *data, size_t len)
{
    GreetingsPacket out = {0};
    int rc = de_greetings(data, len, &out);
    if (rc == 0)
        free_greetings_packet(&out);
    return rc;
}

static int try_redirect(const unsigned char *data, size_t len)
{
    RedirectPacket out = {0};
    unsigned char *inner = NULL;
    size_t inner_size;
    int rc = de_redirect(data, len, &out, &inner, &inner_size);
    free(inner);
    free_redirect_packet(&out);
    return rc;
}

/* Порядок байт заголовка определяем по самому пакету */
static void set_total(unsigned char *buf, size_t old_total, size_t new_total)
{
    int le = buf[0] == (old_total & 0xFF) && buf[1] == (old_total >> 8);
    buf[le ? 0 : 1] = new_total & 0xFF;
    buf[le ? 1 : 0] = (new_total >> 8) & 0xFF;
}

/* Копия ровно на len байт, чтобы ASan поймал любое чтение за границей */
static unsigned char *clone(const unsigned char *src, size_t src_len, size_t len)
{
    unsigned char *p = calloc(len ? len : 1, 1);
    if (p == NULL)
        abort();
    memcpy(p, src, len < src_len ? len : src_len);
    return p;
}

/* strict: пакет обязан отвергаться, если длина в заголовке не совпадает с полями */
static void check_corrupted(const char *name, DecodeFn decode,
                            const unsigned char *buf, size_t size, int strict)
{
    char ctx[64];
    unsigned char *p;

    /* пакет пришёл не целиком */
    for (size_t n = 0; n < size; n++)
    {
        snprintf(ctx, sizeof ctx, "%s, received %zu", name, n);
        p = clone(buf, size, n);
        CHECK(decode(p, n) != 0, ctx);
        free(p);
    }

    /* заголовок врёт */
    const size_t bad_totals[] = {0, 1, size + 1, 0xFFFF};
    for (size_t i = 0; i < sizeof bad_totals / sizeof bad_totals[0]; i++)
    {
        snprintf(ctx, sizeof ctx, "%s, header %zu", name, bad_totals[i]);
        p = clone(buf, size, size);
        set_total(p, size, bad_totals[i]);
        CHECK(decode(p, size) != 0, ctx);
        free(p);
    }

    /* заголовок согласован с длиной, но полям не хватает байт */
    for (size_t n = 2; n < size; n++)
    {
        snprintf(ctx, sizeof ctx, "%s, cut to %zu", name, n);
        p = clone(buf, size, n);
        set_total(p, size, n);
        int rc = decode(p, n);
        if (strict)
            CHECK(rc != 0, ctx);
        free(p);
    }

    /* лишний байт внутри пакета */
    p = clone(buf, size, size + 1);
    set_total(p, size, size + 1);
    int rc = decode(p, size + 1);
    if (strict)
        CHECK(rc != 0, name);
    free(p);

    /* лишние байты после пакета (как в потоке) допустимы */
    p = clone(buf, size, size + 8);
    CHECK(decode(p, size + 8) == 0, name);
    free(p);

    /* портим по одному байту: результат любой, главное без выхода за границы */
    static const unsigned char values[] = {0x00, 0x7F, 0x80, 0xFF};
    for (size_t i = 0; i < size; i++)
        for (size_t v = 0; v < sizeof values; v++)
        {
            p = clone(buf, size, size);
            p[i] = values[v];
            (void)decode(p, size);
            free(p);
        }
}

static void test_corrupted_packets(void)
{
    TestPacket test = {.text = "abc", .f7 = 1, .f8 = 1.0f, .f9 = 1.0};
    GreetingsPacket greetings = {.name = "abc"};
    unsigned char *test_buf = NULL, *greetings_buf = NULL, *redirect_buf = NULL;
    size_t test_size = 0, greetings_size = 0, redirect_size = 0;

    test_buf = ser_test_packet(&test, &test_size);
    REQUIRE(test_buf != NULL, __func__);
    check_corrupted("test", try_test_packet, test_buf, test_size, 1);

    greetings_buf = ser_greetings_packet(&greetings, &greetings_size);
    REQUIRE(greetings_buf != NULL, __func__);
    check_corrupted("greetings", try_greetings, greetings_buf, greetings_size, 1);

    RedirectPacket redirect = {.receiver = "123", .pk = (char*)greetings_buf};
    redirect_buf = ser_redirect_packet(&redirect, &redirect_size, greetings_buf, greetings_size);
    REQUIRE(redirect_buf != NULL, __func__);
    check_corrupted("redirect", try_redirect, redirect_buf, redirect_size, 1);

cleanup:
    free(test_buf);
    free(greetings_buf);
    free(redirect_buf);
}

int main(void)
{
    static const struct
    {
        const char *name;
        void (*run)(void);
    } tests[] = {
        {"primitives roundtrip", test_primitives_roundtrip},
        {"oversized packet", test_oversized_packet},
        {"float wire format", test_float_wire_format},
        {"invalid arguments", test_invalid_arguments},
        {"wrong packet type", test_wrong_packet_type},
        {"greetings roundtrip", test_greetings_roundtrip},
        {"redirect roundtrip", test_redirect_roundtrip},
        {"corrupted packets", test_corrupted_packets},
    };
    const size_t count = sizeof tests / sizeof tests[0];
    size_t failed = 0;

    for (size_t i = 0; i < count; i++)
    {
        int before = checks_failed;
        tests[i].run();
        int ok = before == checks_failed;
        failed += !ok;
        printf("[%s] %s\n", ok ? " OK " : "FAIL", tests[i].name);
    }

    printf("\n%zu tests, %zu failed\n", count, failed);
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}