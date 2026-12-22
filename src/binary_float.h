#pragma once

#include <stdint.h>
#include "binary_reader.h"
#include "binary_writer.h"

#ifdef __cplusplus
extern "C" {
#endif

void w_f32(Writer *w, float v);   /* 4 байта, IEEE-754 binary32, little-endian */
void w_f64(Writer *w, double v);  /* 8 байт,  IEEE-754 binary64, little-endian */

void r_f32(Reader *r, float *out);
void r_f64(Reader *r, double *out);

#ifdef __cplusplus
}
#endif
