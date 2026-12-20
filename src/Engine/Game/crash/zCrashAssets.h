#ifndef ZCRASHASSETS_H
#define ZCRASHASSETS_H

// Crash Bandicoot data as HIP/HOP assets, instead of NSD/NSF files on the disc.
//
// Every entry of a Crash level is an asset of its own, tagged with the name of its format
// (the c1 decompilation's src/formats/<name>.h):
//
//   'CVTX' colored model frames      'MIDI' music
//   'GOOL' GOOL executables          'PBAK' demo playback
//   'IMAG' images                    'SLST' sort lists
//   'INST' instruments               'SVTX' model frames
//   'IPAL' palettes                  'TGEO' model geometry
//   'MDAT' map data                  'WGEO' world geometry
//                                    'ZDAT' zones
//
// and texture pages, which have no format header, are 'TPAG' assets. An asset's data is the
// entry as it was in its NSF page (or the whole 64 KB texture page), in the PS1's byte order:
// what Crash tools export. Each is readied in place when it loads (byte-swapped, its item
// offsets turned into pointers); the scene's Crash level is every such asset that's loaded,
// found by the EIDs inside them as the PS1 found them in its pages.
//
// GOOL executables still find each other through an exec map, built from their own headers
// (a GOOL entry's first word is its exec map index). Crash entities (zCrashEnt, 'CENT') name
// the executable they run by its asset ID.

#include "types.h"

struct cEntry;

#define ZCRASH_ASSET_TAG_COUNT 14
extern const U32 gCrashAssetTags[ZCRASH_ASSET_TAG_COUNT];

// The asset type read callback for all of the tags above
void* zCrashAsset_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);

// Makes the scene's Crash level from the Crash assets loaded (the scene's and persistent
// ones), once per scene. Returns the number of entries in it (0 is a level with none).
S32 zCrashAssets_LoadLevel();

// The entry an asset holds, if it's a readied Crash entry of the given type
// (eCrashEntry_*, or -1 for any); NULL otherwise
cEntry* zCrashAssets_Entry(U32 assetID, S32 type);

#endif
