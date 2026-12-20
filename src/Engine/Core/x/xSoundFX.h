#ifndef XSOUNDFX_H
#define XSOUNDFX_H

#include "xBase.h"
#include "xSoundFXAsset.h"
#include "xSndMgr.h"

struct xSoundFX : xBase
{
    xSoundFXAsset* asset;
    xSndHandle sndHandle;
#if IN_JUL19
    F32 cachedOuterDistSquared;
#endif
};

#if !RAT && !ROTU
void xSoundFXEnvironmentalStreamSceneExit();
#endif
#if IN_JUL19
void xSoundFXUpdateEnvironmentalStreamSounds(xSoundFX* pSoundFXList, U32 numSounds);
#endif
void xSoundFXInit(void* t, void* asset);
void xSoundFXInit(xSoundFX* t, xSoundFXAsset* asset);
void xSoundFXSave(xSoundFX* ent, xSerial* s); // UNUSED
void xSoundFXLoad(xSoundFX* ent, xSerial* s); // UNUSED
void xSoundFXReset(xSoundFX* ent);
#if RAT || ROTU
void xSoundFXUpdate(xSoundFX* pSoundFX); // UNUSED
#endif
void xSoundFXEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam = NULL, xBase* = NULL, U32 = 0);
xSoundFX* xSoundFXGet(U32 soundfxID);

#endif
