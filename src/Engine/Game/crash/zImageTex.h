#ifndef ZIMAGETEX_H
#define ZIMAGETEX_H

// Image file texture assets: PNG, BMP and Sun RAS files packed as assets of the types
// 'PNG ', 'BMP ' and 'RAS ' (their file extensions) load as RwTextures, the same thing an
// RWTX asset gives, so anything that looks a texture up by asset ID gets one. Models find
// them by texture name too: iSystem's texture read callback looks for "<name>.png",
// "<name>.bmp" and "<name>.ras" after "<name>.rw3".
//
// Images are converted to 32-bit RGBA, resized to powers of two (at most 1024) when they
// aren't, and made into a texture raster in whatever format the GameCube RenderWare picks
// for the image (RwImageFindRasterFormat).
//
// PNG decoding is LodePNG (zlib license, by way of librw); BMP and RAS are decoded here,
// following librw's readers for BMP.

#include "types.h"

void* zImageTex_PNG_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
void* zImageTex_BMP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
void* zImageTex_RAS_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
void zImageTex_Unload(void* userdata, U32 assetid);

// The texture asset for a texture name, among the image asset types (NULL if none)
struct RwTexture;
RwTexture* zImageTex_FindByName(const char* name);

// A texture from 32-bit RGBA pixels (top row first), named 'name' (or after the asset)
RwTexture* zImageTex_Create(const U8* rgba, S32 w, S32 h, const char* name, U32 assetid);

#endif
