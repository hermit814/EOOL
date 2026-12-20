#ifndef ZRWTEXNATIVE_H
#define ZRWTEXNATIVE_H

// RenderWare texture natives from other platforms, decoded to RGBA images: Direct3D 8 and
// Direct3D 9 (PC), Xbox and PlayStation 2, of any RenderWare 3 version, in their raster
// formats (16-, 24- and 32-bit color, luminance, 4- and 8-bit palettes, DXT1/3/5, Xbox
// swizzling, PS2 GS memory layouts). A GameCube texture native is left for RenderWare to
// read. Only the top mipmap level is decoded; the engine builds its own raster from it.
// The layouts follow librw (d3d8.cpp, d3d9.cpp, xbox.cpp, ps2raster.cpp). No RenderWare
// calls are made here.

#include "types.h"

#define ZRWTEX_FAIL 0
#define ZRWTEX_DECODED 1
#define ZRWTEX_GAMECUBE 2 // this platform's own: RenderWare reads it

#define ZRW_PLATFORM_PS2 4
#define ZRW_PLATFORM_XBOX 5
#define ZRW_PLATFORM_GAMECUBE 6
#define ZRW_PLATFORM_D3D8 8
#define ZRW_PLATFORM_D3D9 9
#define ZRW_FOURCC_PS2 0x00325350 // "PS2\0"

struct zRwImage
{
    char name[33];
    char mask[33];
    U32 filterAddressing;
    S32 width;
    S32 height;
    U8* rgba; // width * height * 4, from zBspAlloc
};

// body: a Texture Native chunk's body (its Struct child first); version: that chunk's
U32 zRwTexNative_Platform(const U8* body, U32 size);
S32 zRwTexNative_Decode(const U8* body, U32 size, U32 version, zRwImage* out, char* err, U32 errSize);
void zRwImage_Free(zRwImage* img);

// DXT blocks (n: 1, 3 or 5) to RGBA; w, h: the image's size
void zRwDecodeDXT(S32 n, const U8* src, U32 srcSize, S32 w, S32 h, U8* rgba);

#endif
