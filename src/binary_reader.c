#include "binary_reader.h"

Reader reader_new(const unsigned char *data, size_t len)
{
    Reader r = { .data = data, .size = len };
    uint16_t total = 0;

    r_u16(&r, &total);
    if (total < 2 || total > len)
        r.error = 1;
    else
        r.size = total;

    return r;
}

const unsigned char *r_take(Reader *r, size_t n)
{
    if (r->error || n > r->size - r->pos)
    {
        r->error = 1;
        return NULL;
    }
    const unsigned char *p = r->data + r->pos;
    r->pos += n;
    return p;
}

void r_u8(Reader *r, uint8_t *out)
{
    const unsigned char *p = r_take(r, 1);
    *out = p ? p[0] : 0;
}

void r_u16(Reader *r, uint16_t *out)
{
    const unsigned char *p = r_take(r, 2);
    *out = p ? (uint16_t)(p[0] | ((uint16_t)p[1] << 8)) : 0;
}

void r_u32(Reader *r, uint32_t *out)
{
    const unsigned char *p = r_take(r, 4);
    *out = p ? (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24)
             : 0;
}

void r_u64(Reader *r, uint64_t *out)
{
    uint32_t lo, hi;
    r_u32(r, &lo);
    r_u32(r, &hi);
    *out = r->error ? 0 : (uint64_t)lo | ((uint64_t)hi << 32);
}

void r_i8(Reader *r, int8_t *out)
{
    uint8_t u;
    r_u8(r, &u);
    memcpy(out, &u, sizeof *out);
}

void r_i16(Reader *r, int16_t *out)
{
    uint16_t u;
    r_u16(r, &u);
    memcpy(out, &u, sizeof *out);
}

void r_i32(Reader *r, int32_t *out)
{
    uint32_t u;
    r_u32(r, &u);
    memcpy(out, &u, sizeof *out);
}

void r_i64(Reader *r, int64_t *out)
{
    uint64_t u;
    r_u64(r, &u);
    memcpy(out, &u, sizeof *out);
}

void r_data(Reader *r, unsigned char **out, size_t *out_len)
{
    uint16_t len;
    *out = NULL;
    *out_len = 0;
    r_u16(r, &len);
    const unsigned char *p = r_take(r, len);
    if (p == NULL)
        return;
    unsigned char *d = malloc((size_t)len + 1);
    if (d == NULL)
    {
        r->error = 1;
        return;
    }
    memcpy(d, p, len);
    d[len] = 0;
    *out = d;
    *out_len = len;
}

void r_str(Reader *r, char **out)
{
    size_t len;
    r_data(r, (unsigned char **)out, &len);
}

void r_tag(Reader *r, const char *tag)
{
    size_t n = strlen(tag) + 1;
    const unsigned char *p = r_take(r, n);
    if (p && memcmp(p, tag, n) != 0)
        r->error = 1;
}