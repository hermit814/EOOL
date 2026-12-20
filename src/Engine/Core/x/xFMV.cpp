#include "xCommon.h"
#include "xFMV.h"

#include "xPad.h"
#include "xSndMgr.h"
#include "zGame.h"
#include "zGlobals.h"
#include "zScene.h"
#include "xutil.h"
#include "zMenu.h"

#include "decomp.h"

#include <bink.h>

static void DefaultFMVPauseSoundCB(bool doPause);

static F32 sFMVVolumeScale = 1.0f;
static xFMVPauseSoundCallback sxFMVPauseSoundCB = DefaultFMVPauseSoundCB;

void xFMVPauseSound(bool doPause)
{
    sxFMVPauseSoundCB(doPause);
    if (doPause)
#if RAT || ROTU
        xSndMgrUpdate(0.0f);
#else
        xSndMgrUpdate();
#endif
}

static void DefaultFMVPauseSoundCB(bool doPause)
{
#if !IN_JUL19
    if (zGameIsPaused()) {
        xSndMgrPauseSounds(xSndCat_UI, doPause);

#if RAT || ROTU
#if RAT || IN2_SEP15
        if (globals.sceneCur && globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
#else
        if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
#endif
            if (zMenuRunning()) {
                xSndMgrPauseSounds(xSndCat_ALL, doPause);
            }
        }
        if (doPause) {
            xSndMgrStopSounds(xSndCat_DIALOG, true);
        }
#else
        if (zMenuRunning()) {
            xSndMgrPauseSounds(xSndCat_MUSIC, doPause);
        }
#endif
    } else {
#endif
        xSndMgrPauseSounds(xSndCat_ALL, doPause);
#if !IN_JUL19
    }
#endif
}

S32 xFMVGetBinkCompliantVolume()
{
#if RAT || ROTU
    S32 volume = (S32)(32768.0f * xSndMixerGetOutputVolume(xSndCat_CUTSCENE) * sFMVVolumeScale);
#else
    S32 volume = (S32)(32768.0f * xSndMgrGetDampedVolume(xSndCat_CUTSCENE) * sFMVVolumeScale);
#endif
    return volume;
}

RwTexture* xFMVGetTexture(MOVIE* pMovie, U16 looping, U16 freezeframed, U32 startframe, U32 endframe, U32)
{
    if (!pMovie) {
        iprintf("NULL MOVIE ERROR ENCOUNTERED\n");
        return NULL;
    }
#if !IN_SEP12 && !IN_SEP13 && !IN_JUL19
    if (!pMovie->hBink) {
        return NULL;
    }
#endif

    if (endframe == 0) {
        endframe = pMovie->hBink->Frames;
    }
    if (pMovie->hBink->LastFrameNum == 0xFFFFFFFF) {
        BinkGoto(pMovie->hBink, startframe + 1, 0);
    }

#if DEBUG || RELEASE
    if (xDebugModeGet() == 18) {
        S32 frameSkipped;
        DECOMP_FORCEREGISTER(frameSkipped);
        xprintf("Time Code:       %02d:%02d:%02d:%02d\nFrame %d/%d\nSkipped %d\n",
                pMovie->hBink->FrameNum / (30 * 60 * 40), pMovie->hBink->FrameNum / (30 * 60) % 60, pMovie->hBink->FrameNum / 30 % 60, pMovie->hBink->FrameNum % 30, pMovie->hBink->FrameNum, pMovie->hBink->Frames, pMovie->hBink->skippedblits);
    }
#endif

    RwRaster* pBinkRaster = RwTextureGetRaster(pMovie->pBinkTexture);

    if (!BinkWait(pMovie->hBink)) {
        BinkDoFrame(pMovie->hBink);

#if IN_SEP12 || IN_SEP13 || IN_JUL19
        RwUInt8* pBits = RwRasterLock(pMovie->pBinkRaster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);

        RwInt32 format = RwRasterGetFormat(pMovie->pBinkRaster);
        RwInt32 pixformat = format & rwRASTERFORMATPIXELFORMATMASK;
        xASSERT_L(194, pBits);
        RwInt32 nDestPitch = RwRasterGetStride(pMovie->pBinkRaster);
        S32 bFailed = BinkCopyToBuffer(pMovie->hBink, pBits, nDestPitch, RwRasterGetHeight(pMovie->pBinkRaster), 0, 0, BINKCOPYALL | BINKSURFACE32);
#else
        RwUInt8* pBits = RwRasterLock(pBinkRaster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);

        RwInt32 format = RwRasterGetFormat(pBinkRaster);
        RwInt32 pixformat = format & rwRASTERFORMATPIXELFORMATMASK;
        xASSERT_L(194, pBits);
        RwInt32 nDestPitch = RwRasterGetStride(pBinkRaster);
        S32 bFailed = BinkCopyToBuffer(pMovie->hBink, pBits, nDestPitch, RwRasterGetHeight(pBinkRaster), 0, 0, BINKCOPYALL | BINKSURFACE32);
#endif
        xASSERT_L(197, !bFailed);
#if RAT || ROTU
        if (bFailed)
            return NULL;
#endif
#if IN_SEP12 || IN_SEP13 || IN_JUL19
        RwRaster* pNullOnErr = RwRasterUnlock(pMovie->pBinkRaster);
#else
        RwRaster* pNullOnErr = RwRasterUnlock(pBinkRaster);
#endif
        xASSERT_L(201, pNullOnErr);

        if (pMovie->hBink->Paused != freezeframed) {
            BinkPause(pMovie->hBink, freezeframed);
        }

        if (looping) {
            if (endframe == pMovie->hBink->LastFrameNum) {
                if (startframe != 0) {
                    BinkGoto(pMovie->hBink, startframe, 0);
                }
            }
            BinkNextFrame(pMovie->hBink);
            BinkWait(pMovie->hBink);
        }
        else if (endframe != pMovie->hBink->LastFrameNum) {
            BinkNextFrame(pMovie->hBink);
            BinkWait(pMovie->hBink);
        }
    }
    return pMovie->pBinkTexture;
}
