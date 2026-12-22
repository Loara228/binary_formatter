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
    unsigned char *data;
    size_t size;
    size_t cap;
    int error;
} Writer;

Writer writer_new();

unsigned char *w_grow(Writer *w, size_t n);

void w_u8(Writer *w, uint8_t v);
void w_u16(Writer *w, uint16_t v);
void w_u32(Writer *w, uint32_t v);
void w_u64(Writer *w, uint64_t v);

void w_i8(Writer *w, int8_t v);
void w_i16(Writer *w, int16_t v);
void w_i32(Writer *w, int32_t v);
void w_i64(Writer *w, int64_t v);

void w_data(Writer *w, const unsigned char *src, size_t len);
void w_str(Writer *w, const char *s);
void w_tag(Writer *w, const char *tag);
unsigned char *w_finish(Writer *w, size_t *out_size);

#ifdef __cplusplus
}
#endif
