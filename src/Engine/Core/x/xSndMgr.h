#ifndef XSNDMGR_H
#define XSNDMGR_H

#include "iSnd.h"
#include "xMath3.h"
#include "xSnd.h"
#include "xSndGroup.h"
#include "xString.h"

struct xEnt;

#define XSNDMGR_INVALID_SND_HANDLE ((xSndHandle)0xFFFFFFFF)

#if RAT || ROTU
enum xSndMixerFaderName
{
    xSndMixerFader_NONE = -1,
    xSndMixerFader_CATEGORY_FADERS_START,
    xSndMixerFader_GAME_3D = 0,
    xSndMixerFader_GAME_2D,
    xSndMixerFader_DIALOG,
    xSndMixerFader_DIALOG_3D,
    xSndMixerFader_MUSIC,
    xSndMixerFader_CUTSCENE,
    xSndMixerFader_UI,
    xSndMixerFader_GROUP_FADERS_START,
    xSndMixerFader_MUSIC_GROUP = xSndMixerFader_GROUP_FADERS_START,
    xSndMixerFader_SFX_GROUP,
    xSndMixerFader_FADERS_END
};
#endif

enum
{
    xSndCat_ALL = -3, // GUESSED NAME
    xSndCat_ALL_BUT_MUSIC = -2, // GUESSED NAME
    xSndCat_GAME_3D = 0,
    xSndCat_GAME_2D, // GUESSED NAME
    xSndCat_DIALOG, // GUESSED NAME
#if RAT || ROTU
    xSndCat_DIALOG_3D,
#endif
    xSndCat_MUSIC, // GUESSED NAME
    xSndCat_CUTSCENE, // GUESSED NAME
    xSndCat_UI, // GUESSED NAME
    xSndCat_FIRST_CATEGORY = xSndCat_GAME_3D,
    xSndCat_LAST_CATEGORY = xSndCat_UI
};

enum xSndEffect
{
    xSndEffect_NONE,
    xSndEffect_CAVE,
    xSndEffect_MAX_TYPES
};

extern xSndEffect m_eCurrentEffect;
extern U32 gCurrSoundMemoryUsed;
extern U32 gHighwaterSoundMemoryUsed;
extern U32 gNumStreamsOpened;
extern U32 gNumStreamsClosed;

struct xIniFile;

