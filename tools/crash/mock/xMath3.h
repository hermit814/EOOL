#ifndef XMATH3_H
#define XMATH3_H
// test mock of the parts of EvilEngine's xMath3.h/xVec3.h that zGoolCollide uses
#include "types.h"
struct xVec3
{
    F32 x, y, z;
};
struct xSphere
{
    xVec3 center;
    F32 r;
};
#endif
