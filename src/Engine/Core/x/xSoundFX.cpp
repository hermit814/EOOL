#include "xCommon.h"
#include "xSoundFX.h"

#include "xPad.h"
#include "zEvent.h"
#include "xstransvc.h"
#include "xRand.h"
#include "zMusic.h"
#include "zGame.h"
#include "zScene.h"
#include "xGlobals.h"

#include "decomp.h"

static void xSoundFXPlay(xSoundFX* t);
static void xSoundFXStop(xSoundFX* t);
#if !RAT && !ROTU
static void xSoundFXUpdate(xSoundFX* pSoundFX);

static xSoundFX* s_managedEnvSoundFX[1] = { NULL };

void xSoundFXEnvironmentalStreamSceneExit()
{
    memset(s_managedEnvSoundFX, 0, sizeof(s_managedEnvSoundFX));
}
#endif

#if IN_JUL19
void xSoundFXUpdateEnvironmentalStreamSounds(xSoundFX* pSoundFXList, U32 numSounds)
{
    static xSoundFX* bestSoundFX[1];
    static F32 bestDist2[1];
    U32 i;

    for (i = 0; i < numSounds; i++) {
        xSoundFXUpdate(&pSoundFXList[i]);
    }

    memset(bestSoundFX, 0, sizeof(bestSoundFX));

    for (i = 0; i < numSounds; i++) {
        xSoundFX* sfx = &pSoundFXList[i]; // FAKEMATCH: fake temp

        if (xSndMgrIsEnvironmentalStream(sfx->asset->soundAsset) &&
            xSoundFXIsSoundFXPlaying(sfx->asset)) {
            xVec3 playPos;
            xSndMgrProcessSoundPosition(&sfx->asset->pos, &playPos);

            xVec3 delta = gSnd.pos - playPos;
            F32 dist2 = xVec3Length2(&delta); // FAKEMATCH: fake temp

            if (dist2 > sfx->cachedOuterDistSquared) continue;

            for (S32 j = 0; j < 1; j++) {
                if (!bestSoundFX[j]) {
                    bestSoundFX[j] = sfx;
                    bestDist2[j] = dist2;
                    goto next;
                }

                if (xSndMgrGetPriority(bestSoundFX[j]->asset->soundAsset, false, false) <
                    xSndMgrGetPriority(sfx->asset->soundAsset, false, false)) {
                    bestSoundFX[j] = sfx;
                    bestDist2[j] = dist2;
                    goto next;
                }
            }

            for (S32 j = 0; j < 1; j++) {
                if (xSndMgrGetPriority(bestSoundFX[j]->asset->soundAsset, false, false) ==
                        xSndMgrGetPriority(sfx->asset->soundAsset, false, false) &&
                    bestDist2[j] > dist2) {
                    bestSoundFX[j] = sfx;
                    bestDist2[j] = dist2;
                    break;
                }
            }
        }
    next:;
    }

    for (S32 j = 0; j < 1; j++) {
        bool found = false;

        for (i = 0; i < 1; i++) {
            if (s_managedEnvSoundFX[j] == bestSoundFX[i]) {
                bestSoundFX[i] = NULL;
                found = true;
                break;
            }
        }

        if (!found && s_managedEnvSoundFX[j]) {
            xSoundFXStop(s_managedEnvSoundFX[j]);
            s_managedEnvSoundFX[j] = NULL;
        }
    }

    for (S32 j = 0; j < 1; j++) {
        if (bestSoundFX[j]) {
            for (i = 0; i < 1; i++) {
                if (!s_managedEnvSoundFX[i]) {
                    s_managedEnvSoundFX[i] = bestSoundFX[j];
                    break;
                }
            }

            xSoundFXPlay(bestSoundFX[j]);
        }
    }
}
#endif

static bool xSoundFXWillSendDone(xSoundFX* pSoundFX)
{
    if (pSoundFX->linkCount > 0) {
        const xLinkAsset* idx = pSoundFX->link;
        xASSERT_L(62, idx);

        for (S32 i = 0; i < pSoundFX->linkCount; i++, idx++) {
            if (idx->srcEvent == eEventDone)
                return true;
        }
    }
    return false;
}

void xSoundFXInit(void* t, void* asset)
{
    xSoundFXInit((xSoundFX*)t, (xSoundFXAsset*)asset);
}