void xSndMgr_ParseINI(xIniFile* ini);
#if RAT || ROTU
S32 xSndMgrGetVoiceIndex(xSndHandle& xHandle);
#endif
xSndGroup* xSndMgr_AllocGroup(U8 nSoundAssets);
void xSndMgrInit();
#if RAT || ROTU
void xSndMgrSetListenerSpringType(eSndListenerSpringType type);
#endif
void xSndMgrSelectListenerMode(xSndListener Mode);
void xSndMgrSetEffect(xSndEffect Effect);
xSndEffect xSndMgrGetEffect();
void xSndMgrSetListenerMatrix(xSndListener ListenerType, const xMat4x3* pMat); // UNUSED
void xSndMgrProcessSoundPosition(const xVec3* pActual, xVec3* pProcessed);
#if RAT || ROTU
void xSndMgr_UpdateListenerPosition(F32 dt);
void xSndMgr_InitListenerPosition();
#else
void xSndMgr_UpdateListenerPosition();
#endif
bool xSndMgr_UpdateVoicePosition(xSndVoiceInfo* pVoice);
#if RAT || ROTU
xSndVoiceInfo* xSndMgr_GetFreeVirtualVoiceInfo(U32 priority, S32 flags, bool virtualOnly);
void xSndMgr_Stop(xSndVoiceInfo* pVoice, bool bFreeRef = true);
#else
#if IN_JUL19
xSndVoiceInfo* xSndMgr_GetFreeVirtualVoiceInfo();
#else
xSndVoiceInfo* xSndMgr_GetFreeVirtualVoiceInfo(U32 priority, U32 flags);
#endif
void xSndMgr_Stop(xSndVoiceInfo* pVoice);
#endif
void xSndMgr_Pause(xSndVoiceInfo* pVoice, bool bPaused);
void xSndMgr_CutscenePause(xSndVoiceInfo* pVoice, bool bPaused);
bool xSndMgr_SetInaudible(xSndVoiceInfo* pVoice);
bool xSndMgr_SetAudible(xSndVoiceInfo* pVoiceStorage);
void xSndMgr_DelayFrame(); // UNUSED
void xSndMgrSceneInit();
#if RAT || ROTU
void xSndMgrUpdatePreScene();
void xSndMgrUpdate(F32 dt);
#else
void xSndMgrUpdate();
#endif
void xSndMgrSceneExit();
void xSndMgrExit();
bool xSndMgrDoesEffects(S16 eSoundCategory);
#if IN_JUL19
void xSndMgrStopSounds(S16 eSoundCategory);
#elif INCREDIBLES
void xSndMgrStopSounds(S16 eSoundCategory, bool bSkipPaused = false);
#else
void xSndMgrStopSounds(S16 eSoundCategory, bool bSkipPaused, bool bInReset = false);
void xSndMgrStopPausedSounds(S16 eSoundCategory);
#endif
void xSndMgrPauseSounds(S16 eSoundCategory, bool bPaused, bool bPauseFutureSoundsOfThisType = true);
void xSndMgrCutscenePause(S16 eSoundCategory, bool bPaused, bool bPauseFutureSoundsOfThisType);
#if RAT || ROTU
void xSndMixerSetVolume(xSndMixerFaderName eMixerFader, F32 fVolume);
F32 xSndMixerGetVolume(xSndMixerFaderName eMixerFader);
void xSndMixerSetDampVolume(xSndMixerFaderName eMixerFader, F32 fVolume);
void xSndMixerSetDampVolumeOthers(xSndMixerFaderName eMixerFader, F32 fVolume); // UNUSED
void xSndMixerResetDampVolumes();
F32 xSndMixerGetOutputVolume(S16 eSoundCategory);
#else
void xSndMgrSetUserVolume(S16 eSoundCategory, F32 fVolume);
F32 xSndMgrGetUserVolume(S16 eSoundCategory);
#if IN_JUL19
void xSndMgrSetVolume(S16 eSoundCategory, F32 fVolume);
F32 xSndMgrGetVolume(S16 eSoundCategory);
#endif
F32 xSndMgrGetDampedVolume(S16 eSoundCategory);
#endif
void xSndMgrStopSounds(xEnt* pParent); // UNUSED
void xSndMgrPauseSounds(xEnt* pParent, bool bPaused); // UNUSED
void xSndMgrSetVolume(xEnt* pParent, F32 fVolume); // UNUSED
void xSndMgrStopSounds(xSndGroupHandle hActiveSound);
void xSndMgrPauseSounds(xSndGroupHandle hActiveSound, bool bPaused); // UNUSED
void xSndMgrSetVolume(xSndGroupHandle hActiveSound, F32 fVolume); // UNUSED
U32 xSndMgrGetGroupId(xSndGroupHandle hSound); // UNUSED
U8 xSndMgrGetSoundCount(xSndGroupHandle hSound);
U32 xSndMgrGetSoundId(xSndGroupHandle hSound, U32 uIndexOfSound);
xSndGroupHandle xSndMgrGetSoundGroup(U32 uSoundGroupNameHash);

inline xSndGroupHandle xSndMgrGetSoundGroup(char* pszSoundGroupName)
{
    return xSndMgrGetSoundGroup(xStrHash(pszSoundGroupName));
}

