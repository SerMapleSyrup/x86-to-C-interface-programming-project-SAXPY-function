#include "saxpy.h"
#include <xmmintrin.h>

void saxpy_c(size_t n, float a, const float *x, const float *y, float *z)
{
    const __m128 va = _mm_set_ss(a);

#ifdef _MSC_VER
#pragma loop(no_vector)
#endif
    for (size_t i = 0; i < n; i++) {
        __m128 vx = _mm_load_ss(&x[i]);
        __m128 vy = _mm_load_ss(&y[i]);
        __m128 vprod = _mm_mul_ss(vx, va);
        __m128 vres = _mm_add_ss(vprod, vy);
        _mm_store_ss(&z[i], vres);
    }
}
