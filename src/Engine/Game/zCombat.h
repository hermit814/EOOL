#ifndef ZCOMBAT_H
#define ZCOMBAT_H

#include "xBase.h"
#include "xMath3.h"
#include "zHitParameters.h"
#include "xHierarchyBound.h"
#include "zCombatAttack.h"
#include "zCombatEffects.h"
#include "xSkyDome.h"

struct xEnv;
struct xSurface;
struct xSweptSphere;

#if !RAT && !ROTU
enum zAttackTableInput
{
    zATI_NONE,
    zATI_TAP1,
    zATI_TAP2,
    zATI_TAP3,
    zATI_TAP4,
    zATI_REL1,
    zATI_REL2,
    zATI_REL3,
    zATI_REL4,
    zATI_NOPOWER,
    zATI_ADEF,
    zATI_COUNT
};

// zAttackTableState::flags
#define zASF_DRAIN_POWER 0x20 // GUESSED NAME

struct zAttackTableState
{
    struct hitBoneInfo
    {
        U16 bone;
        xVec3 boneOffset;
        S16 atomic;
    };

    struct effectBone
    {
        U16 bone;
        xVec3* pos;
    };

    U32 state;
    F32 moveDistanceZ;
    F32 moveDistanceY;
    F32 moveTime;
    F32 attackStart;
    F32 attackEnd;
    F32 attackRadius;
    hitBoneInfo hitBone[MAX_HIT_BONES];
    S16 damage;
    U16 source;
    U16 effect;
    U16 hitEffect;
    F32 effectStart;
    F32 effectEnd;
    effectBone effectBoneOutside[MAX_EFFECT_BONES];
    effectBone effectBoneInside[MAX_EFFECT_BONES];
    zAnimCacheEntry* bonePositions[2];
    F32 rumbleStartTime;
    U32 rumbleEmitterID;
    U32 shrapID;
    zShrapnelAsset* shrapAsset;
    F32 shrapStartTime;
    F32 velocityUp;
    F32 velocityAway;
    U32 flags;
    F32 holdTime;
    F32 jumpBreakTime;
    F32 crouchBreakTime;
    F32 turnLockStart;
    F32 turnLockStop;
    F32 climaxTime;
    xVec3 climaxOffset;
    F32 drainRate;
    F32 blurStart;
    F32 blurEnd;
    F32 blurLife;
    F32 blurAlpha;
    F32 blurFadeInTime;
    F32 blurFadeOutTime;
    S16 flashAlpha;
    F32 flashTime;
    F32 comboBonus;
    S16 comboType;
    S16 powerBonus;
};

struct zAttackTableSection
{
    U32 section;
    U16 start;
    U16 count;
};

struct zAttackTableEntry
{
    U32 animationStateID;
    xAnimState* animationState;
    U16 animationStart;
    U16 animationCount;
    U16 start;
    U16 count;
    U16 onFlags;
    U16 offFlags;
    U8 input;
    U8 power;
    U8 pad0;
    U8 pad1;
    F32 startTime;
};

struct zAttackTableTransition
{
    U32 sourceState;
    U32 destinationState;
    F32 sourceTime;
    F32 throughTime;
    F32 destinationTime;
    F32 blendTime;
    U32 flags;
};

struct zAttackTableAsset
{
    U16 sectionCount;
    U16 entryCount;
    U16 transitionCount;
    U16 stateCount;
};

struct zAttackStateRunTimeData
{
    struct ProcEffectData
    {
        xVec3 oldPos;
        xVec3 oldVel;
        xVec3 currPos;
        xVec3 currVel;
    };

    ProcEffectData bonePosVel[2];
};
#endif

struct zCombatDamageInfo
{
#if IN_JUL19
    zCombatDamageInfo() {}
    zCombatDamageInfo(xBase* from, S32 damage, zHitSource source, zHitTarget target, const xVec3& knockback, const xVec3& hitLocation, const xVec3& direction)
        : from(from), damage(damage), source(source), target(target), knockback(knockback), hitLocation(hitLocation), direction(direction)
#else
    zCombatDamageInfo() : flags(0) {}
    zCombatDamageInfo(xBase* from, S32 damage, zHitSource source, zHitTarget target, const xVec3& knockback, const xVec3& hitLocation, const xVec3& direction, S32 flags = 0)
        : flags(flags), from(from), damage(damage), source(source), target(target), knockback(knockback), hitLocation(hitLocation), direction(direction)
#endif
    {
    }

#if !IN_JUL19
    S32 flags;
#endif
    xBase* from;
    S32 damage;
    zHitSource source;
    zHitTarget target;
    xVec3 knockback;
    xVec3 hitLocation;
    xVec3 direction;
};

struct zCombat
{
    struct sphereInfo
    {
        xSphere sphere;
        xSphere previousSphere;
    };

#if !RAT && !ROTU
    enum MoveState
    {
        MS_NONE,
        MS_HOLD,
        MS_SETVEL
    };
#endif

    class CheckForCollisionWrapper
    {
    public:
        CheckForCollisionWrapper(xEnt* _attacker, xSweptSphere* _sphere, zCombat* _combat, const xVec3* _move_dir)
            : attacker(_attacker), sphere(_sphere), combat(_combat), move_dir(_move_dir)
        {
        }

