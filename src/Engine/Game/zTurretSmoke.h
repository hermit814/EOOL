#ifndef ZTURRETSMOKE_H
#define ZTURRETSMOKE_H

#include "xColor.h"
#include "xPtankPool.h"
#include "xVec3.h"
#include "zLightWeight.h"

#if RAT || ROTU
class zTurretSmokeSystem : public zLightweight<zTurretSmokeSystem, 10>
#else
class zTurretSmokeSystem : public z::lightweight<zTurretSmokeSystem, 10>
#endif
{
public:
    struct TurretSmokeParticle
    {
        xVec3 pos;
        F32 size;
        xVec3 vel;
        F32 rot;
        xColor color;
        F32 life;
        F32 pad;
    };

    F32 time;
    xVec3 pos;
    xVec3 dir;
#if IN_JUL19
    S32 systemID;
#else
    F32 emitAccum; // GUESSED NAME
#endif
    F32 emitRemaining;

    static RwTexture* texture;

#if RAT || ROTU
    static void Setup();
    zTurretSmokeSystem(const xVec3& pos, const xVec3& dir);
    void Stop();
    zTurretSmokeSystem();
    void ResetOrientation(const xVec3& pos, const xVec3& dir);
    void Update(F32 dt);
#else
    static void setup();
    zTurretSmokeSystem(xVec3& pos, xVec3& dir);
    zTurretSmokeSystem();
    void Reset(xVec3& pos, xVec3& dir);
    void update(F32 dt);
#endif
    static S32 Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void* context);
};

#endif
