#ifndef ZCUTSCENEMGR_H
#define ZCUTSCENEMGR_H

#include "xCutsceneMgr.h"
#include "xModelPipe.h"
#include "xMath3.h"

#include <rpworld.h>

struct zCutsceneMgr : xCutsceneMgr
{
    bool pausedMusic;
    bool sendDoneForDisabledCutscene;
};

// zCutsceneHack::flags
// GUESSED NAMES
#define k_ZCUTSCENEHACK_ATOMICS ((U32)(1 << 0))
#define k_ZCUTSCENEHACK_NOSHADOW ((U32)(1 << 1))
#define k_ZCUTSCENEHACK_SCALE ((U32)(1 << 2))

struct zCutsceneHack
{
    char* cinname;
    char* modelname;
#if RAT || ROTU
    U32 flags;
#else
    U32 noshadow;
#endif
#if IN_JUL19
    U32 alphaBits;
#else
    U32 numPipes;
#endif
    RpAtomicCallBackRender renderCB;
#if !IN_JUL19
    xModelPipe pipe[8];
#if RAT || ROTU
    xVec3 scale;
#endif
    void* dataPtr;
    U32 numAtomics;
    void* morph_dataPtr[8];
    void* atomic_dataPtr[8];
    U32 atomic_Idx[8];
#endif
#if RAT || ROTU
    U32 cinnameID;
    U32 modelnameID;
#endif
};

struct xScene;
struct xSerial;

S32 zCutsceneMgrGetHackTableSize();
zCutsceneHack& zCutsceneMgrGetHackTableDataByIdx(S32 idx);
U32 zCutsceneMgrGetHackTable_GetIdxByData(zCutsceneHack& data, void* ptr); // UNUSED
void zCutsceneMgrInit(void* b, void* tasset);
void zCutsceneMgrInit(xBase* b, xCutsceneMgrAsset* tasset);
void zCutsceneMgrReset(zCutsceneMgr* t);
void zCutsceneMgrSave(zCutsceneMgr*, xSerial* s);
void zCutsceneMgrLoad(zCutsceneMgr*, xSerial* s);
void zCutsceneMgrEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32);
void zCutsceneMgrFinishLoad(xBase* to);
void zCutsceneMgrFinishExit(xBase* to);
void zCutsceneMgrUpdate(xBase* to, xScene* sc, F32 dt);
void zCutsceneMgr_Started();

inline bool zCutsceneMgrRunning(zCutsceneMgr* t)
{
    return t && t->csn && t->csn->Ready;
}

#endif
