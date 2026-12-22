#pragma once

#include "models.h"
#include "binary_float.h"
#include "binary_writer.h"
#include "binary_reader.h"


#ifdef __cplusplus
extern "C" {
#endif

unsigned char *ser_greetings_packet(const GreetingsPacket *pk, size_t *out_size);
void free_greetings_packet(GreetingsPacket *pk);
int de_greetings_packet(const unsigned char *data, size_t len, GreetingsPacket *pk);

unsigned char *ser_redirect_packet(const RedirectPacket *pk, size_t *out_size, const unsigned char *inner, size_t inner_len);
void free_redirect_packet(RedirectPacket *pk);
int de_redirect_packet(const unsigned char *data, size_t len, RedirectPacket *pk, unsigned char **inner, size_t *inner_len_out);

#ifdef __cplusplus
}
#endif