void xSoundFXInit(xSoundFX* t, xSoundFXAsset* asset)
{
    xASSERT_L(80, t);
    xASSERT_L(81, asset);

    xBaseInit(t, asset);

    t->eventFunc = xSoundFXEventCB;
    t->asset = asset;

    if (!xSoundFXIsHandleSet(asset)) {
        t->asset->soundAsset = xSndMgrGetSoundGroup(t->asset->soundAssetID);
        if (asset->soundAsset != ISND_INVALID_SND_GROUP_HANDLE) {
            xSoundFXSetHandleSet(asset, true);
        }
    }
    if (t->linkCount > 0)
        t->link = (xLinkAsset*)((U8*)t->asset + sizeof(xSoundFXAsset));
    else
        t->link = NULL;

    if (xSoundFXWillSendDone(t)) {
        xSoundFXSetSendsDone(asset, true);
    }
#if DEBUG || RELEASE
    if (xSndMgrIsLoopedStream(asset->soundAsset) && xSoundFXSendsDone(asset)) {
        xFAIL_FMT_L(109, "SoundFX '%s' will never send DONE event because it loops",
                    xSTAssetName(t->id));
    }
#endif

    t->sndHandle = XSNDMGR_INVALID_SND_HANDLE;
    xSoundFXSetSoundFXPlaying(t->asset, false);

#if IN_JUL19
    t->cachedOuterDistSquared = xSndMgrGetOuterRadius(t->asset->soundAsset);
    t->cachedOuterDistSquared *= t->cachedOuterDistSquared;
#endif
}

DECOMP_FORCEACTIVE("ent", "s")

void xSoundFXReset(xSoundFX* ent)
{
    xASSERT_L(155, ent);
    xASSERT_L(156, ent->asset);

    xBaseReset(ent, ent->asset);
}

void xSoundFXUpdate(xSoundFX* pSoundFX)
{
    if (xSoundFXSendsDone(pSoundFX->asset) && pSoundFX->sndHandle != XSNDMGR_INVALID_SND_HANDLE &&
        !xSndMgrIsPlaying(pSoundFX->sndHandle)) {
        pSoundFX->sndHandle = XSNDMGR_INVALID_SND_HANDLE;
        xSoundFXSetSoundFXPlaying(pSoundFX->asset, false);
        zEntEvent(pSoundFX, pSoundFX, eEventDone);
    }
}

void xSoundFXEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    xSoundFX* t = (xSoundFX*)to;
    xASSERT_L(204, t);

    switch (toEvent) {
    case eEventReset:
#if RAT || ROTU
    case eEventDebugReset:
#endif
        xSoundFXReset(t);
        break;
    case eEventPlay:
        xSoundFXSetSoundFXPlaying(t->asset, true);
#if !RAT && !ROTU
        if (!xSndMgrIsEnvironmentalStream(t->asset->soundAsset))
#endif
        xSoundFXPlay(t);
        break;
    case eEventPlayMaybe:
        if (xrand_RandomChoice(100) >= toParam[0]) {
            xSoundFXSetSoundFXPlaying(t->asset, true);
#if !RAT && !ROTU
            if (!xSndMgrIsEnvironmentalStream(t->asset->soundAsset))
#endif
            xSoundFXPlay(t);
        }
        break;
    case eEventStop:
        if (t->sndHandle != XSNDMGR_INVALID_SND_HANDLE) {
            xSoundFXSetSoundFXPlaying(t->asset, false);
#if !RAT && !ROTU
            if (!xSndMgrIsEnvironmentalStream(t->asset->soundAsset))
#endif
            xSoundFXStop(t);
        }
        break;
    case eEventPause:
        while (true) {
            xFAIL_FMT_L(266, "SoundFX received pause event - event not implemented");
        }
        break;
#if RAT || ROTU
    case eEventChangeVolume:
    {
        F32 destVolume = toParam[0];
        if (destVolume < 0.0f || destVolume > 1.0f) {
            xFAIL_FMT_L(281,
                        "SoundFX Change Volume event: Param1-destVolume needs to be between 0.0 and 1.0");
            if (destVolume < 0.0f) destVolume = 0.0f; else if (destVolume > 1.0f) destVolume = 1.0f;
        }
        xSndMgrFade(t->sndHandle, toParam[1], destVolume);
        break;
    }
    case eEventFadeVolume:
    {
        F32 startVolume = toParam[0];
        if (startVolume < 0.0f || startVolume > 1.0f) {
            xFAIL_FMT_L(293,
                        "SoundFX Change Volume event: Param1-startVolume needs to be between 0.0 and 1.0");
            if (startVolume < 0.0f) startVolume = 0.0f; else if (startVolume > 1.0f) startVolume = 1.0f;
        }
        F32 destVolume = toParam[1];
        if (destVolume < 0.0f || destVolume > 1.0f) {
            xFAIL_FMT_L(300,
                        "SoundFX Change Volume event: Param2-destVolume needs to be between 0.0 and 1.0");
            if (destVolume < 0.0f) destVolume = 0.0f; else if (destVolume > 1.0f) destVolume = 1.0f;
        }
        xSndMgrFade(t->sndHandle, toParam[2], startVolume, destVolume);
        break;
    }
#endif
    }
}

