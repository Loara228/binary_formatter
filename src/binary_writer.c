#include "binary_writer.h"

Writer writer_new()
{
    Writer w = {0};
    w_grow(&w, 2);
    return w;
}

unsigned char *w_grow(Writer *w, size_t n)
{
    if (w->error)
        return NULL;
    if (n > SIZE_MAX - w->size)
    {
        w->error = 1;
        return NULL;
    }
    size_t need = w->size + n;
    if (need > w->cap)
    {
        size_t cap = w->cap ? w->cap : 64;
        while (cap < need)
        {
            if (cap > SIZE_MAX / 2)
            {
                cap = need;
                break;
            }
            cap *= 2;
        }
        unsigned char *d = realloc(w->data, cap);
        if (d == NULL)
        {
            w->error = 1;
            return NULL;
        }
        w->data = d;
        w->cap = cap;
    }
    unsigned char *p = w->data + w->size;
    w->size = need;
    return p;
}

void w_u8(Writer *w, uint8_t v)
{
    unsigned char *p = w_grow(w, 1);
    if (p)
        p[0] = v;
}

void w_u16(Writer *w, uint16_t v)
{
    unsigned char *p = w_grow(w, 2);
    if (p)
    {
        p[0] = (unsigned char)v;
        p[1] = (unsigned char)(v >> 8);
    }
}

void w_u32(Writer *w, uint32_t v)
{
    unsigned char *p = w_grow(w, 4);
    if (p)
    {
        p[0] = (unsigned char)v;
        p[1] = (unsigned char)(v >> 8);
        p[2] = (unsigned char)(v >> 16);
        p[3] = (unsigned char)(v >> 24);
    }
}

void w_u64(Writer *w, uint64_t v)
{
    w_u32(w, (uint32_t)v);
    w_u32(w, (uint32_t)(v >> 32));
}

void w_i8(Writer *w, int8_t v)
{
    w_u8(w, (uint8_t)v);
}

void w_i16(Writer *w, int16_t v)
{
    w_u16(w, (uint16_t)v);
}

void w_i32(Writer *w, int32_t v)
{
    w_u32(w, (uint32_t)v);
}

void w_i64(Writer *w, int64_t v)
{
    w_u64(w, (uint64_t)v);
}

void w_bytes(Writer *w, const void *src, size_t n)
{
    if (n == 0)
        return;
    unsigned char *p = w_grow(w, n);
    if (p)
        memcpy(p, src, n);
}

void w_data(Writer *w, const unsigned char *src, size_t len)
{
    if ((src == NULL && len != 0) || len > UINT16_MAX)
    {
        w->error = 1;
        return;
    }
    w_u16(w, (uint16_t)len);
    w_bytes(w, src, len);
}

void w_str(Writer *w, const char *s)
{
    if (s == NULL)
        s = "";
    w_data(w, (const unsigned char *)s, strlen(s));
}

void w_tag(Writer *w, const char *tag)
{
    w_bytes(w, tag, strlen(tag) + 1);
}

unsigned char *w_finish(Writer *w, size_t *out_size)
{
    if (w->error || w->size > UINT16_MAX)
    {
        free(w->data);
        w->data = NULL;
        *out_size = 0;
        return NULL;
    }

    w->data[0] = (unsigned char)w->size;
    w->data[1] = (unsigned char)(w->size >> 8);
    *out_size = w->size;
    return w->data;
}