        bool operator()(xEnt& ent) const;

    private:
        xEnt* attacker;
        xSweptSphere* sphere;
        zCombat* combat;
        const xVec3* move_dir;
    };

    static const S32 MAX_HIT_OBJECTS = 24;

    xHierarchyBound bounds;
    U32 lastBoundUpdateTime;
    S16 currentHitPoints;
    S16 maximumHitPoints;
    U16 stateTableSize;
#if RAT || ROTU
    const zCombatAttack* stateTable;
#else
    const zAttackTableState* stateTable;
#endif
    const xAnimState* animationState;
#if RAT || ROTU
    const zCombatAttack* runningAttack;
#else
    const zAttackTableState* runningAttack;
#endif
    F32 runningAttackTimer;
#if !RAT && !ROTU
    zAttackStateRunTimeData runningAttackData;
#endif
    xEnt* lastNPCDamaged;
    bool disableMovement;
    bool runningEffect;
    bool runningBlur;
    bool hitting;
    bool hitEnv;
#if !IN_JUL19
    bool hitObject;
#endif
#if RAT || ROTU
    bool forceReset;
#endif
    U8 hitObjectCount;
    xEnt* hitObjects[MAX_HIT_OBJECTS];
    S16 currentDamage;
    S16 lastHitDamage;
    zHitSource lastHitSource;
    zHitTarget lastHitTarget;
    sphereInfo location[MAX_HIT_BONES];
    S32 (*envCollisionCB)(xEnt*, xSweptSphere*, xEnv*);
    zCombatEffects::PunchEffect punchEffect;
    U32 effectParam;
#if !RAT && !ROTU
    MoveState moveState;
    xVec3 moveStateVelocity;
#endif

    S32 Setup(const xHierarchyBoundInitData* initHierarchy, U32 boundsNumber);
#if RAT
    void Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zCombatAttack* stateTable,
              U16 stateTableSize, S32 hitPoints, F32 scale, const char* baseName, const char** boneNames, S32 boneCount);
#elif ROTU
    void Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zCombatAttack* stateTable,
              U16 stateTableSize, S32 hitPoints, const char*, const char**, S32, F32 scale);
#else
    void Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zAttackTableState* stateTable,
              U16 stateTableSize, S32 hitPoints, const char*, const char**, S32, F32 scale);
#endif
    void PreUpdate(xEnt*, F32);
    bool ShouldRunEffect();
#if RAT || ROTU
    void ForceReset() { forceReset = true; }
    zCombatAttack* FindAttackState(U32 id);
#else
    zAttackTableState* FindAttackState(U32 id);
#endif
    void PostUpdate(xEnt* ent, F32 dt);
#if DEBUG || RELEASE
    void SetupTweaks(const char* base, xEnt* ent, const char** bones, S32 boneCount);
    void ExplodeCombatTweaks(const char* base, S32 baseSize);
#endif
    void UpdateSphere(xSphere* sphere, S32 boneNumber, const xMat4x3* mats, const xVec3* boneOffset);
    void UpdateBounds(xEnt* ent);
    void SendObjectHit(xEnt* attacker, xEnt* target, xSurface* surface, zHitTarget hitTarget, const xVec3* direction,
                       const xVec3* hit_loc, const xVec3* hit_norm, const xVec3* move_dir, bool hitEffect);
    void CheckForCollision(xEnt* attacker, xEnt* target, xSweptSphere* sphere, const xVec3* hitDirection);
    void CheckForCollisionEnv(xEnt* attacker, xEnv* env, xSweptSphere* sphere, const xVec3* hitDirection);
    void SweepSphere(xEnt* attacker, xVec3* pos1, xVec3* pos2, F32 radius);
    void CheckForHit(xEnt* attacker);
    void StartEffect(xEnt* attacker);
    void StopEffect(xEnt*);
    void RenderEffectModel(xEnt*);
    void RenderAfterEffect(xEnt*);
    void UpdateEffect(xEnt* attacker, F32 dt);
    void ContinueEffect();
    void StartBlur(xEnt* attacker);
    void StopBlur(xEnt* attacker);
    void UpdateBlur(xEnt* attacker, F32);

#if DEBUG || RELEASE
private:
    xEnt* DEBUG_ent;
    const char** DEBUG_bones;
    S32 DEBUG_boneCount;
#endif
};

void zCombatInit();
zCombatDamageInfo* zCombatGetActiveDamageInfo();
void zCombatDamage(xEnt* ent, const zCombatDamageInfo& damageInfo);
U32 zCombatGetHitTarget(xEnt* attacker, xEnt* target);
U32 zCombatGetHitTarget(xVec3* attackerPos, xEnt* target);

inline zCombat* zCombatGetFrom(xEnt* ent)
{
    if (xSkyDome_EntityIsSkyDome(ent)) {
        return NULL;
    }
    return (zCombat*)ent->user_data;
}
inline zCombat* zCombatGetFrom(const xEnt* ent)
{
    if (xSkyDome_EntityIsSkyDome(ent)) {
        return NULL;
    }
    return (zCombat*)ent->user_data;
}

#endif
