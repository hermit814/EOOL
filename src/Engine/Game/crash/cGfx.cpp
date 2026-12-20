#include "crash/cGfx.h"

#include "crash/cGool.h"
#include "crash/cMath.h"
#include "crash/cNS.h"
#include "crash/cPlatform.h"

// c1 gfx.c uv_map: for each uv_idx, the texel coordinates of the corners of a texture
// region (x, y for a, b, c, d). uv_idx % 5 picks the width (4 << n), uv_idx / 5 % 5 the
// height and uv_idx / 25 the orientation.
static const U8 sUvMap[600 * 8] = {
    0, 0, 3, 0, 0, 3, 3, 3, 0, 0, 7, 0, 0, 3, 7, 3, 0, 0, 15, 0, 0, 3, 15, 3,
    0, 0, 31, 0, 0, 3, 31, 3, 0, 0, 63, 0, 0, 3, 63, 3, 0, 0, 3, 0, 0, 7, 3, 7,
    0, 0, 7, 0, 0, 7, 7, 7, 0, 0, 15, 0, 0, 7, 15, 7, 0, 0, 31, 0, 0, 7, 31, 7,
    0, 0, 63, 0, 0, 7, 63, 7, 0, 0, 3, 0, 0, 15, 3, 15, 0, 0, 7, 0, 0, 15, 7, 15,
    0, 0, 15, 0, 0, 15, 15, 15, 0, 0, 31, 0, 0, 15, 31, 15, 0, 0, 63, 0, 0, 15, 63, 15,
    0, 0, 3, 0, 0, 31, 3, 31, 0, 0, 7, 0, 0, 31, 7, 31, 0, 0, 15, 0, 0, 31, 15, 31,
    0, 0, 31, 0, 0, 31, 31, 31, 0, 0, 63, 0, 0, 31, 63, 31, 0, 0, 3, 0, 0, 63, 3, 63,
    0, 0, 7, 0, 0, 63, 7, 63, 0, 0, 15, 0, 0, 63, 15, 63, 0, 0, 31, 0, 0, 63, 31, 63,
    0, 0, 63, 0, 0, 63, 63, 63, 0, 0, 0, 3, 3, 0, 3, 3, 0, 0, 0, 3, 7, 0, 7, 3,
    0, 0, 0, 3, 15, 0, 15, 3, 0, 0, 0, 3, 31, 0, 31, 3, 0, 0, 0, 3, 63, 0, 63, 3,
    0, 0, 0, 7, 3, 0, 3, 7, 0, 0, 0, 7, 7, 0, 7, 7, 0, 0, 0, 7, 15, 0, 15, 7,
    0, 0, 0, 7, 31, 0, 31, 7, 0, 0, 0, 7, 63, 0, 63, 7, 0, 0, 0, 15, 3, 0, 3, 15,
    0, 0, 0, 15, 7, 0, 7, 15, 0, 0, 0, 15, 15, 0, 15, 15, 0, 0, 0, 15, 31, 0, 31, 15,
    0, 0, 0, 15, 63, 0, 63, 15, 0, 0, 0, 31, 3, 0, 3, 31, 0, 0, 0, 31, 7, 0, 7, 31,
    0, 0, 0, 31, 15, 0, 15, 31, 0, 0, 0, 31, 31, 0, 31, 31, 0, 0, 0, 31, 63, 0, 63, 31,
    0, 0, 0, 63, 3, 0, 3, 63, 0, 0, 0, 63, 7, 0, 7, 63, 0, 0, 0, 63, 15, 0, 15, 63,
    0, 0, 0, 63, 31, 0, 31, 63, 0, 0, 0, 63, 63, 0, 63, 63, 3, 0, 0, 3, 0, 0, 99, 99,
    7, 0, 0, 3, 0, 0, 99, 99, 15, 0, 0, 3, 0, 0, 99, 99, 31, 0, 0, 3, 0, 0, 99, 99,
    63, 0, 0, 3, 0, 0, 99, 99, 3, 0, 0, 7, 0, 0, 99, 99, 7, 0, 0, 7, 0, 0, 99, 99,
    15, 0, 0, 7, 0, 0, 99, 99, 31, 0, 0, 7, 0, 0, 99, 99, 63, 0, 0, 7, 0, 0, 99, 99,
    3, 0, 0, 15, 0, 0, 99, 99, 7, 0, 0, 15, 0, 0, 99, 99, 15, 0, 0, 15, 0, 0, 99, 99,
    31, 0, 0, 15, 0, 0, 99, 99, 63, 0, 0, 15, 0, 0, 99, 99, 3, 0, 0, 31, 0, 0, 99, 99,
    7, 0, 0, 31, 0, 0, 99, 99, 15, 0, 0, 31, 0, 0, 99, 99, 31, 0, 0, 31, 0, 0, 99, 99,
    63, 0, 0, 31, 0, 0, 99, 99, 3, 0, 0, 63, 0, 0, 99, 99, 7, 0, 0, 63, 0, 0, 99, 99,
    15, 0, 0, 63, 0, 0, 99, 99, 31, 0, 0, 63, 0, 0, 99, 99, 63, 0, 0, 63, 0, 0, 99, 99,
    3, 0, 0, 0, 0, 3, 99, 99, 7, 0, 0, 0, 0, 3, 99, 99, 15, 0, 0, 0, 0, 3, 99, 99,
    31, 0, 0, 0, 0, 3, 99, 99, 63, 0, 0, 0, 0, 3, 99, 99, 3, 0, 0, 0, 0, 7, 99, 99,
    7, 0, 0, 0, 0, 7, 99, 99, 15, 0, 0, 0, 0, 7, 99, 99, 31, 0, 0, 0, 0, 7, 99, 99,
    63, 0, 0, 0, 0, 7, 99, 99, 3, 0, 0, 0, 0, 15, 99, 99, 7, 0, 0, 0, 0, 15, 99, 99,
    15, 0, 0, 0, 0, 15, 99, 99, 31, 0, 0, 0, 0, 15, 99, 99, 63, 0, 0, 0, 0, 15, 99, 99,
    3, 0, 0, 0, 0, 31, 99, 99, 7, 0, 0, 0, 0, 31, 99, 99, 15, 0, 0, 0, 0, 31, 99, 99,
    31, 0, 0, 0, 0, 31, 99, 99, 63, 0, 0, 0, 0, 31, 99, 99, 3, 0, 0, 0, 0, 63, 99, 99,
    7, 0, 0, 0, 0, 63, 99, 99, 15, 0, 0, 0, 0, 63, 99, 99, 31, 0, 0, 0, 0, 63, 99, 99,
    63, 0, 0, 0, 0, 63, 99, 99, 0, 3, 0, 0, 3, 0, 99, 99, 0, 3, 0, 0, 7, 0, 99, 99,
    0, 3, 0, 0, 15, 0, 99, 99, 0, 3, 0, 0, 31, 0, 99, 99, 0, 3, 0, 0, 63, 0, 99, 99,
    0, 7, 0, 0, 3, 0, 99, 99, 0, 7, 0, 0, 7, 0, 99, 99, 0, 7, 0, 0, 15, 0, 99, 99,
    0, 7, 0, 0, 31, 0, 99, 99, 0, 7, 0, 0, 63, 0, 99, 99, 0, 15, 0, 0, 3, 0, 99, 99,
    0, 15, 0, 0, 7, 0, 99, 99, 0, 15, 0, 0, 15, 0, 99, 99, 0, 15, 0, 0, 31, 0, 99, 99,
    0, 15, 0, 0, 63, 0, 99, 99, 0, 31, 0, 0, 3, 0, 99, 99, 0, 31, 0, 0, 7, 0, 99, 99,
    0, 31, 0, 0, 15, 0, 99, 99, 0, 31, 0, 0, 31, 0, 99, 99, 0, 31, 0, 0, 63, 0, 99, 99,
    0, 63, 0, 0, 3, 0, 99, 99, 0, 63, 0, 0, 7, 0, 99, 99, 0, 63, 0, 0, 15, 0, 99, 99,
    0, 63, 0, 0, 31, 0, 99, 99, 0, 63, 0, 0, 63, 0, 99, 99, 0, 3, 3, 0, 0, 0, 99, 99,
    0, 3, 7, 0, 0, 0, 99, 99, 0, 3, 15, 0, 0, 0, 99, 99, 0, 3, 31, 0, 0, 0, 99, 99,
    0, 3, 63, 0, 0, 0, 99, 99, 0, 7, 3, 0, 0, 0, 99, 99, 0, 7, 7, 0, 0, 0, 99, 99,
    0, 7, 15, 0, 0, 0, 99, 99, 0, 7, 31, 0, 0, 0, 99, 99, 0, 7, 63, 0, 0, 0, 99, 99,
    0, 15, 3, 0, 0, 0, 99, 99, 0, 15, 7, 0, 0, 0, 99, 99, 0, 15, 15, 0, 0, 0, 99, 99,
    0, 15, 31, 0, 0, 0, 99, 99, 0, 15, 63, 0, 0, 0, 99, 99, 0, 31, 3, 0, 0, 0, 99, 99,
    0, 31, 7, 0, 0, 0, 99, 99, 0, 31, 15, 0, 0, 0, 99, 99, 0, 31, 31, 0, 0, 0, 99, 99,
    0, 31, 63, 0, 0, 0, 99, 99, 0, 63, 3, 0, 0, 0, 99, 99, 0, 63, 7, 0, 0, 0, 99, 99,
    0, 63, 15, 0, 0, 0, 99, 99, 0, 63, 31, 0, 0, 0, 99, 99, 0, 63, 63, 0, 0, 0, 99, 99,
    0, 0, 3, 0, 3, 3, 99, 99, 0, 0, 7, 0, 7, 3, 99, 99, 0, 0, 15, 0, 15, 3, 99, 99,
    0, 0, 31, 0, 31, 3, 99, 99, 0, 0, 63, 0, 63, 3, 99, 99, 0, 0, 3, 0, 3, 7, 99, 99,
    0, 0, 7, 0, 7, 7, 99, 99, 0, 0, 15, 0, 15, 7, 99, 99, 0, 0, 31, 0, 31, 7, 99, 99,
    0, 0, 63, 0, 63, 7, 99, 99, 0, 0, 3, 0, 3, 15, 99, 99, 0, 0, 7, 0, 7, 15, 99, 99,
    0, 0, 15, 0, 15, 15, 99, 99, 0, 0, 31, 0, 31, 15, 99, 99, 0, 0, 63, 0, 63, 15, 99, 99,
    0, 0, 3, 0, 3, 31, 99, 99, 0, 0, 7, 0, 7, 31, 99, 99, 0, 0, 15, 0, 15, 31, 99, 99,
    0, 0, 31, 0, 31, 31, 99, 99, 0, 0, 63, 0, 63, 31, 99, 99, 0, 0, 3, 0, 3, 63, 99, 99,
    0, 0, 7, 0, 7, 63, 99, 99, 0, 0, 15, 0, 15, 63, 99, 99, 0, 0, 31, 0, 31, 63, 99, 99,
    0, 0, 63, 0, 63, 63, 99, 99, 0, 0, 3, 3, 3, 0, 99, 99, 0, 0, 7, 3, 7, 0, 99, 99,
    0, 0, 15, 3, 15, 0, 99, 99, 0, 0, 31, 3, 31, 0, 99, 99, 0, 0, 63, 3, 63, 0, 99, 99,
    0, 0, 3, 7, 3, 0, 99, 99, 0, 0, 7, 7, 7, 0, 99, 99, 0, 0, 15, 7, 15, 0, 99, 99,
    0, 0, 31, 7, 31, 0, 99, 99, 0, 0, 63, 7, 63, 0, 99, 99, 0, 0, 3, 15, 3, 0, 99, 99,
    0, 0, 7, 15, 7, 0, 99, 99, 0, 0, 15, 15, 15, 0, 99, 99, 0, 0, 31, 15, 31, 0, 99, 99,
    0, 0, 63, 15, 63, 0, 99, 99, 0, 0, 3, 31, 3, 0, 99, 99, 0, 0, 7, 31, 7, 0, 99, 99,
    0, 0, 15, 31, 15, 0, 99, 99, 0, 0, 31, 31, 31, 0, 99, 99, 0, 0, 63, 31, 63, 0, 99, 99,
    0, 0, 3, 63, 3, 0, 99, 99, 0, 0, 7, 63, 7, 0, 99, 99, 0, 0, 15, 63, 15, 0, 99, 99,
    0, 0, 31, 63, 31, 0, 99, 99, 0, 0, 63, 63, 63, 0, 99, 99, 3, 0, 3, 3, 0, 0, 0, 3,
    7, 0, 7, 3, 0, 0, 0, 3, 15, 0, 15, 3, 0, 0, 0, 3, 31, 0, 31, 3, 0, 0, 0, 3,
    63, 0, 63, 3, 0, 0, 0, 3, 3, 0, 3, 7, 0, 0, 0, 7, 7, 0, 7, 7, 0, 0, 0, 7,
    15, 0, 15, 7, 0, 0, 0, 7, 31, 0, 31, 7, 0, 0, 0, 7, 63, 0, 63, 7, 0, 0, 0, 7,
    3, 0, 3, 15, 0, 0, 0, 15, 7, 0, 7, 15, 0, 0, 0, 15, 15, 0, 15, 15, 0, 0, 0, 15,
    31, 0, 31, 15, 0, 0, 0, 15, 63, 0, 63, 15, 0, 0, 0, 15, 3, 0, 3, 31, 0, 0, 0, 31,
    7, 0, 7, 31, 0, 0, 0, 31, 15, 0, 15, 31, 0, 0, 0, 31, 31, 0, 31, 31, 0, 0, 0, 31,
    63, 0, 63, 31, 0, 0, 0, 31, 3, 0, 3, 63, 0, 0, 0, 63, 7, 0, 7, 63, 0, 0, 0, 63,
    15, 0, 15, 63, 0, 0, 0, 63, 31, 0, 31, 63, 0, 0, 0, 63, 63, 0, 63, 63, 0, 0, 0, 63,
    3, 0, 0, 0, 3, 3, 0, 3, 7, 0, 0, 0, 7, 3, 0, 3, 15, 0, 0, 0, 15, 3, 0, 3,
    31, 0, 0, 0, 31, 3, 0, 3, 63, 0, 0, 0, 63, 3, 0, 3, 3, 0, 0, 0, 3, 7, 0, 7,
    7, 0, 0, 0, 7, 7, 0, 7, 15, 0, 0, 0, 15, 7, 0, 7, 31, 0, 0, 0, 31, 7, 0, 7,
    63, 0, 0, 0, 63, 7, 0, 7, 3, 0, 0, 0, 3, 15, 0, 15, 7, 0, 0, 0, 7, 15, 0, 15,
    15, 0, 0, 0, 15, 15, 0, 15, 31, 0, 0, 0, 31, 15, 0, 15, 63, 0, 0, 0, 63, 15, 0, 15,
    3, 0, 0, 0, 3, 31, 0, 31, 7, 0, 0, 0, 7, 31, 0, 31, 15, 0, 0, 0, 15, 31, 0, 31,
    31, 0, 0, 0, 31, 31, 0, 31, 63, 0, 0, 0, 63, 31, 0, 31, 3, 0, 0, 0, 3, 63, 0, 63,
    7, 0, 0, 0, 7, 63, 0, 63, 15, 0, 0, 0, 15, 63, 0, 63, 31, 0, 0, 0, 31, 63, 0, 63,
    63, 0, 0, 0, 63, 63, 0, 63, 3, 3, 0, 0, 3, 0, 99, 99, 7, 3, 0, 0, 7, 0, 99, 99,
    15, 3, 0, 0, 15, 0, 99, 99, 31, 3, 0, 0, 31, 0, 99, 99, 63, 3, 0, 0, 63, 0, 99, 99,
    3, 7, 0, 0, 3, 0, 99, 99, 7, 7, 0, 0, 7, 0, 99, 99, 15, 7, 0, 0, 15, 0, 99, 99,
    31, 7, 0, 0, 31, 0, 99, 99, 63, 7, 0, 0, 63, 0, 99, 99, 3, 15, 0, 0, 3, 0, 99, 99,
    7, 15, 0, 0, 7, 0, 99, 99, 15, 15, 0, 0, 15, 0, 99, 99, 31, 15, 0, 0, 31, 0, 99, 99,
    63, 15, 0, 0, 63, 0, 99, 99, 3, 31, 0, 0, 3, 0, 99, 99, 7, 31, 0, 0, 7, 0, 99, 99,
    15, 31, 0, 0, 15, 0, 99, 99, 31, 31, 0, 0, 31, 0, 99, 99, 63, 31, 0, 0, 63, 0, 99, 99,
    3, 63, 0, 0, 3, 0, 99, 99, 7, 63, 0, 0, 7, 0, 99, 99, 15, 63, 0, 0, 15, 0, 99, 99,
    31, 63, 0, 0, 31, 0, 99, 99, 63, 63, 0, 0, 63, 0, 99, 99, 3, 3, 3, 0, 0, 0, 99, 99,
    7, 3, 7, 0, 0, 0, 99, 99, 15, 3, 15, 0, 0, 0, 99, 99, 31, 3, 31, 0, 0, 0, 99, 99,
    63, 3, 63, 0, 0, 0, 99, 99, 3, 7, 3, 0, 0, 0, 99, 99, 7, 7, 7, 0, 0, 0, 99, 99,
    15, 7, 15, 0, 0, 0, 99, 99, 31, 7, 31, 0, 0, 0, 99, 99, 63, 7, 63, 0, 0, 0, 99, 99,
    3, 15, 3, 0, 0, 0, 99, 99, 7, 15, 7, 0, 0, 0, 99, 99, 15, 15, 15, 0, 0, 0, 99, 99,
    31, 15, 31, 0, 0, 0, 99, 99, 63, 15, 63, 0, 0, 0, 99, 99, 3, 31, 3, 0, 0, 0, 99, 99,
    7, 31, 7, 0, 0, 0, 99, 99, 15, 31, 15, 0, 0, 0, 99, 99, 31, 31, 31, 0, 0, 0, 99, 99,
    63, 31, 63, 0, 0, 0, 99, 99, 3, 63, 3, 0, 0, 0, 99, 99, 7, 63, 7, 0, 0, 0, 99, 99,
    15, 63, 15, 0, 0, 0, 99, 99, 31, 63, 31, 0, 0, 0, 99, 99, 63, 63, 63, 0, 0, 0, 99, 99,
    3, 0, 3, 3, 0, 3, 99, 99, 7, 0, 7, 3, 0, 3, 99, 99, 15, 0, 15, 3, 0, 3, 99, 99,
    31, 0, 31, 3, 0, 3, 99, 99, 63, 0, 63, 3, 0, 3, 99, 99, 3, 0, 3, 7, 0, 7, 99, 99,
    7, 0, 7, 7, 0, 7, 99, 99, 15, 0, 15, 7, 0, 7, 99, 99, 31, 0, 31, 7, 0, 7, 99, 99,
    63, 0, 63, 7, 0, 7, 99, 99, 3, 0, 3, 15, 0, 15, 99, 99, 7, 0, 7, 15, 0, 15, 99, 99,
    15, 0, 15, 15, 0, 15, 99, 99, 31, 0, 31, 15, 0, 15, 99, 99, 63, 0, 63, 15, 0, 15, 99, 99,
    3, 0, 3, 31, 0, 31, 99, 99, 7, 0, 7, 31, 0, 31, 99, 99, 15, 0, 15, 31, 0, 31, 99, 99,
    31, 0, 31, 31, 0, 31, 99, 99, 63, 0, 63, 31, 0, 31, 99, 99, 3, 0, 3, 63, 0, 63, 99, 99,
    7, 0, 7, 63, 0, 63, 99, 99, 15, 0, 15, 63, 0, 63, 99, 99, 31, 0, 31, 63, 0, 63, 99, 99,
    63, 0, 63, 63, 0, 63, 99, 99, 3, 0, 0, 3, 3, 3, 99, 99, 7, 0, 0, 3, 7, 3, 99, 99,
    15, 0, 0, 3, 15, 3, 99, 99, 31, 0, 0, 3, 31, 3, 99, 99, 63, 0, 0, 3, 63, 3, 99, 99,
    3, 0, 0, 7, 3, 7, 99, 99, 7, 0, 0, 7, 7, 7, 99, 99, 15, 0, 0, 7, 15, 7, 99, 99,
    31, 0, 0, 7, 31, 7, 99, 99, 63, 0, 0, 7, 63, 7, 99, 99, 3, 0, 0, 15, 3, 15, 99, 99,
    7, 0, 0, 15, 7, 15, 99, 99, 15, 0, 0, 15, 15, 15, 99, 99, 31, 0, 0, 15, 31, 15, 99, 99,
    63, 0, 0, 15, 63, 15, 99, 99, 3, 0, 0, 31, 3, 31, 99, 99, 7, 0, 0, 31, 7, 31, 99, 99,
    15, 0, 0, 31, 15, 31, 99, 99, 31, 0, 0, 31, 31, 31, 99, 99, 63, 0, 0, 31, 63, 31, 99, 99,
    3, 0, 0, 63, 3, 63, 99, 99, 7, 0, 0, 63, 7, 63, 99, 99, 15, 0, 0, 63, 15, 63, 99, 99,
    31, 0, 0, 63, 31, 63, 99, 99, 63, 0, 0, 63, 63, 63, 99, 99, 3, 3, 0, 3, 3, 0, 0, 0,
    7, 3, 0, 3, 7, 0, 0, 0, 15, 3, 0, 3, 15, 0, 0, 0, 31, 3, 0, 3, 31, 0, 0, 0,
    63, 3, 0, 3, 63, 0, 0, 0, 3, 7, 0, 7, 3, 0, 0, 0, 7, 7, 0, 7, 7, 0, 0, 0,
    15, 7, 0, 7, 15, 0, 0, 0, 31, 7, 0, 7, 31, 0, 0, 0, 63, 7, 0, 7, 63, 0, 0, 0,
    3, 15, 0, 15, 3, 0, 0, 0, 7, 15, 0, 15, 7, 0, 0, 0, 15, 15, 0, 15, 15, 0, 0, 0,
    31, 15, 0, 15, 31, 0, 0, 0, 63, 15, 0, 15, 63, 0, 0, 0, 3, 31, 0, 31, 3, 0, 0, 0,
    7, 31, 0, 31, 7, 0, 0, 0, 15, 31, 0, 31, 15, 0, 0, 0, 31, 31, 0, 31, 31, 0, 0, 0,
    63, 31, 0, 31, 63, 0, 0, 0, 3, 63, 0, 63, 3, 0, 0, 0, 7, 63, 0, 63, 7, 0, 0, 0,
    15, 63, 0, 63, 0, 0, 0, 0, 31, 63, 0, 63, 31, 0, 0, 0, 63, 63, 0, 63, 63, 0, 0, 0,
    3, 3, 3, 0, 0, 3, 0, 0, 7, 3, 7, 0, 0, 3, 0, 0, 15, 3, 15, 0, 0, 3, 0, 0,
    31, 3, 31, 0, 0, 3, 0, 0, 63, 3, 63, 0, 0, 3, 0, 0, 3, 7, 3, 0, 0, 7, 0, 0,
    7, 7, 7, 0, 0, 7, 0, 0, 15, 7, 15, 0, 0, 7, 0, 0, 31, 7, 31, 0, 0, 7, 0, 0,
    63, 7, 63, 0, 0, 7, 0, 0, 3, 15, 3, 0, 0, 15, 0, 0, 7, 15, 7, 0, 0, 15, 0, 0,
    15, 15, 15, 0, 0, 15, 0, 0, 31, 15, 31, 0, 0, 15, 0, 0, 63, 15, 63, 0, 0, 15, 0, 0,
    3, 31, 3, 0, 0, 31, 0, 0, 7, 31, 7, 0, 0, 31, 0, 0, 15, 31, 15, 0, 0, 31, 0, 0,
    31, 31, 31, 0, 0, 31, 0, 0, 63, 31, 63, 0, 0, 31, 0, 0, 3, 63, 3, 0, 0, 63, 0, 0,
    7, 63, 7, 0, 0, 63, 0, 0, 15, 63, 15, 0, 0, 63, 0, 0, 31, 63, 31, 0, 0, 63, 0, 0,
    63, 63, 63, 0, 0, 63, 0, 0, 0, 3, 3, 0, 3, 3, 99, 99, 0, 3, 7, 0, 7, 3, 99, 99,
    0, 3, 15, 0, 15, 3, 99, 99, 0, 3, 31, 0, 31, 3, 99, 99, 0, 3, 63, 0, 63, 3, 99, 99,
    0, 7, 3, 0, 3, 7, 99, 99, 0, 7, 7, 0, 7, 7, 99, 99, 0, 7, 15, 0, 15, 7, 99, 99,
    0, 7, 31, 0, 31, 7, 99, 99, 0, 7, 63, 0, 63, 7, 99, 99, 0, 15, 3, 0, 3, 15, 99, 99,
    0, 15, 7, 0, 7, 15, 99, 99, 0, 15, 15, 0, 15, 15, 99, 99, 0, 15, 31, 0, 31, 15, 99, 99,
    0, 15, 63, 0, 63, 15, 99, 99, 0, 31, 3, 0, 3, 31, 99, 99, 0, 31, 7, 0, 7, 31, 99, 99,
    0, 31, 15, 0, 15, 31, 99, 99, 0, 31, 31, 0, 31, 31, 99, 99, 0, 31, 63, 0, 63, 31, 99, 99,
    0, 63, 3, 0, 3, 63, 99, 99, 0, 63, 7, 0, 7, 63, 99, 99, 0, 63, 15, 0, 15, 63, 99, 99,
    0, 63, 31, 0, 31, 63, 99, 99, 0, 63, 63, 0, 63, 63, 99, 99, 0, 3, 3, 3, 3, 0, 99, 99,
    0, 3, 7, 3, 7, 0, 99, 99, 0, 3, 15, 3, 15, 0, 99, 99, 0, 3, 31, 3, 31, 0, 99, 99,
    0, 3, 63, 3, 63, 0, 99, 99, 0, 7, 3, 7, 3, 0, 99, 99, 0, 7, 7, 7, 7, 0, 99, 99,
    0, 7, 15, 7, 15, 0, 99, 99, 0, 7, 31, 7, 31, 0, 99, 99, 0, 7, 63, 7, 63, 0, 99, 99,
    0, 15, 3, 15, 3, 0, 99, 99, 0, 15, 7, 15, 7, 0, 99, 99, 0, 15, 15, 15, 15, 0, 99, 99,
    0, 15, 31, 15, 31, 0, 99, 99, 0, 15, 63, 15, 63, 0, 99, 99, 0, 31, 3, 31, 3, 0, 99, 99,
    0, 31, 7, 31, 7, 0, 99, 99, 0, 31, 15, 31, 15, 0, 99, 99, 0, 31, 31, 31, 31, 0, 99, 99,
    0, 31, 63, 31, 63, 0, 99, 99, 0, 63, 3, 63, 3, 0, 99, 99, 0, 63, 7, 63, 7, 0, 99, 99,
    0, 63, 15, 63, 15, 0, 99, 99, 0, 63, 31, 63, 31, 0, 99, 99, 0, 63, 63, 63, 63, 0, 99, 99,
    0, 0, 3, 3, 0, 3, 99, 99, 0, 0, 7, 3, 0, 3, 99, 99, 0, 0, 15, 3, 0, 3, 99, 99,
    0, 0, 31, 3, 0, 3, 99, 99, 0, 0, 63, 3, 0, 3, 99, 99, 0, 0, 3, 7, 0, 7, 99, 99,
    0, 0, 7, 7, 0, 7, 99, 99, 0, 0, 15, 7, 0, 7, 99, 99, 0, 0, 31, 7, 0, 7, 99, 99,
    0, 0, 63, 7, 0, 7, 99, 99, 0, 0, 3, 15, 0, 15, 99, 99, 0, 0, 7, 15, 0, 15, 99, 99,
    0, 0, 15, 15, 0, 15, 99, 99, 0, 0, 31, 15, 0, 15, 99, 99, 0, 0, 63, 15, 0, 15, 99, 99,
    0, 0, 3, 31, 0, 31, 99, 99, 0, 0, 7, 31, 0, 31, 99, 99, 0, 0, 15, 31, 0, 31, 99, 99,
    0, 0, 31, 31, 0, 31, 99, 99, 0, 0, 63, 31, 0, 31, 99, 99, 0, 0, 3, 63, 0, 63, 99, 99,
    0, 0, 7, 63, 0, 63, 99, 99, 0, 0, 15, 63, 0, 63, 99, 99, 0, 0, 31, 63, 0, 63, 99, 99,
    0, 0, 63, 63, 0, 63, 99, 99, 0, 0, 0, 3, 3, 3, 99, 99, 0, 0, 0, 3, 7, 3, 99, 99,
    0, 0, 0, 3, 15, 3, 99, 99, 0, 0, 0, 3, 31, 3, 99, 99, 0, 0, 0, 3, 63, 3, 99, 99,
    0, 0, 0, 7, 3, 7, 99, 99, 0, 0, 0, 7, 7, 7, 99, 99, 0, 0, 0, 7, 15, 7, 99, 99,
    0, 0, 0, 7, 31, 7, 99, 99, 0, 0, 0, 7, 63, 7, 99, 99, 0, 0, 0, 15, 3, 15, 99, 99,
    0, 0, 0, 15, 7, 15, 99, 99, 0, 0, 0, 15, 15, 15, 99, 99, 0, 0, 0, 15, 31, 15, 99, 99,
    0, 0, 0, 15, 63, 15, 99, 99, 0, 0, 0, 31, 3, 31, 99, 99, 0, 0, 0, 31, 7, 31, 99, 99,
    0, 0, 0, 31, 15, 31, 99, 99, 0, 0, 0, 31, 31, 31, 99, 99, 0, 0, 0, 31, 63, 31, 99, 99,
    0, 0, 0, 63, 3, 63, 99, 99, 0, 0, 0, 63, 7, 63, 99, 99, 0, 0, 0, 63, 15, 63, 99, 99,
    0, 0, 0, 63, 31, 63, 99, 99, 0, 0, 0, 63, 63, 63, 99, 99, 3, 3, 0, 3, 0, 0, 99, 99,
    7, 3, 0, 3, 0, 0, 99, 99, 15, 3, 0, 3, 0, 0, 99, 99, 31, 3, 0, 3, 0, 0, 99, 99,
    63, 3, 0, 3, 0, 0, 99, 99, 3, 7, 0, 7, 0, 0, 99, 99, 7, 7, 0, 7, 0, 0, 99, 99,
    15, 7, 0, 7, 0, 0, 99, 99, 31, 7, 0, 7, 0, 0, 99, 99, 63, 7, 0, 7, 0, 0, 99, 99,
    3, 15, 0, 15, 0, 0, 99, 99, 7, 15, 0, 15, 0, 0, 99, 99, 15, 15, 0, 15, 0, 0, 99, 99,
    31, 15, 0, 15, 0, 0, 99, 99, 63, 15, 0, 15, 0, 0, 99, 99, 3, 31, 0, 31, 0, 0, 99, 99,
    7, 31, 0, 31, 0, 0, 99, 99, 15, 31, 0, 31, 0, 0, 99, 99, 31, 31, 0, 31, 0, 0, 99, 99,
    63, 31, 0, 31, 0, 0, 99, 99, 3, 63, 0, 63, 0, 0, 99, 99, 7, 63, 0, 63, 0, 0, 99, 99,
    15, 63, 0, 63, 0, 0, 99, 99, 31, 63, 0, 63, 0, 0, 99, 99, 63, 63, 0, 63, 0, 0, 99, 99,
    3, 3, 0, 0, 0, 3, 99, 99, 7, 3, 0, 0, 0, 3, 99, 99, 15, 3, 0, 0, 0, 3, 99, 99,
    31, 3, 0, 0, 0, 3, 99, 99, 63, 3, 0, 0, 0, 3, 99, 99, 3, 7, 0, 0, 0, 7, 99, 99,
    7, 7, 0, 0, 0, 7, 99, 99, 15, 7, 0, 0, 0, 7, 99, 99, 31, 7, 0, 0, 0, 7, 99, 99,
    63, 7, 0, 0, 0, 7, 99, 99, 3, 15, 0, 0, 0, 15, 99, 99, 7, 15, 0, 0, 0, 15, 99, 99,
    15, 15, 0, 0, 0, 15, 99, 99, 31, 15, 0, 0, 0, 15, 99, 99, 63, 15, 0, 0, 0, 15, 99, 99,
    3, 31, 0, 0, 0, 31, 99, 99, 7, 31, 0, 0, 0, 31, 99, 99, 15, 31, 0, 0, 0, 31, 99, 99,
    31, 31, 0, 0, 0, 31, 99, 99, 63, 31, 0, 0, 0, 31, 99, 99, 3, 63, 0, 0, 0, 63, 99, 99,
    7, 63, 0, 0, 0, 63, 99, 99, 15, 63, 0, 0, 0, 63, 99, 99, 31, 63, 0, 0, 0, 63, 99, 99,
    63, 63, 0, 0, 0, 63, 99, 99, 0, 3, 0, 0, 3, 3, 3, 0, 0, 3, 0, 0, 7, 3, 7, 0,
    0, 3, 0, 0, 15, 3, 15, 0, 0, 3, 0, 0, 31, 3, 31, 0, 0, 3, 0, 0, 63, 3, 63, 0,
    0, 7, 0, 0, 3, 7, 3, 0, 0, 7, 0, 0, 7, 7, 7, 0, 0, 7, 0, 0, 15, 7, 15, 0,
    0, 7, 0, 0, 31, 7, 31, 0, 0, 7, 0, 0, 63, 7, 63, 0, 0, 15, 0, 0, 3, 15, 3, 0,
    0, 15, 0, 0, 7, 15, 7, 0, 0, 15, 0, 0, 15, 15, 15, 0, 0, 15, 0, 0, 31, 15, 31, 0,
    0, 15, 0, 0, 63, 15, 63, 0, 0, 31, 0, 0, 3, 31, 3, 0, 0, 31, 0, 0, 7, 31, 7, 0,
    0, 31, 0, 0, 15, 31, 15, 0, 0, 31, 0, 0, 31, 31, 31, 0, 0, 31, 0, 0, 63, 31, 63, 0,
    0, 63, 0, 0, 3, 63, 3, 0, 0, 63, 0, 0, 7, 63, 7, 0, 0, 63, 0, 0, 15, 63, 15, 0,
    0, 63, 0, 0, 31, 63, 31, 0, 0, 63, 0, 0, 63, 63, 63, 0, 0, 3, 3, 3, 0, 0, 3, 0,
    0, 3, 7, 3, 0, 0, 7, 0, 0, 3, 15, 3, 0, 0, 15, 0, 0, 3, 31, 3, 0, 0, 31, 0,
    0, 3, 63, 3, 0, 0, 63, 0, 0, 7, 3, 7, 0, 0, 3, 0, 0, 7, 7, 7, 0, 0, 7, 0,
    0, 7, 15, 7, 0, 0, 15, 0, 0, 7, 31, 7, 0, 0, 31, 0, 0, 7, 63, 7, 0, 0, 63, 0,
    0, 15, 3, 15, 0, 0, 3, 0, 0, 15, 7, 15, 0, 0, 7, 0, 0, 15, 15, 15, 0, 0, 15, 0,
    0, 15, 31, 15, 0, 0, 31, 0, 0, 15, 63, 15, 0, 0, 63, 0, 0, 31, 3, 31, 0, 0, 3, 0,
    0, 31, 7, 31, 0, 0, 7, 0, 0, 31, 15, 31, 0, 0, 15, 0, 0, 31, 31, 31, 0, 0, 31, 0,
    0, 31, 63, 31, 0, 0, 63, 0, 0, 63, 3, 63, 0, 0, 3, 0, 0, 63, 7, 63, 0, 0, 7, 0,
    0, 63, 15, 63, 0, 0, 15, 0, 0, 63, 31, 63, 0, 0, 31, 0, 0, 63, 63, 63, 0, 0, 63, 0,
};

