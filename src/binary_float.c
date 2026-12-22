#include <float.h>
#include <string.h>
#include "binary_float.h"

#if FLT_RADIX != 2 || FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128
#error "float is not IEEE-754 binary32"
#endif
#if DBL_MANT_DIG != 53 && DBL_MANT_DIG != 24
#error "unsupported double format"
#endif

_Static_assert(sizeof(float) == sizeof(uint32_t), "float must be 32-bit");

#if DBL_MANT_DIG == 24
/* double == float
 формат binary64 собираем вручную
*/

static uint64_t f32_to_f64_bits(uint32_t f)
{
    uint64_t sign = (uint64_t)(f >> 31) << 63;
    int16_t exp = (int16_t)((f >> 23) & 0xFF);
    uint32_t man = f & 0x7FFFFFUL;

    if (exp == 0xFF) /* inf, NaN */
        return sign | (0x7FFULL << 52) | ((uint64_t)man << 29);

    if (exp == 0)
    {
        if (man == 0) /* +0, -0 */
            return sign;
        exp = 1; /* денормализованный float: нормализуем */
        while (!(man & 0x800000UL))
        {
            man <<= 1;
            exp--;
        }
        man &= 0x7FFFFFUL;
    }
    return sign | ((uint64_t)(exp - 127 + 1023) << 52) | ((uint64_t)man << 29);
}

/* округление к ближайшему, при равенстве к чётному */
static uint32_t f64_to_f32_bits(uint64_t d)
{
    uint32_t sign = (uint32_t)(d >> 63) << 31;
    int16_t exp = (int16_t)((d >> 52) & 0x7FF);
    uint64_t man = d & 0xFFFFFFFFFFFFFULL;

    if (exp == 0x7FF) /* inf, NaN */
        return sign | (man ? 0x7FC00000UL : 0x7F800000UL);

    int16_t e = (int16_t)(exp - 1023 + 127);
    if (e >= 0xFF) /* не помещается во float */
        return sign | 0x7F800000UL;

    uint8_t shift = 29;
    if (e <= 0) /* денормализованный результат или ноль */
    {
        if (e < -23)
            return sign;
        man |= 1ULL << 52;
        shift = (uint8_t)(30 - e);
        e = 0;
    }

    uint32_t res = ((uint32_t)e << 23) | (uint32_t)(man >> shift);
    uint64_t half = 1ULL << (shift - 1);
    uint64_t rest = man & ((1ULL << shift) - 1);
    if (rest > half || (rest == half && (res & 1)))
        res++; /* перенос в экспоненту здесь корректен */

    return sign | res;
}
#else
_Static_assert(sizeof(double) == sizeof(uint64_t), "double must be 64-bit");
#endif

void w_f32(Writer *w, float v)
{
    uint32_t bits;
    memcpy(&bits, &v, sizeof bits);
    w_u32(w, bits);
}

void r_f32(Reader *r, float *out)
{
    uint32_t bits;
    r_u32(r, &bits);
    memcpy(out, &bits, sizeof *out);
}

void w_f64(Writer *w, double v)
{
    uint64_t bits;
#if DBL_MANT_DIG == 53
    memcpy(&bits, &v, sizeof bits);
#else
    float f = (float)v;
    uint32_t bits32;
    memcpy(&bits32, &f, sizeof bits32);
    bits = f32_to_f64_bits(bits32);
#endif
    w_u64(w, bits);
}

void r_f64(Reader *r, double *out)
{
    uint64_t bits;
    r_u64(r, &bits);
#if DBL_MANT_DIG == 53
    memcpy(out, &bits, sizeof *out);
#else
    uint32_t bits32 = f64_to_f32_bits(bits);
    float f;
    memcpy(&f, &bits32, sizeof f);
    *out = f;
#endif
}