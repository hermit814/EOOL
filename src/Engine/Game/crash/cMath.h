#ifndef CMATH_H
#define CMATH_H

// Fixed-point math used by GOOL (c1 math.c, pc/math.c, level.c, pc/gfx/soft.c, gfx.c).

#include "crash/cTypes.h"

// 12-bit angles: 0x1000 = 360 degrees. Results have a 12-bit fraction (0x1000 = 1.0).
S16 cMathSin(U32 a);
S16 cMathCos(U32 a);
S32 cMathAtan2(S32 y, S32 x);
S32 cMathSqrt(S32 a);

U32 cMathApxDist(const cVec* v1, const cVec* v2);
U32 cMathEucDist(const cVec* v1, const cVec* v2);
U32 cMathEucDistXZ(const cVec* v1, const cVec* v2);
S32 cMathAngDistXZ(const cVec* v1, const cVec* v2);
S32 cMathAngDistXY(const cVec* v1, const cVec* v2);
U32 cMathAbsDiff(S32 a, S32 b);

// The PS1 pseudo-random generators (c1 randa/randb)
void cMathSrandA(U32 seed);
U32 cMathRandA(U32 max);
void cMathSrandB(U32 seed);
U32 cMathRandB(U32 max);

S32 cMathTestPointInBound(const cVec* v, const cBound* b);
S32 cMathTestBoundIntersection(const cBound* ba, const cBound* bb);

// Matrices
void cMathRotMatrixYXY(cMat* m, const cAng* rot);
void cMathScaleMatrix(cMat* m, const cVec* scale);
void cMathMulMatrix(cMat* l, const cMat* r);
void cMathTransform(const cVec* in, const cMat* m, cVec* out);

// in/trans/out are 16.16, rot is 12-bit angles, scale is 20.12 (NULL = 1.0)
S32 cMathGoolTransform(const cVec* in, const cVec* trans, const cAng* rot, const cVec* scale, cVec* out);

#endif