bool xSndMgrIsPlaying(xSndGroupHandle hSoundGroup);
#if IN_JUL19
bool xSndMgrIsPlaying(xSndGroupHandle hSoundGroup, xEnt* pParentEnt);
bool xSndMgrArePlaying(U32 uGroupId, U8 nMaxPlays);
#endif
U8 xSndMgrGetPriority(xSndGroupHandle hSound, bool bStreaming, bool bLooping);
#if RAT || ROTU
xSndVoiceInfo* xSndGetFreeVoiceInfo(const xSndGroupHeader* pSnd, S32 iFlags);
xSndHandle xSndMgrPlay(xSndGroupHandle hSoundToPlay, S32 uFlags, const xVec3* pPos_WS, const xVec3* pVel = NULL, xEnt* pParentEnt = NULL, const F32* pfOverrideVolume = NULL, const F32* pfOverridePitch = NULL);
U32 xSndMgrGetSoundId(xSndHandle& hSound);
bool xSndMgrIsPlaying(xSndHandle& hSound);
bool xSndMgrIsLooping(xSndHandle& hSound);
bool xSndMgrIsStreamed(xSndHandle& hSound);
U32 xSndMgrIsReady(xSndHandle& hSound);
void xSndMgrPause(xSndHandle& hSound, bool bPause);
#else
xSndVoiceInfo* xSndGetFreeVoiceInfo(const xSndGroupHeader* pSnd, U32 iFlags);
#if IN_JUL19
xSndHandle xSndMgrPlay(xSndGroupHandle hSoundToPlay, U32 uFlags, const xVec3* pPos_WS, const xVec3* pVel = NULL, xEnt* pParentEnt = NULL, F32* pfOverrideVolume = NULL, F32* pfOverridePitch = NULL);
#else
xSndHandle xSndMgrPlay(xSndGroupHandle hSoundToPlay, U32 uFlags, const xVec3* pPos_WS, const xVec3* pVel = NULL, xEnt* pParentEnt = NULL, const F32* pfOverrideVolume = NULL, const F32* pfOverridePitch = NULL);
#endif
U32 xSndMgrGetSoundId(xSndHandle hSound);
bool xSndMgrIsPlaying(xSndHandle hSound);
bool xSndMgrIsLooping(xSndHandle hSound);
U32 xSndMgrIsReady(xSndHandle hSound);
void xSndMgrPause(xSndHandle hSound, bool bPause);
#endif
void xSndMgrStop(xSndHandle& hSound);
#if RAT || ROTU
void xSndMgrSetVolume(xSndHandle& hSound, F32 fVolume, bool assetRelative);
void xSndMgrSetPitch(xSndHandle& hSound, F32 fPitch);
#else
#if IN_JUL19
void xSndMgrSetVolume(xSndHandle hSound, F32 fVolume);
#else
void xSndMgrSetVolume(xSndHandle hSound, F32 fVolume, bool assetRelative);
#endif
void xSndMgrSetPitch(xSndHandle hSound, F32 fPitch);
#endif
void xSndMgrStartStereo(xSndHandle hSnd00, xSndHandle hSnd01);
void xSndMgrUpdatePosition(xSndHandle& hSound, const xVec3* pVector); // UNUSED
#if RAT || ROTU
void xSndMgrChangeAttachedPosition(xSndHandle& hSound, const xVec3* pVector);
#endif
void xSndMgrChangeParent(xSndHandle& hSound, xEnt* pParentEnt); // UNUSED
void xSndMgrStopChildren(xEnt* pParentEnt);
void xSndMgrPauseChildren(xEnt* pParentEnt, bool bPaused); // UNUSED
#if RAT || ROTU
xSndHandle xSndMgrFadeOn(xSndGroupHandle hSoundToPlay, F32 fadeTime, S32 uFlags, const xVec3* pPos_WS, const xVec3* pVel, xEnt* pParentEnt, const F32* pfOverrideVolume, const F32* pfOverridePitch);
void xSndMgrFade(xSndHandle& hSound, F32 fadeTime, F32 startVolume, F32 destVolume);
void xSndMgrFade(xSndHandle& hSound, F32 fadeTime, F32 destVolume);
#else
xSndHandle xSndMgrFadeOn(xSndGroupHandle hSoundToPlay, F32 fadeTime, U32 uFlags, const xVec3* pPos_WS, const xVec3* pVel, xEnt* pParentEnt, const F32* pfOverrideVolume, const F32* pfOverridePitch);
#endif
void xSndMgrFadeOff(xSndHandle& hSound, F32 fadeTime);
void xSndMgrDebugRender();
void xSndMgrDebugRenderWorld();
void xSndMgr_SetPaused(S16 whichCat, bool bPause);
bool xSndMgrIsPaused(S16 eSoundCategory);
#if IN_JUL19
bool xSndMgr_IsPaused(S16 eSoundCategory);
#endif
#if RAT || ROTU
S32 xSndMgrAllocRef(U32 uniqueID, S32 voiceIndex);
void xSndMgrFreeRef(xSndHandle& xHandle);
void xSndMgrUpdateRef(xSndHandle& xHandle, S32 voiceIndex);
#endif
void debugSndRender(); // UNUSED

inline xSndGroup* xSndMgr_GetGroup(xSndGroupHandle hHandle) { return (xSndGroup*)hHandle; }
inline xSndGroupHandle xSndMgr_GetHandle(xSndGroup* pSnd) { return (xSndGroupHandle)pSnd; }

