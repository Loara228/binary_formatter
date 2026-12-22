#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    const unsigned char *data;
    size_t size;
    size_t pos;
    int error;
} Reader;

Reader reader_new(const unsigned char *data, size_t len);

const unsigned char *r_take(Reader *r, size_t n);

void r_u8(Reader *r, uint8_t *out);
void r_u16(Reader *r, uint16_t *out);
void r_u32(Reader *r, uint32_t *out);
void r_u64(Reader *r, uint64_t *out);

void r_i8(Reader *r, int8_t *out);
void r_i16(Reader *r, int16_t *out);
void r_i32(Reader *r, int32_t *out);
void r_i64(Reader *r, int64_t *out);

void r_data(Reader *r, unsigned char **out, size_t *out_len);
void r_str(Reader *r, char **out);
void r_tag(Reader *r, const char *tag);

#ifdef __cplusplus
}
#endif