static inline S32 imax3(S32 a, S32 b, S32 c)
{
    S32 m = a > b ? a : b;
    return m > c ? m : c;
}

static inline S32 ilimit(S32 v, S32 lo, S32 hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline S32 iabs(S32 v)
{
    return v < 0 ? -v : v;
}

static inline U32 ItemSize(const cEntry* en, S32 i)
{
    return (U32)(CRASH_ITEM(en, i + 1) - CRASH_ITEM(en, i));
}

// ----------------------------------------------------------------------------
// Textures (c1 TextureBlock, TextureCopy, pixel_5551_8888)
// ----------------------------------------------------------------------------

void cGfxRegionGet(U32 rgninfo, cGfxRegion* region)
{
    S32 cm = CRASH_RGNINFO_COLOR_MODE(rgninfo);
    const U8* q = &sUvMap[CRASH_RGNINFO_UV_IDX(rgninfo) % 600 * 8];
    S32 ppi, i;

    if (cm > 2)
        cm = 2;
    ppi = 2 << (2 - cm);
    region->x = ((CRASH_RGNINFO_SEGMENT(rgninfo) * 32) + CRASH_RGNINFO_OFFS_X(rgninfo)) * ppi;
    region->y = CRASH_RGNINFO_OFFS_Y(rgninfo) * 4;
    region->w = imax3(q[0], q[2], q[4]) + 1;
    region->h = imax3(q[1], q[3], q[5]) + 1;
    for (i = 0; i < 4; i++) { // texel centers, as the PS1 sampled them
        region->uv[i][0] = (q[i * 2 + 0] + 0.5f) / region->w;
        region->uv[i][1] = (q[i * 2 + 1] + 0.5f) / region->h;
    }
}

// The page's first 16 bytes are its header, which cNS swapped to host order; the PS1
// uploaded them to VRAM as they were, so read them back in file order.
struct cPageReader
{
    const U8* page;
    U8 head[16];
};

static void PageReaderInit(cPageReader* pr, const U8* page)
{
    pr->page = page;
#if CRASH_HOST_BIG_ENDIAN
    U16 a, b;
    U32 w;
    S32 i;

    cPlatformMemCopy(&a, page + 0, 2);
    cPlatformMemCopy(&b, page + 2, 2);
    pr->head[0] = (U8)a;
    pr->head[1] = (U8)(a >> 8);
    pr->head[2] = (U8)b;
    pr->head[3] = (U8)(b >> 8);
    for (i = 4; i < 16; i += 4) {
        cPlatformMemCopy(&w, page + i, 4);
        pr->head[i + 0] = (U8)w;
        pr->head[i + 1] = (U8)(w >> 8);
        pr->head[i + 2] = (U8)(w >> 16);
        pr->head[i + 3] = (U8)(w >> 24);
    }
#else
    cPlatformMemCopy(pr->head, page, 16);
#endif
}

static inline U8 PageByte(const cPageReader* pr, U32 off)
{
    off &= 0xFFFF;
    return off < 16 ? pr->head[off] : pr->page[off];
}

static inline U16 PageHalf(const cPageReader* pr, U32 idx) // little-endian halfword idx
{
    return (U16)(PageByte(pr, idx * 2) | (PageByte(pr, idx * 2 + 1) << 8));
}

static U32 Pixel5551(U16 p, S32 mode, U8* out)
{
    S32 r = (p >> 0) & 0x1F, g = (p >> 5) & 0x1F, b = (p >> 10) & 0x1F, a = p >> 15;

    r = ((r * 510) + 31) / 62;
    g = ((g * 510) + 31) / 62;
    b = ((b * 510) + 31) / 62;
    if (mode == CRASH_BLEND_OPAQUE)
        a = a ? 0xFF : ((r | g | b) == 0 ? 0 : 0xFF);
    else
        a = a ? 0x7F : ((r | g | b) == 0 ? 0 : 0xFF);
    out[0] = (U8)r;
    out[1] = (U8)g;
    out[2] = (U8)b;
    out[3] = (U8)a;
    return 0;
}

void cGfxRegionDecode(const U8* page, U32 colinfo, U32 rgninfo, U8* out, S32 stride)
{
    cGfxRegion rg;
    cPageReader pr;
    U8 palette[256][4];
    S32 cm = CRASH_RGNINFO_COLOR_MODE(rgninfo);
    S32 mode = CRASH_COLINFO_SEMI_TRANS(colinfo);
    S32 x, y, i, n;
    U32 clut;

    cGfxRegionGet(rgninfo, &rg);
    PageReaderInit(&pr, page);
    if (cm > 2)
        cm = 2;
    // CLUTs are rows of 16 colors at (clut_x * 16, clut_y) in the page's 256 halfwords per row
    clut = CRASH_COLINFO_CLUT_X(colinfo) * 16 + CRASH_RGNINFO_CLUT_Y(rgninfo) * 256;
    n = cm == 0 ? 16 : (cm == 1 ? 256 : 0);
    for (i = 0; i < n; i++)
        Pixel5551(PageHalf(&pr, clut + i), mode, palette[i]);

    for (y = 0; y < rg.h; y++) {
        U8* d = out + y * stride;
        U32 row = (U32)(rg.y + y) & 127;
        for (x = 0; x < rg.w; x++, d += 4) {
            U32 px = (U32)(rg.x + x);
            const U8* c;
            U8 tmp[4];
            switch (cm) {
            case 0: { // 4 bits per pixel, 1024 pixels per row, low nibble first
                U32 si = (px & 1023) + row * 1024;
                U8 v = PageByte(&pr, si >> 1);
                c = palette[(si & 1) ? (v >> 4) : (v & 0xF)];
                break;
            }
            case 1: // 8 bits per pixel, 512 per row
                c = palette[PageByte(&pr, (px & 511) + row * 512)];
                break;
            default: // 16 bits per pixel, 256 per row
                Pixel5551(PageHalf(&pr, (px & 255) + row * 256), mode, tmp);
                c = tmp;
                break;
            }
            d[0] = c[0];
            d[1] = c[1];
            d[2] = c[2];
            d[3] = c[3];
        }
    }
}

// ----------------------------------------------------------------------------
// World geometry (c1 SwTransformAndShadeWorlds, GfxLoadWorlds)
// ----------------------------------------------------------------------------

struct cWgeoHeader
{
    S32 trans_x, trans_y, trans_z;
    U32 poly_count;
    U32 vert_count;
    U32 texinfo_count;
    U32 tpag_count;
    U32 is_backdrop;
    U32 tpags[8];
    // U32 texinfos[] (texinfo2: colinfo, rgninfo[, more rgninfos for animated textures])
};

static void SetUv(cGfxVertex* v, const cGfxRegion* rg, S32 corner)
{
    v->u = rg->uv[corner][0];
    v->v = rg->uv[corner][1];
}

S32 cGfxEmitWorld(cEntry* wgeo, U32 animCounter, cGfxTriFunc func, void* context)
{
    return cGfxEmitWorldPolys(wgeo, animCounter, CGFX_POLYS_ALL, func, context);
}

S32 cGfxWorldIsBackdrop(cEntry* wgeo)
{
    if (!wgeo || CRASH_ISERRORCODE(wgeo) || wgeo->type != eCrashEntry_WGEO || wgeo->item_count < 3)
        return 0;
    return ((cWgeoHeader*)CRASH_ITEM(wgeo, 0))->is_backdrop != 0;
}

S32 cGfxEmitWorldPolys(cEntry* wgeo, U32 animCounter, S32 which, cGfxTriFunc func, void* context)
{
    cEntry* pages[8]; // looked up once per call, not per polygon
    U32 pagesLooked = 0;
    cWgeoHeader* h;
    const U32* polys;
    const U8* verts;
    const U32* texinfos;
    U32 polyCount, texWords, i;
    S32 emitted = 0;

    if (!wgeo || CRASH_ISERRORCODE(wgeo) || wgeo->type != eCrashEntry_WGEO || wgeo->item_count < 3)
        return 0;
    h = (cWgeoHeader*)CRASH_ITEM(wgeo, 0);
    if (ItemSize(wgeo, 0) < sizeof(cWgeoHeader))
        return 0;
    polys = (const U32*)CRASH_ITEM(wgeo, 1);
    verts = CRASH_ITEM(wgeo, 2);
    texinfos = (const U32*)(h + 1);
    texWords = (ItemSize(wgeo, 0) - sizeof(cWgeoHeader)) / 4;
    polyCount = CRASH_MIN(h->poly_count, ItemSize(wgeo, 1) / 8);
    U32 vertCount = CRASH_MIN(h->vert_count, ItemSize(wgeo, 2) / 8);

    for (i = 0; i < polyCount; i++) {
        U32 w0 = polys[i * 2 + 0];
        U32 w1 = polys[i * 2 + 1];
        U32 idx[3], tinf, tpag, animMask, animPeriod, animPhase;
        cGfxTri tri;
        S32 k;

        // word 0: anim_phase:5, tpag_idx:3, tinf_idx:12, c_idx:12
        // word 1: :1, anim_mask:4, anim_period:3, b_idx:12, a_idx:12
        animPhase = w0 & 0x1F;
        tpag = (w0 >> 5) & 7;
        tinf = (w0 >> 8) & 0xFFF;
        idx[2] = w0 >> 20;
        animMask = (w1 >> 1) & 0xF;
        animPeriod = (w1 >> 5) & 7;
        idx[1] = (w1 >> 8) & 0xFFF;
        idx[0] = w1 >> 20;
        if (idx[0] >= vertCount || idx[1] >= vertCount || idx[2] >= vertCount || tinf >= texWords)
            continue;
        if (which != CGFX_POLYS_ALL) {
            S32 animates = animMask && CRASH_COLINFO_TEXTURED(texinfos[tinf]);
            if (animates != (which == CGFX_POLYS_ANIMATED))
                continue;
        }

        for (k = 0; k < 3; k++) {
            const U8* v = verts + idx[k] * 8;
            U16 hx, hy;
            S32 x, y, z, z2, z3;
            cPlatformMemCopy(&hx, v + 4, 2); // fx:1, z2:2, x:13
            cPlatformMemCopy(&hy, v + 6, 2); // z3:3, y:13
            x = (S16)hx >> 3;
            y = (S16)hy >> 3;
            z2 = (hx >> 1) & 3;
            z3 = ((S32)(hy << 29)) >> 29; // signed 3 bits
            z = v[3] + (z2 << 8) + (z3 << 10);
            tri.v[k].x = (F32)((S16)(x * 8) + (h->is_backdrop ? 0 : h->trans_x));
            tri.v[k].y = (F32)((S16)(y * 8) + (h->is_backdrop ? 0 : h->trans_y));
            tri.v[k].z = (F32)((S16)(z * 8) + (h->is_backdrop ? 0 : h->trans_z));
            tri.v[k].r = v[0];
            tri.v[k].g = v[1];
            tri.v[k].b = v[2];
            tri.v[k].a = 0xFF;
            tri.v[k].u = tri.v[k].v = 0.0f;
        }
        tri.colinfo = texinfos[tinf];
        tri.rgninfo = 0;
        tri.page = NULL;
        tri.backdrop = h->is_backdrop != 0;
        tri.blend = CRASH_COLINFO_SEMI_TRANS(tri.colinfo);
        if (CRASH_COLINFO_TEXTURED(tri.colinfo) && tinf + 1 < texWords) {
            U32 r = 1;
            if (animMask) {
                r = animCounter >> animPeriod;
                r = (animPhase + r) & ((animMask << 1) | 1);
                r += 1;
            }
            if (tinf + r < texWords) {
                cEntry* page;
                if (!(pagesLooked & (1 << tpag))) {
                    pages[tpag] = NSLookup(&h->tpags[tpag]);
                    pagesLooked |= 1 << tpag;
                }
                page = pages[tpag];
                if (!CRASH_ISERRORCODE(page) && page) {
                    cGfxRegion rg;
                    tri.page = (const U8*)page;
                    tri.rgninfo = texinfos[tinf + r];
                    cGfxRegionGet(tri.rgninfo, &rg);
                    for (k = 0; k < 3; k++)
                        SetUv(&tri.v[k], &rg, k);
                }
            }
        }
        func(&tri, context);
        emitted++;
    }
    return emitted;
}

S32 cGfxForEachTexture(cEntry* en, cGfxTexFunc func, void* context)
{
    S32 count = 0;
    U32 i;

    if (!en || CRASH_ISERRORCODE(en))
        return 0;
    if (en->type == eCrashEntry_WGEO && en->item_count >= 2 && ItemSize(en, 0) >= sizeof(cWgeoHeader)) {
        cWgeoHeader* h = (cWgeoHeader*)CRASH_ITEM(en, 0);
        const U32* polys = (const U32*)CRASH_ITEM(en, 1);
        const U32* texinfos = (const U32*)(h + 1);
        U32 texWords = (ItemSize(en, 0) - sizeof(cWgeoHeader)) / 4;
        U32 polyCount = CRASH_MIN(h->poly_count, ItemSize(en, 1) / 8);
        cEntry* pages[8];
        U32 pagesLooked = 0;
        U32 lastTinf = 0xFFFFFFFF, lastTpag = 0xFFFFFFFF;

        for (i = 0; i < polyCount; i++) {
            U32 w0 = polys[i * 2 + 0];
            U32 w1 = polys[i * 2 + 1];
            U32 tpag = (w0 >> 5) & 7;
            U32 tinf = (w0 >> 8) & 0xFFF;
            U32 animMask = (w1 >> 1) & 0xF;
            U32 r, frames;
            cEntry* page;

            if (tinf >= texWords || !CRASH_COLINFO_TEXTURED(texinfos[tinf]))
                continue;
            if (tinf == lastTinf && tpag == lastTpag) // neighbors often share one
                continue;
            lastTinf = tinf;
            lastTpag = tpag;
            if (!(pagesLooked & (1 << tpag))) {
                pages[tpag] = NSLookup(&h->tpags[tpag]);
                pagesLooked |= 1 << tpag;
            }
            page = pages[tpag];
            if (CRASH_ISERRORCODE(page) || !page)
                continue;
            frames = animMask ? ((animMask << 1) | 1) + 1 : 1; // every rgninfo the animation reaches
            for (r = 1; r <= frames && tinf + r < texWords; r++) {
                func((const U8*)page, texinfos[tinf], texinfos[tinf + r], context);
                count++;
            }
        }
    } else if (en->type == eCrashEntry_TGEO && en->item_count >= 2 && ItemSize(en, 0) >= sizeof(cTgeoHeader)) {
        cTgeoHeader* th = (cTgeoHeader*)CRASH_ITEM(en, 0);
        const U32* texinfos = (const U32*)(th + 1);
        U32 texWords = (ItemSize(en, 0) - sizeof(cTgeoHeader)) / 4;
        const U16* polys = (const U16*)CRASH_ITEM(en, 1);
        U32 polyCount = CRASH_MIN(th->poly_count, ItemSize(en, 1) / 8);
        U32 lastTi = 0xFFFFFFFF;

        for (i = 0; i < polyCount; i++) {
            U32 ti = polys[i * 4 + 3] & 0x7FFF;
            cEntry* page;

            if (ti == lastTi || ti + 2 >= texWords || !CRASH_COLINFO_TEXTURED(texinfos[ti]))
                continue;
            lastTi = ti;
            page = NSLookup((void*)&texinfos[ti + 1]);
            if (CRASH_ISERRORCODE(page) || !page)
                continue;
            func((const U8*)page, texinfos[ti], texinfos[ti + 2], context);
            count++;
        }
    }
    return count;
}

S32 cGfxEmitZone(cEntry* zone, U32 animCounter, cGfxTriFunc func, void* context)
{
    cZoneHeader* header;
    S32 i, emitted = 0;

    if (!zone || CRASH_ISERRORCODE(zone) || zone->type != eCrashEntry_ZDAT || zone->item_count < 1)
        return 0;
    header = (cZoneHeader*)CRASH_ITEM(zone, 0);
    for (i = 0; i < (S32)header->world_count && i < 8; i++) {
        cEntry* wgeo = NSLookup(&header->worlds[i].eid);
        if (!CRASH_ISERRORCODE(wgeo))
            emitted += cGfxEmitWorld(wgeo, animCounter, func, context);
    }
    return emitted;
}

// ----------------------------------------------------------------------------
// Object models (c1 GfxTransformSvtx/Cvtx, SwCalcObjectMatrices, SwTransformSvtx/Cvtx)
// ----------------------------------------------------------------------------

static void MatTranspose(cMat* m)
{
    cMat t = *m;
    S32 i, j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            m->m[i][j] = t.m[j][i];
}

static void MatFromColors(cMat* m, const U16* src)
{
    S32 i, j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            m->m[i][j] = (S16)src[i * 3 + j];
}

struct cModelXform
{
    F32 m[3][3]; // rotation * scale, 1.0 = 4096 * 4096
    F32 t[3];    // world units
};

static void ModelXform(gool_object* obj, const cTgeoHeader* th, cModelXform* x)
{
    cMat rot, scale;
    cAng r;
    cVec s;
    S32 i, j;

    r.x = CRASH_ANGLE12(obj->rot.x - obj->rot.z);
    r.y = CRASH_ANGLE12(obj->rot.y);
    r.z = CRASH_ANGLE12(obj->rot.z);
    s.x = (S16)((obj->scale.x * th->scale_x) >> 12);
    s.y = (S16)((obj->scale.y * th->scale_y) >> 12);
    s.z = (S16)((obj->scale.z * th->scale_z) >> 12);
    cMathRotMatrixYXY(&rot, &r);
    cPlatformMemSet(&scale, 0, sizeof(scale));
    scale.m[0][0] = s.x;
    scale.m[1][1] = s.y;
    scale.m[2][2] = s.z;
    cMathMulMatrix(&rot, &scale);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            x->m[i][j] = rot.m[i][j] * (1.0f / 4096.0f);
    x->t[0] = obj->trans.x * (1.0f / 256.0f);
    x->t[1] = obj->trans.y * (1.0f / 256.0f);
    x->t[2] = obj->trans.z * (1.0f / 256.0f);
}

static inline void ModelPoint(const cModelXform* x, S32 lx, S32 ly, S32 lz, cGfxVertex* v)
{
    v->x = x->t[0] + x->m[0][0] * lx + x->m[0][1] * ly + x->m[0][2] * lz;
    v->y = x->t[1] + x->m[1][0] * lx + x->m[1][1] * ly + x->m[1][2] * lz;
    v->z = x->t[2] + x->m[2][0] * lx + x->m[2][1] * ly + x->m[2][2] * lz;
}

struct cModelLight
{
    cMat light;
    cMat color;
    S32 back[3];
};

static void ModelLight(gool_object* obj, cModelLight* l)
{
    const gool_colors* c = &obj->colors;
    cMat lrotm;
    cAng lrot;

    if (obj->scale.x >= 0)
        lrot.x = obj->rot.x - obj->rot.z;
    else
        lrot.x = -obj->rot.x - obj->rot.z;
    lrot.y = obj->rot.y;
    lrot.z = obj->rot.z;
    lrot.x = CRASH_ANGLE12(-lrot.x);
    lrot.y = CRASH_ANGLE12(-lrot.y);
    lrot.z = CRASH_ANGLE12(-lrot.z);
    cMathRotMatrixYXY(&lrotm, &lrot);
    MatFromColors(&l->light, c->light_mat);
    if (obj->scale.x < 0) {
        l->light.m[0][0] = -l->light.m[0][0];
        l->light.m[1][0] = -l->light.m[1][0];
        l->light.m[2][0] = -l->light.m[2][0];
    }
    MatTranspose(&lrotm);
    cMathMulMatrix(&l->light, &lrotm);
    MatFromColors(&l->color, c->color_mat);
    MatTranspose(&l->color);
    l->back[0] = ((S16)c->color.r * (S16)c->intensity.r) >> 8;
    l->back[1] = ((S16)c->color.g * (S16)c->intensity.g) >> 8;
    l->back[2] = ((S16)c->color.b * (S16)c->intensity.b) >> 8;
}

// c1 SwTransformSvtx gouraud shading of one vertex
static void ShadeVertex(const cModelLight* l, const S8* normal, U32 colinfo, cGfxVertex* v)
{
    S32 n[3], ld[3], c[3], base[3], i;

    for (i = 0; i < 3; i++)
        n[i] = (S32)normal[i] * 256;
    for (i = 0; i < 3; i++) {
        S32 d = (S32)(((S64)l->light.m[i][0] * n[0] + (S64)l->light.m[i][1] * n[1] + (S64)l->light.m[i][2] * n[2]) >> 12);
        ld[i] = ilimit(d, 0, 0x7FFF);
    }
    base[0] = CRASH_COLINFO_R(colinfo);
    base[1] = CRASH_COLINFO_G(colinfo);
    base[2] = CRASH_COLINFO_B(colinfo);
    for (i = 0; i < 3; i++) {
        S64 sum = ((S64)l->back[i] << 12) + (S64)l->color.m[i][0] * ld[0] + (S64)l->color.m[i][1] * ld[1]
                + (S64)l->color.m[i][2] * ld[2];
        S32 v16 = ilimit((S32)(sum >> 12), -0x8000, 0x7FFF);
        v16 = ilimit(((S32)(S16)(base[i] << 4) * v16) >> 12, -0x8000, 0x7FFF);
        c[i] = ilimit(v16 >> 4, 0, 0xFF);
    }
    v->r = (U8)c[0];
    v->g = (U8)c[1];
    v->b = (U8)c[2];
    v->a = 0xFF;
}

// c1 SwTransformCvtx vertex color with the texinfo's tint (shamt 0)
static inline U8 CvtxColor(S32 t, S32 u)
{
    S32 a = iabs(t);
    S32 v = t >= 0 ? a * u : (128 - a) * 255 + (a - 1) * u;
    return (U8)ilimit((v * 32) >> 12, 0, 255);
}

static S32 EmitModel(gool_object* obj, cEntry* vtx, S32 frameIdx, cGfxTriFunc func, void* context)
{
    cSvtxFrame* frame;
    cEntry* tgeo;
    cTgeoHeader* th;
    const U16* polys;
    const U32* texinfos;
    const U8* verts;
    U32 frameSize, vertBytes, texWords, polyCount, i;
    S32 isCvtx = vtx->type == eCrashEntry_CVTX;
    cModelXform x;
    cModelLight light;
    S32 emitted = 0;

    if (frameIdx < 0 || frameIdx >= vtx->item_count)
        return 0;
    frame = (cSvtxFrame*)CRASH_ITEM(vtx, frameIdx);
    frameSize = ItemSize(vtx, frameIdx);
    if (frameSize < sizeof(cSvtxFrame))
        return 0;
    tgeo = NSLookup(&frame->tgeo);
    if (CRASH_ISERRORCODE(tgeo) || !tgeo || tgeo->type != eCrashEntry_TGEO || tgeo->item_count < 2)
        return 0;
    th = (cTgeoHeader*)CRASH_ITEM(tgeo, 0);
    if (ItemSize(tgeo, 0) < sizeof(cTgeoHeader))
        return 0;
    texinfos = (const U32*)(th + 1);
    texWords = (ItemSize(tgeo, 0) - sizeof(cTgeoHeader)) / 4;
    polys = (const U16*)CRASH_ITEM(tgeo, 1);
    polyCount = CRASH_MIN(th->poly_count, ItemSize(tgeo, 1) / 8);
    verts = CRASH_SVTX_VERTICES(frame);
    vertBytes = frameSize - sizeof(cSvtxFrame);

    ModelXform(obj, th, &x);
    if (!isCvtx)
        ModelLight(obj, &light);

    for (i = 0; i < polyCount; i++) {
        const U16* p = &polys[i * 4];
        U32 ti = p[3] & 0x7FFF;
        S32 flat = (p[3] >> 15) & 1;
        U32 colinfo;
        cGfxTri tri;
        S32 k;

        if (p[0] + 6u > vertBytes || p[1] + 6u > vertBytes || p[2] + 6u > vertBytes || ti >= texWords)
            continue;
        colinfo = texinfos[ti];
        for (k = 0; k < 3; k++) {
            const U8* v = verts + p[k];
            S32 lx = ((frame->x - 128) + v[0]) * 4;
            S32 ly = ((frame->y - 128) + v[1]) * 4;
            S32 lz = ((frame->z - 128) + v[2]) * 4;
            ModelPoint(&x, lx, ly, lz, &tri.v[k]);
            tri.v[k].u = tri.v[k].v = 0.0f;
            if (isCvtx) {
                tri.v[k].r = CvtxColor((S8)CRASH_COLINFO_R(colinfo), v[3]);
                tri.v[k].g = CvtxColor((S8)CRASH_COLINFO_G(colinfo), v[4]);
                tri.v[k].b = CvtxColor((S8)CRASH_COLINFO_B(colinfo), v[5]);
                tri.v[k].a = 0xFF;
            } else if (flat) {
                tri.v[k].r = (U8)CRASH_COLINFO_R(colinfo);
                tri.v[k].g = (U8)CRASH_COLINFO_G(colinfo);
                tri.v[k].b = (U8)CRASH_COLINFO_B(colinfo);
                tri.v[k].a = 0xFF;
            } else {
                ShadeVertex(&light, (const S8*)(v + 3), colinfo, &tri.v[k]);
            }
        }
        tri.colinfo = colinfo;
        tri.rgninfo = 0;
        tri.page = NULL;
        tri.backdrop = 0;
        tri.blend = CRASH_COLINFO_SEMI_TRANS(colinfo);
        if (CRASH_COLINFO_TEXTURED(colinfo) && ti + 2 < texWords) { // colinfo, tpage, rgninfo
            cEntry* page = NSLookup((void*)&texinfos[ti + 1]);
            if (!CRASH_ISERRORCODE(page) && page) {
                cGfxRegion rg;
                tri.page = (const U8*)page;
                tri.rgninfo = texinfos[ti + 2];
                cGfxRegionGet(tri.rgninfo, &rg);
                for (k = 0; k < 3; k++)
                    SetUv(&tri.v[k], &rg, k);
            }
        }
        func(&tri, context);
        emitted++;
    }
    return emitted;
}

// c1 GfxTransformSprite: a square facing the camera, 200 units across at scale 1.0
static S32 EmitSprite(gool_object* obj, gool_anim* anim, S32 frameIdx, const F32* right, const F32* up,
                      cGfxTriFunc func, void* context)
{
    static const S32 order[2][3] = { { 0, 1, 3 }, { 3, 2, 0 } };
    const U32* info;
    cEntry* page;
    cGfxRegion rg;
    cGfxVertex corners[4];
    F32 size, cx, cy, cz, s, c;
    S32 i, t, k;

    if (frameIdx < 0 || frameIdx >= anim->length)
        return 0;
    info = (const U32*)(anim + 1) + frameIdx * 2; // texinfo2: colinfo, rgninfo
    page = NSLookup(&anim->eid);
    if (CRASH_ISERRORCODE(page) || !page)
        return 0;
    size = 200.0f * obj->scale.x * (1.0f / 4096.0f);
    if (size < 0.0f)
        size = -size;
    cx = obj->trans.x * (1.0f / 256.0f);
    cy = obj->trans.y * (1.0f / 256.0f);
    cz = obj->trans.z * (1.0f / 256.0f);
    s = cMathSin(CRASH_ANGLE12(obj->rot.z)) * (1.0f / 4096.0f);
    c = cMathCos(CRASH_ANGLE12(obj->rot.z)) * (1.0f / 4096.0f);
    cGfxRegionGet(info[1], &rg);
    for (i = 0; i < 4; i++) {
        F32 lx = (i & 1) ? size : -size; // corners: top left, top right, bottom left, bottom right
        F32 ly = (i & 2) ? -size : size;
        F32 rx = lx * c - ly * s;
        F32 ry = lx * s + ly * c;
        corners[i].x = cx + right[0] * rx + up[0] * ry;
        corners[i].y = cy + right[1] * rx + up[1] * ry;
        corners[i].z = cz + right[2] * rx + up[2] * ry;
        corners[i].r = (U8)CRASH_COLINFO_R(info[0]);
        corners[i].g = (U8)CRASH_COLINFO_G(info[0]);
        corners[i].b = (U8)CRASH_COLINFO_B(info[0]);
        corners[i].a = 0xFF;
        corners[i].u = rg.uv[i][0];
        corners[i].v = rg.uv[i][1];
    }
    for (t = 0; t < 2; t++) {
        cGfxTri tri;
        for (k = 0; k < 3; k++)
            tri.v[k] = corners[order[t][k]];
        tri.page = (const U8*)page;
        tri.colinfo = info[0] | 0x80000000; // sprites are always textured
        tri.rgninfo = info[1];
        tri.blend = CRASH_COLINFO_SEMI_TRANS(info[0]);
        tri.backdrop = 0;
        func(&tri, context);
    }
    return 2;
}

S32 cGfxEmitObject(gool_object* obj, const F32* camRight, const F32* camUp, cGfxTriFunc func, void* context)
{
    gool_anim* anim;
    S32 frameIdx;

    if (!obj || obj->handle.type != GOOL_HANDLE_OBJECT || !obj->anim_seq)
        return 0;
    if (obj->status_b & (GOOL_FLAG_INVISIBLE | GOOL_FLAG_2D))
        return 0;
    anim = obj->anim_seq;
    frameIdx = (S32)(obj->anim_frame >> 8);
    switch (anim->type) {
    case GOOL_ANIM_TYPE_VTX: {
        cEntry* vtx = NSLookup(&anim->eid);
        if (CRASH_ISERRORCODE(vtx) || !vtx)
            return 0;
        if (vtx->type != eCrashEntry_SVTX && vtx->type != eCrashEntry_CVTX)
            return 0;
        return EmitModel(obj, vtx, frameIdx, func, context);
    }
    case GOOL_ANIM_TYPE_SPRITE:
        return EmitSprite(obj, anim, frameIdx, camRight, camUp, func, context);
    default: // fonts, text and fragments are screen-space (HUD)
        return 0;
    }
}
