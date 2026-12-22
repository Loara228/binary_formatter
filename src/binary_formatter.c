#include "binary_formatter.h"

unsigned char *ser_greetings_packet(const GreetingsPacket *pk, size_t *out_size)
{
    if (out_size == NULL)
        return NULL;
    *out_size = 0;
    if (pk == NULL)
        return NULL;

    Writer w = writer_new();
    w_tag(&w, GREETINGS_PACKET_TAG);
    w_str(&w, pk->name);
    return w_finish(&w, out_size);
}

void free_greetings_packet(GreetingsPacket *pk)
{
    if (pk == NULL)
        return;
    free(pk->name);
    pk->name = NULL;
}

int de_greetings_packet(const unsigned char *data, size_t len, GreetingsPacket *pk)
{
    if (pk == NULL)
        return -1;
    memset(pk, 0, sizeof *pk);
    if (data == NULL)
        return -1;

    Reader r = reader_new(data, len);
    r_tag(&r, GREETINGS_PACKET_TAG);
    r_str(&r, &pk->name);

    if (r.error || r.pos != r.size)
    {
        free_greetings_packet(pk);
        return -1;
    }
    return 0;
}

/*
    inner - уже сериализированные данные
*/
unsigned char *ser_redirect_packet(const RedirectPacket *pk, size_t *out_size, const unsigned char *inner, size_t inner_len)
{
    if (out_size == NULL)
        return NULL;
    *out_size = 0;
    if (pk == NULL || inner == NULL)
        return NULL;

    Writer w = writer_new();
    w_tag(&w, REDIRECT_PACKET_TAG);
    w_str(&w, pk->receiver);
    w_data(&w, inner, inner_len);
    return w_finish(&w, out_size);
}
void free_redirect_packet(RedirectPacket *pk)
{
    if (pk == NULL)
        return;
    free(pk->receiver);
    pk->receiver = NULL;
}
int de_redirect_packet(const unsigned char *data, size_t len, RedirectPacket *pk, unsigned char **inner, size_t *inner_len_out)
{
    if (pk == NULL || inner == NULL || inner_len_out == NULL)
        return -1;
    *inner_len_out = 0;
    memset(pk, 0, sizeof *pk);
    *inner = NULL;
    if (data == NULL)
        return -1;

    Reader r = reader_new(data, len);
    r_tag(&r, REDIRECT_PACKET_TAG);
    r_str(&r, &pk->receiver);

    uint16_t inner_len = 0;
    r_u16(&r, &inner_len);
    const unsigned char *p = r_take(&r, inner_len);
    if (p != NULL)
    {
        unsigned char *d = malloc((size_t)inner_len + 1);
        if (d == NULL)
        {
            r.error = 1;
        }
        else
        {
            memcpy(d, p, inner_len);
            *inner = d;
        }
    }

    if (r.error || r.pos != r.size)
    {
        free(*inner);
        *inner = NULL;
        free_redirect_packet(pk);
        return -1;
    }
    *inner_len_out = inner_len;
    return 0;
}