#if RAT || ROTU
static bool xSoundFXEnsureFreeAudioStream(bool willingToStopMainGameMusic)
{
    bool haveFreeStreamedVoice;

    if (haveFreeStreamedVoice = iSndGetFreeStreamInfo(0)) {
        return true;
    }

    xSndMgrStopPausedSounds(xSndCat_DIALOG);
    if (haveFreeStreamedVoice = iSndGetFreeStreamInfo(0)) {
        iprintf("Cancelled Dialog to get a streamed voice\n");
        return true;
    }

    if (willingToStopMainGameMusic) {
        zMusicKill();
    }
    haveFreeStreamedVoice = iSndGetFreeStreamInfo(0);
    if (haveFreeStreamedVoice) {
        iprintf("Cancelled Music to get a streamed voice\n");
        return true;
    }

    xSndMgrStopPausedSounds(xSndCat_DIALOG_3D);
    if (haveFreeStreamedVoice = iSndGetFreeStreamInfo(0)) {
        iprintf("Cancelled 3D Dialog to get a streamed voice\n");
        return true;
    }

    xFAIL_MSG_L(369, "No streamed voice available. Some audio may not play.");
    return false;
}
#endif

static void xSoundFXPlay(xSoundFX* t)
{
    xASSERT_L(376, xSoundFXIsSoundFXPlaying(t->asset));

    if (t->sndHandle != XSNDMGR_INVALID_SND_HANDLE) {
#if RAT || ROTU
        if (!zGameIsPaused() || !xSndMgrIsDialogPlaying() || xSndMgr_GetGroup(t->asset->soundAsset)->header.eSoundCategory != xSndCat_DIALOG) {
#endif
            xSndMgrStop(t->sndHandle);
#if RAT || ROTU
        }
#endif
    }

    S32 sndFlags = 0;

    if (xSoundFXIsAttached(t->asset)) {
        xEnt* ent = (xEnt*)zSceneFindObject(t->asset->attachID);
        if (!ent) {
            xFAIL_FMT_L(394, "SoundFX '%s' can't find entity %X", xSTAssetName(t->id),
                        t->asset->attachID);
        } else {
            sndFlags |= xSnd_FOLLOW;
            t->sndHandle = xSndMgrPlay(t->asset->soundAsset, sndFlags, xEntGetPos(ent), NULL, ent);
        }
#if RAT
    } else if (t->asset->soundAsset != ISND_INVALID_SND_GROUP_HANDLE) {
#else
    } else {
#endif
#if RAT || ROTU
        if (!zGameIsPaused() || !xSndMgrIsDialogPlaying() || xSndMgr_GetGroup(t->asset->soundAsset)->header.eSoundCategory != xSndCat_DIALOG) {
            if (!zGameIsPaused() || !xSndMgrIsStream(t->asset->soundAsset) || xSoundFXEnsureFreeAudioStream(true)) {
#endif
                t->sndHandle = xSndMgrPlay(t->asset->soundAsset, sndFlags, &t->asset->pos);
#if RAT || ROTU
            }
        }
#endif
    }
}

static void xSoundFXStop(xSoundFX* t)
{
    xSndMgrStop(t->sndHandle);
}

xSoundFX* xSoundFXGet(U32 soundfxID)
{
    zScene* s = xglobals->sceneCur;
    S32 count = s->baseCount[eBaseTypeSoundFX];
    xSoundFX* sfx = NULL;
    for (S32 i = 0; i < count; i++) {
        sfx = (xSoundFX*)s->baseList[eBaseTypeSoundFX] + i;
        if (sfx->id == soundfxID)
            break;
    }
    return sfx;
}
