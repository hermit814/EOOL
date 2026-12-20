#ifndef ZRWTEX_H
#define ZRWTEX_H

// RenderWare texture dictionaries from any platform and RenderWare 3 version:
//  - 'TXD ' assets (whole .txd files) load every texture in them, and models find those
//    textures by name (iSystem's texture read callback asks zRwTex_FindByName after the
//    "<name>.rw3" assets);
//  - 'RWTX' assets whose texture isn't a GameCube one are decoded here instead of failing.
// GameCube texture natives are read by RenderWare as before; Direct3D 8, Direct3D 9, Xbox
// and PS2 ones are decoded to RGBA (zRwTexNative) and made into GameCube textures.

#include "types.h"

struct RwTexture;

void* zRwTex_TXD_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
void zRwTex_TXD_Unload(void* userdata, U32 assetid);

// For RWTX_Read: TRUE when the texture dictionary's first texture is another platform's,
// with the texture made from it in *tex (NULL if it couldn't be)
S32 zRwTex_ReadForeignRWTX(void* indata, U32 insize, U32 assetid, RwTexture** tex);

// A texture from the loaded 'TXD ' assets, by name (case doesn't matter)
RwTexture* zRwTex_FindByName(const char* name);

#endif
