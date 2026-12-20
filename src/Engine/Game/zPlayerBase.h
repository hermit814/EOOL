#ifndef ZPLAYERBASE_H
#define ZPLAYERBASE_H

#include "types.h"

struct xEnt;
struct xEntFrame;
struct xScene;
#if !RAT && !ROTU
struct xVec3;
#endif
struct zEnt;
struct zPlayerCheckPoint;

void zPlayerUpdate(xEnt* ent, xScene* sc, F32 dt);
void zPlayerRender(zEnt* ent);
void zPlayerReset(zEnt* ent);
void zPlayerMove(xEnt* ent, xScene* s, F32 dt, xEntFrame* frame);
#if !ROTU
void zPlayerLoadHIP(U32 gameSceneID);
void zPlayerUnloadHIP();
#else
void zPlayerLoadHIP();
#endif
#if RAT || ROTU
void zPlayer_StoreCheckPoint(const zPlayerCheckPoint* checkPoints, U32 initialCameraID);
#else
void zPlayer_StoreCheckPoint(const xVec3& pos, F32 rot, U32 initialCameraID);
#endif
void zPlayer_LoadCheckPoint();
void zPlayerSceneInit(U32 sceneID);
void zPlayerSceneExit();

#endif