inline void xSndMgrSetDialogPlaying(bool bPlaying)
{
    bPlaying ? (gSnd.m_uSndMgrFlags |= k_XSNDMGR_DIALOG_PLAYING) : (gSnd.m_uSndMgrFlags &= ~k_XSNDMGR_DIALOG_PLAYING);
}
inline bool xSndMgrIsDialogPlaying()
{
    return gSnd.m_uSndMgrFlags & k_XSNDMGR_DIALOG_PLAYING;
}

inline bool xSndMgrIsLoopedStream(xSndGroupHandle hSound)
{
    if (hSound == ISND_INVALID_SND_GROUP_HANDLE) return false;
    return xSndMgr_GetGroup(hSound)->header.uFlags & 0x1;
}

inline bool xSndMgrIsStream(xSndGroupHandle hSound)
{
    if (hSound == ISND_INVALID_SND_GROUP_HANDLE) return false;
    if (xSndMgr_GetGroup(hSound)->header.uFlags & 0x3) {
        return true;
    }
    iSndFileInfo* ip = iSndLookup(xSndMgr_GetGroup(hSound)->aSndGroupInfo->uSoundNameHash);
    if (!ip) {
        return false;
    }
    return ip->isStreamed();
}

#if !RAT && !ROTU
inline bool xSndMgrIsEnvironmentalStream(xSndGroupHandle hSound)
{
    if (hSound == ISND_INVALID_SND_GROUP_HANDLE) return false;
    return xSndMgr_GetGroup(hSound)->header.uFlags & 0x2;
}
#endif

#if IN_JUL19
inline F32 xSndMgrGetOuterRadius(xSndGroupHandle hSound)
{
    if (hSound == ISND_INVALID_SND_GROUP_HANDLE) return 0.0f;
    return xSndMgr_GetGroup(hSound)->header.uPriority; // BUG: reads the priority
}
#endif

template <S32 SIZE>
class sound_queue
{
public:
    sound_queue() { head = 0; tail = 0; }

    void clear()
    {
        while (size() > 0) pop();
    }

    S32 size() const
    {
        return tail < head ? tail + (SIZE+1) - head : tail - head;
    }

#if RAT || ROTU
    void play(xSndGroupHandle hSoundToPlay, S32 uFlags, const xVec3* pPos_WS, const xVec3* pVel, xEnt* pParentEnt, F32* pfOverrideVolume, F32* pfOverridePitch)
#else
    void play(xSndGroupHandle hSoundToPlay, U32 uFlags, const xVec3* pPos_WS, const xVec3* pVel, xEnt* pParentEnt, F32* pfOverrideVolume, F32* pfOverridePitch)
#endif
    {
        xSndHandle handle = xSndMgrPlay(hSoundToPlay, uFlags, pPos_WS, pVel, pParentEnt, pfOverrideVolume, pfOverridePitch);
        push(handle);
    }

    void push(xSndHandle handle)
    {
        _playing[tail] = handle;
        S32 begin = head;
        S32 end = tail+1;
        if (end <= begin) end += SIZE+1;
        S32 len = end - begin;
        if (len > SIZE) {
            xSndMgrStop(_playing[begin]);
            begin++;
            head = begin % (SIZE+1);
        }
        tail = end % (SIZE+1);
    }

    void pop()
    {
        xASSERT_L(414, size() > 0);
        xSndMgrStop(_playing[head]);
        head = (head + 1) % (SIZE+1);
    }

    bool playing(S32 amount, bool all) const
    {
        S32 s = size();
        if (amount < 0 || amount > s) amount = s;
        if (all) {
            for (S32 i = 0; i < amount; i++) {
                xSndHandle hRecent = recent(i);
                if (!xSndMgrIsPlaying(hRecent)) {
                    return false;
                }
            }
            return true;
        } else {
            for (S32 i = 0; i < amount; i++) {
                xSndHandle hRecent = recent(i);
                if (xSndMgrIsPlaying(hRecent)) {
                    return true;
                }
            }
            return false;
        }
    }

    xSndHandle recent(S32 index) const
    {
        xASSERT_L(454, index < size());
        S32 i = tail - index - 1;
        if (i < 0) i += SIZE+1;
        return _playing[i];
    }

private:
    xSndHandle _playing[SIZE+1];
    S32 head;
    S32 tail;
};

#endif
