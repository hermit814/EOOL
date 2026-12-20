#ifndef XMATH_H
#define XMATH_H
// test mock of EvilEngine's xsqrt (Newton iterations; no libm in the freestanding tests)
#include "types.h"
inline F32 xsqrt(F32 x)
{
    if (x <= 0.0f) return 0.0f;
    F32 r = x > 1.0f ? x : 1.0f;
    for (int i = 0; i < 40; i++) r = 0.5f * (r + x / r);
    return r;
}
#endif
