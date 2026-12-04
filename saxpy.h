#ifndef SAXPY_H
#define SAXPY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void saxpy_c(size_t n, float a, const float *x, const float *y, float *z);
void saxpy_asm(size_t n, float a, const float *x, const float *y, float *z);

#ifdef __cplusplus
}
#endif

#endif
