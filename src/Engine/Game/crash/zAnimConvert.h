#ifndef ZANIMCONVERT_H
#define ZANIMCONVERT_H

// RenderWare animation files as animation assets: SKA (the legacy RpSkin/RpHAnim keyframe
// file) and ANM (an RtAnimAnimation chunk with standard HAnim keyframes, RenderWare 3.x)
// packed as assets of the types 'SKA ' and 'ANM ' (their file extensions) are converted,
// when they load, into EvilEngine's own skeletal animation format (SKB1, what ANIM assets
// hold), so they play anywhere an ANIM asset does: animation tables, xAnimFile, the model
// viewer.
//
// RenderWare keyframes are per bone, with times in seconds; SKB1 keeps compressed
// quaternions and 16-bit translations, with key times on a 30 Hz clock. The reading follows
// librw (anim.cpp's Animation::streamRead / streamReadLegacy, hanim.cpp's keyframes);
// either byte order is accepted.

#include "types.h"

void* zAnimConvert_SKA_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
void* zAnimConvert_ANM_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
void zAnimConvert_Unload(void* userdata, U32 assetid);

// 'BNIM': the older EvilEngine ANIM layout (32-bit key count, full 16-bit quaternions,
// float key times), rewritten into the current one
void* zAnimConvert_BNIM_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
void* zAnimConvert_OldSKBtoSKB(const void* data, U32 size, U32* outsize, U32 assetid);

// The conversion itself (data: the file's bytes); the result comes from RwMalloc, NULL on
// failure
void* zAnimConvert_ToSKB(const void* data, U32 size, S32 isANM, U32* outsize, U32 assetid);

// An animation asset's data in ANIM's format, by asset ID, for whatever plays animations by
// ID (animation lists, simple objects): ANIM assets as they are, SKA, ANM and BNIM converted
// (by their read handler as they load, or here, once, if the package didn't run it). An
// animation list (ALST) gives its first animation. NULL if the asset isn't there or can't be
// converted.
void* zAnimConvert_FindAnim(U32 assetid, U32* size);

// Frees what zAnimConvert_FindAnim converted itself (at scene exit)
void zAnimConvert_FreeFound();

#endif
