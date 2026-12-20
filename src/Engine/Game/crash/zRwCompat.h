#ifndef ZRWCOMPAT_H
#define ZRWCOMPAT_H

// Engine side of loading RenderWare 3.0 to 3.4 assets with the GameCube's RenderWare
// 3.7.0.2, which reads only 3.5.0.0 and newer (zRwClump does the rewriting):
//  - MODL: the clump rewritten before iModelFileNew reads it;
//  - JSP:  the clump part rewritten before xJSP_MultiStreamRead reads it;
//  - RWTX: the texture dictionary's chunks restamped before RwTexDictionaryStreamRead.
// Assets already 3.5 or newer are read as they are. Each conversion, or why one couldn't be
// done, is logged ([crash], zGoolLog).

#include "types.h"

// The library ID this RenderWare stamps on the chunks it writes
U32 zRwCompat_LibraryID();

// MODL: the clump rewritten for this RenderWare, or NULL to read the data as it is (free it
// with zRwCompat_Free once read)
void* zRwCompat_ConvertClump(void* indata, U32 insize, U32 assetid, U32* outsize);

// JSP: the asset with its clump rewritten, the chunks after it as they are, or NULL to read the
// data as it is. *keep: whether the data must outlive the read (it holds chunks the JSP keeps
// pointing into): then hand it to zRwCompat_KeepForJSP, else free it once read.
void* zRwCompat_ConvertJSP(void* indata, U32 insize, U32 assetid, U32* outsize, S32* keep);
void zRwCompat_KeepForJSP(void* jsp, void* buffer);
void zRwCompat_FreeForJSP(void* jsp); // JSP_Unload

// RWTX: the texture dictionary restamped, or NULL to read the data as it is (free it once read)
void* zRwCompat_ConvertTXD(void* indata, U32 insize, U32 assetid, U32* outsize);

// Logs what an RWTX that didn't load holds (its texture native's version and first words)
void zRwCompat_ReportTXD(void* indata, U32 insize, U32 assetid);

void zRwCompat_Free(void* p);

#endif
