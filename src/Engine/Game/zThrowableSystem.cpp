#include "xCommon.h"
#include "zThrowableSystem.h"

#include "xBound.h"
#include "xCollideSweptSphere.h"
#include "xClumpColl.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xFX.h"
#include "xHud.h"
#include "xMath.h"
#include "xMemory.h"
#include "xModel.h"
#include "xRand.h"
#include "xString.h"
#include "xTableAsset.h"
#include "xSurface.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zBomb.h"
#include "zCombat.h"
#include "zDestructible.h"
#include "zEnt.h"
#include "zEntSimpleObj.h"
#include "zEvent.h"
#include "zFXRibbonPool.h"
#include "zFXShockwave.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zNPCCommon.h"
#include "zHashes.h"
#include "zPad.h"
#include "zParticleCustom.h"
#include "zRocket.h"
#include "zScene.h"
#include "zShrapnelAsset.h"
#include "zSmoke.h"
#include "zSplash.h"
#include "zSurface.h"
#if ROTU
#include "xCam.h"
#include "zHelperAI.h"
#include "zNPCRobotTank.h"
#include "zNPCTypes.h"
#endif
#if !RAT && !ROTU
#include "zMain.h"
#include "zNPCVelocipod.h"
#include "zUIIncredibles.h"
#endif

xTWEAKABLE F32 THROW_MAX_ANGLE = M_PI * 30.0f / 180.0f;
xTWEAKABLE F32 SIN_THROW_MAX_ANGLE = 0.5f;
xTWEAKABLE F32 COS_THROW_MAX_ANGLE = 0.8660254f;
xTWEAKABLE F32 TAN_THROW_MAX_ANGLE = 0.57735026f;
// UNUSED (code from RotU GC)
xTWEAKABLE F32 TAN_THROW_MIN_ANGLE = -0.36397022f;
xTWEAKABLE F32 DROP_ANGLE = M_PI * 150.0f / 180.0f;
xTWEAKABLE F32 SIN_DROP_ANGLE = 0.5f;
xTWEAKABLE F32 COS_DROP_ANGLE = -0.8660254f;
xTWEAKABLE F32 THROW_MAX_TIME = 10.0f;
xTWEAKABLE F32 THROW_TARGET_MAX_ANGLE = M_PI * 45.0f / 180.0f;
xTWEAKABLE F32 COS_THROW_TARGET_MAX_ANGLE = 0.707f;
xTWEAKABLE F32 SPLASH_MIN_DIST = 1.5f;
xTWEAKABLE F32 FALLING_DECELERATION_XZ = 60.0f;
xTWEAKABLE F32 FALLING_GRAVITY = 50.0f;

#define runningThrowsMaxCount ((U32)8) // GUESSED NAME

namespace {

#if RAT || ROTU
xTWEAKABLE F32 carryDamageMultipliers[ezCommonPlayerUpgradeLevel_Count] = { 1.0f, 1.5f, 2.0f };
xTWEAKABLE F32 carryRadiusMultipliers[ezCommonPlayerUpgradeLevel_Count] = { 1.0f, 1.0f, 1.5f };
const U32 throwEffectFlags[ezCommonPlayerUpgradeLevel_Count] = { 0, 4, 3 };
zFXShockwaveConfig shockwaveConfig;
xTWEAKABLE F32 SHOCKWAVE_TIME = 0.5f;

const xFXRibbon::curve_node ribbon_curve[2] = {
    { 0.0f, { 0xC8, 0xC8, 0xFF, 0x80 }, 1.0f },
    { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.0f }
};

xFXRibbon* initRibbon(xFXRibbon* ribbon)
{
    if (!ribbon) {
        return NULL;
    }

    static xFXRibbon::config_type cfg;
    cfg.flags = 1;
    cfg.blend_src = rwBLENDSRCALPHA;
    cfg.blend_dst = rwBLENDONE;
    cfg.life_time = 0.3f;
    cfg.pivot = 0.5f;
    cfg.curve = ribbon_curve;
    cfg.curve_size = ARRAY_LENGTH(ribbon_curve);
    cfg.raster = xFXRibbon::get_raster("fx_streak1");
    ribbon->set_config(&cfg);
    return ribbon;
}
#endif

#if DEBUG || RELEASE
bool throwModelMapUnsorted;
#endif

#if DEBUG
S32 throwDebugCurrent;
#endif

struct StaticThrowableProperty
{
    U32 animCode;
#if RAT || ROTU
    F32 minThrowSpeed;
    F32 maxThrowSpeed;
    F32 dropSpeed;
    F32 maxThrowTime;
    F32 rotationRate;
#else
    F32 strongVelocity;
    F32 weakVelocity;
    F32 dropVelocity;
    F32 rotationRate;
    F32 gravity;
#endif
    zThrowableCollideCallback collideCB;
    zThrowableDestroyCallback destroyCB;
    const char* splashName;
#if !IN_JUL19
    U32 flags;
#endif
};

#if RAT || ROTU
StaticThrowableProperty staticThrowableProperties[ezThrowableSize_Count] = {
    { HASH_Small, 50.0f, 100.0f, 3.0f, 0.5f, 8.0f * M_PI, zThrowableSystemSmallCollideCB, zThrowableSystemDefaultDestroyCB,
      "Small Thrown Object Splash", 0 },
    { HASH_Medium, 50.0f, 100.0f, 3.0f, 0.5f, 8.0f * M_PI, zThrowableSystemMediumCollideCB, zThrowableSystemDefaultDestroyCB,
      "Medium Thrown Object Splash", 0 },
    { HASH_Large, 50.0f, 100.0f, 3.0f, 0.5f, 8.0f * M_PI, zThrowableSystemLargeCollideCB, zThrowableSystemDefaultDestroyCB,
      "Large Thrown Object Splash", 0 },
};
#elif IN_JUL19
StaticThrowableProperty staticThrowableProperties[5] = {
    { HASH_Small, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f, zThrowableSystemSmallCollideCB, zThrowableSystemDefaultDestroyCB,
      "Small Thrown Object Splash" },
    { HASH_Medium, 20.0f, 20.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemMediumCollideCB, zThrowableSystemDefaultDestroyCB,
      "Medium Thrown Object Splash" },
    { HASH_Large, 10.0f, 10.0f, 3.0f, 2.0f * M_PI, 25.0f, zThrowableSystemLargeCollideCB, zThrowableSystemDefaultDestroyCB,
      "Large Thrown Object Splash" },
    { HASH_boT, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f, zThrowableSystemBotCollideCB, zThrowableSystemDefaultDestroyCB,
      "Melee Bot Splash" },
    { HASH_Medium, 50.0f, 50.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemLongmediumCollideCB,
      zThrowableSystemDefaultDestroyCB, "Long-Medium Thrown Object Splash" },
};
#else
StaticThrowableProperty staticThrowableProperties[6] = {
    { HASH_Small, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f, zThrowableSystemSmallCollideCB, zThrowableSystemDefaultDestroyCB,
      "Small Thrown Object Splash", 0 },
    { HASH_Medium, 20.0f, 20.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemMediumCollideCB, zThrowableSystemDefaultDestroyCB,
      "Medium Thrown Object Splash", 0 },
    { HASH_Large, 20.0f, 20.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemLargeCollideCB, zThrowableSystemDefaultDestroyCB,
      "Large Thrown Object Splash", 0 },
    { HASH_boT, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f, zThrowableSystemBotCollideCB, zThrowableSystemDefaultDestroyCB,
      "Melee Bot Splash", 0 },
    { HASH_Medium, 50.0f, 50.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemLongmediumCollideCB,
      zThrowableSystemDefaultDestroyCB, "Long-Medium Thrown Object Splash", 0 },
    { HASH_Medium, 50.0f, 50.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemMediumCollideCB, zThrowableSystemDefaultDestroyCB,
      "Medium Thrown Object Splash", 0 },
};
#endif

#if !RAT && !ROTU
bool sUseStrongVel = true;
#endif

struct ThrowableModelMap
{
    U32 model;
    U32 property;
    U32 animCode;
};

struct ThrowableTableAssetRow
{
    U32 model;
    U32 type;
    U32 shrapnel;
    S32 damage;
#if !IN_JUL19
    F32 damageRadius;
#endif
};

struct ThrowableTableAsset : xTableAsset
{
    enum { VERSION = 3 };

    ThrowableTableAssetRow rows[];
};

ThrowableModelMap* throwModelMap;
U32 throwModelMapCount;
U32 throwModelMapMaxCount;

} // namespace

namespace {

#if IN_JUL19
struct ThrowableProperty
{
    F32 velocity;
    F32 dropVelocity;
    F32 rotationRate;
    F32 gravity;
    zThrowableCollideCallback collideCB;
    void* collideCBData;
    zThrowableDestroyCallback destroyCB;
    void* destroyCBData;
    zShrapnelAsset* shrapnel;
    S32 splashID;
};

ThrowableProperty* throwProperties;
#else
zThrowableProperty* throwProperties;
#endif
U32 throwPropertiesCount;
U32 throwPropertiesMaxCount;

S32 UintCompare(U32 a, U32 b)
{
    if (a > b)
        return 1;
    if (a == b) {
        return 0;
    }
    return -1;
}

class BinaryMapCompare
{
public:
    S32 operator()(U32 a, const ThrowableModelMap& b) const { return UintCompare(a, b.model); }
};

#if IN_JUL19
ThrowableProperty* GetThrowableProperty(U32 id)
#else
zThrowableProperty* GetThrowableProperty(U32 id)
#endif
{
    if (id == 0xFFFFFFFF) {
        return NULL;
    }
    const ThrowableModelMap* entry = binary_find(throwModelMap, throwModelMap + throwModelMapCount, id, BinaryMapCompare());
    return entry != throwModelMap + throwModelMapCount ? &throwProperties[entry->property] : NULL;
}

#if !RAT && !ROTU
F32 GetMaxThrowDistance(F32 velocity, F32 gravity)
{
    F32 time;
    xsqrtfast(time, 2.0f * (M_SQRT1_2 * velocity + 2.0f) / gravity);
    return M_SQRT1_2 * (time * velocity);
}
#endif

inline void InsertModelMap(U32 model, U32 property, U32 animCode)
{
    xASSERT_L(236, throwModelMapCount < throwModelMapMaxCount);

    ThrowableModelMap* point = &throwModelMap[throwModelMapCount];
    point->model = model;
    point->property = property;
    point->animCode = animCode;
    throwModelMapCount++;
}

#if RAT || ROTU
} // namespace
#endif

struct RunningThrow
{
#if DEBUG
    static const S32 DEBUG_MAX_POINTS = 1024;
#endif

    xEnt* object;
#if RAT || ROTU
    const xEnt* target;
#endif
#if IN_JUL19
    const ThrowableProperty* property;
#else
    const zThrowableProperty* property;
#endif
    F32 time;
#if !RAT && !ROTU && !IN_JUL19
    F32 targetTime; // GUESSED NAME
#endif
    F32 radius;
    F32 rotationRate;
#if RAT || ROTU
    F32 emitRemaining;
#endif
    xVec3 startPosition;
    xVec3 velocity;
    xVec3 lastPosition;
    xVec3 collisionCenter;
    xVec3 rotationAxis;
#if !IN_JUL19
    xVec3 splashLoc;
#endif
#if RAT || ROTU
    zCommonPlayerUpgradeLevel upgradeLevel;
    xFXRibbon* ribbon;
    F32 ribDistance;
    xVec3 ribAverageWidth;
#else
    bool useDestroyCB;
#endif
#if !IN_JUL19
    bool splashed;
#endif
#if RAT || ROTU
    bool dropped;
    bool firstUpdate;
#endif
#if DEBUG
    S32 DEBUG_curPoint;
    xVec3 DEBUG_points[DEBUG_MAX_POINTS];
    F32 DEBUG_d;
    F32 DEBUG_h;
    F32 DEBUG_V;
    F32 DEBUG_angle;
    bool DEBUG_solution;
    xVec3 DEBUG_start;
    xVec3 DEBUG_target;
#endif
};

#if RAT || ROTU
namespace {
#endif

enum
{
    addedTargetsMaxCount = 16
};

struct PointTarget
{
    const xVec3* target;
    U8 priority;
#if !RAT && !ROTU
    bool lobAtMe;
#endif
};
RunningThrow* runningThrows;
PointTarget* addedTargets;
#if RAT
U32 addedTargetsCount;
#else
S32 addedTargetsCount;
#endif
#if !RAT && !ROTU
zThrowableSystemCollisionHandler* additionalCollisionHandler;
#endif

#if DEBUG || RELEASE
bool sDrawThrowCollision;
bool sDrawThrowTargeting;
#endif
#if DEBUG || RELEASE
void RadiansToDegrees(const tweak_info&, void* value)
{
    xASSERT_L(260, value != NULL);
    F32* v = (F32*)value;
    *v *= 180.0f / M_PI;
}

void DegreesToRadians(const tweak_info&, void* value)
{
    xASSERT_L(267, value != NULL);
    F32* v = (F32*)value;
    *v *= M_PI / 180.0f;
}

void OnThrowAngleChange(const tweak_info&)
{
    SIN_THROW_MAX_ANGLE = isin(THROW_MAX_ANGLE);
    COS_THROW_MAX_ANGLE = icos(THROW_MAX_ANGLE);
    TAN_THROW_MAX_ANGLE = itan(THROW_MAX_ANGLE);
}

void OnDropAngleChange(const tweak_info&)
{
    SIN_DROP_ANGLE = isin(DROP_ANGLE);
    COS_DROP_ANGLE = icos(DROP_ANGLE);
}

void OnThrowTargetAngleChange(const tweak_info&)
{
    COS_THROW_TARGET_MAX_ANGLE = icos(THROW_TARGET_MAX_ANGLE);
}

#if RAT || ROTU
void OnMaxThrowSpeedChange(const tweak_info& info)
{
    StaticThrowableProperty* prop = (StaticThrowableProperty*)info.context;
    throwProperties[prop - staticThrowableProperties].maxThrowSpeed = prop->maxThrowSpeed;
}

void OnMinThrowSpeedChange(const tweak_info& info)
{
    StaticThrowableProperty* prop = (StaticThrowableProperty*)info.context;
    throwProperties[prop - staticThrowableProperties].minThrowSpeed = prop->minThrowSpeed;
}

void OnDropVelocityChange(const tweak_info& info)
{
    StaticThrowableProperty* prop = (StaticThrowableProperty*)info.context;
    throwProperties[prop - staticThrowableProperties].dropSpeed = prop->dropSpeed;
}
#endif

void OnRotationRateChange(const tweak_info& info)
{
    StaticThrowableProperty* prop = (StaticThrowableProperty*)info.context;
    throwProperties[prop - staticThrowableProperties].rotationRate = prop->rotationRate;
}
#endif

#if IN_JUL19
RunningThrow* AllocateThrow(xEnt* object, const ThrowableProperty* property)
#else
RunningThrow* AllocateThrow(xEnt* object, const zThrowableProperty* property)
#endif
{
    if (!property) {
        property = GetThrowableProperty(object->asset->modelInfoID);
    }
    xASSERT(property != NULL);

    S32 index = zThrowableSystemFindRunningThrow(NULL);
    xASSERT(index != -1);

    object->bupdate(object, (xVec3*)&object->model->Mat->pos);
#if RAT || ROTU
    object->baseFlags |= k_XBASE_NO_UPDATE_CULL;
#endif

    RunningThrow* thr = &runningThrows[index];
    thr->object = object;
    thr->time = 0.0f;
#if RAT || ROTU
    thr->emitRemaining = 0.0f;
#elif !IN_JUL19
    thr->targetTime = 0.0f;
#endif
    thr->rotationRate = property->rotationRate;
    thr->property = property;
    thr->startPosition = *xBoundCenter(&object->bound);
    thr->lastPosition = *(xVec3*)&object->model->Mat->pos;
#if !RAT && !ROTU
    thr->useDestroyCB = true;
#endif
#if !IN_JUL19
    thr->splashed = false;
    thr->splashLoc.x = HUGE;
#endif
#if RAT || ROTU
    thr->dropped = false;
    thr->firstUpdate = true;
#endif

    switch (object->bound.type) {
    case k_XBOUNDTYPE_SPHERE:
        thr->radius = object->bound.sph.r;
        xVec3Sub(&thr->collisionCenter, &object->bound.sph.center, &thr->startPosition);
        break;
    case k_XBOUNDTYPE_BOX:
    case k_XBOUNDTYPE_OBB:
    {
        F32 tx = object->bound.box.box.upper.x - object->bound.box.box.lower.x;
        F32 ty = object->bound.box.box.upper.z - object->bound.box.box.lower.y;
        F32 tz = object->bound.box.box.upper.z - object->bound.box.box.lower.z;
        // BUG: ty is added twice, tz never
        thr->radius = (tx + ty + ty) / 3.0f;
        xVec3Sub(&thr->collisionCenter, &object->bound.box.center, &thr->startPosition);
        break;
    }
    default:
        xFAIL_MSG("Invalid object bound");
        break;
    }

#if RAT || ROTU
    if (!thr->ribbon && (throwEffectFlags[thr->upgradeLevel] & 4) && thr->object->baseType != eBaseTypeNPC) {
        thr->ribbon = initRibbon(zFXRibbonPoolNew());
    } else {
        thr->ribbon = NULL;
    }
#endif

    return thr;
}

namespace {

#if DEBUG
void ThrowDebugCallback()
{
    if (!runningThrows) {
        return;
    }
#if RAT || ROTU
    if (zPad::GetDebugPad()->Pressed(k_XPAD_LEFT)) {
        if (--throwDebugCurrent < 0)
            throwDebugCurrent = runningThrowsMaxCount - 1;
    }
    else if (zPad::GetDebugPad()->Pressed(k_XPAD_RIGHT)) {
        if (++throwDebugCurrent >= runningThrowsMaxCount) {
            throwDebugCurrent = 0;
        }
    }
#endif

    const RunningThrow& rt = runningThrows[throwDebugCurrent];

    xprintf("[%2d] %s %s\n", throwDebugCurrent, rt.object ? "RUNNING" : "STOPPED", rt.DEBUG_solution ? "SOLUTION" : "NOSOLUTION");
    if (rt.DEBUG_solution) {
        xprintf("V=%8.3f A=%3.2f\nD=%8.3f H=%8.3f", rt.DEBUG_V, rt.DEBUG_angle, rt.DEBUG_d, rt.DEBUG_h);
    }

    xDrawSetColor(g_BLUE);
    for (S32 i = 0; i < rt.DEBUG_curPoint - 1; i++)
        xDrawLine(&rt.DEBUG_points[i], &rt.DEBUG_points[i + 1]);
    if (rt.object) {
        xDrawMarker(&rt.DEBUG_points[rt.DEBUG_curPoint - 1], 0.25f, 1);
    }

    if (rt.DEBUG_solution) {
        xDrawSetColor(g_RED);
        xDrawMarker(&rt.DEBUG_target, 0.2f, 1);
    }

    if (rt.DEBUG_curPoint > 0) {
        xDrawSetColor(g_GREEN);
        xDrawMarker(&rt.DEBUG_start, 0.2f, 1);
    }
}
#endif

#if RAT || ROTU
void CalcTrajectory(const xVec3* entCenter, const xVec3* point, const zThrowableProperty* property, const xVec3*,
                    RunningThrow* thr, F32* angle, F32* time)
{
    F32 targetTime = property->maxThrowTime;

    xVec3 direction;
    xVec3Sub(&direction, point, entCenter);
    F32 throwDistance = direction.normalize();

    F32 launchSpeed = throwDistance / property->maxThrowTime;
    if (launchSpeed < property->minThrowSpeed) {
        launchSpeed = property->minThrowSpeed;
        targetTime = throwDistance / property->minThrowSpeed;
    }

    F32 Vxz = launchSpeed * xsqrt(xsqr(direction.x) + xsqr(direction.z));
    F32 Vy = launchSpeed * direction.y;

    if (angle) {
        *angle = xasin(direction.y);
    }

    if (time) {
        *time = targetTime;
    }

    if (thr) {
        xVec3 directionXZ;
        xVec3Copy(&directionXZ, &direction);
        directionXZ.y = 0.0f;
        xASSERT_FMT(!xfeq0( directionXZ.length() ), "You can't throw straight up!");
        directionXZ.normalize();

        xVec3Cross(&thr->rotationAxis, &g_Y3, &directionXZ);
        xVec3SMul(&thr->velocity, &directionXZ, Vxz);
        thr->velocity.y = Vy;
    }
}
#else
#if IN_JUL19
bool CanHit(const xVec3& pos, const xVec3& target, const xVec3& direction, F32 launchVelocity, F32 gravity,
            F32 cos_max_angle, bool lobAtMe, F32* lengthReturn, F32* cosAngleReturn)
{
    xVec3 posToTargetXZ;
    xVec3Sub(&posToTargetXZ, &target, &pos);
    F32 dy = posToTargetXZ.y;
    posToTargetXZ.y = 0.0f;

    F32 lengthToTargetXZ = xVec3LengthFast(&posToTargetXZ);
    xVec3SMulBy(&posToTargetXZ, 1.0f / lengthToTargetXZ);

    F32 cosAngle = xVec3Dot(&posToTargetXZ, &direction);
    if (cosAngle < cos_max_angle) {
        return false;
    }

    F32 vxz, vy;
    if (lobAtMe) {
        vxz = 0.25881904f * launchVelocity;
        vy = 0.9659258f * launchVelocity;
    } else {
        vxz = 0.8660254f * launchVelocity;
        vy = 0.5f * launchVelocity;
    }

    F32 time = lengthToTargetXZ / vxz;
    if (dy > vy * time - 0.5f * gravity * time * time) {
        return false;
    }

    time = lengthToTargetXZ / launchVelocity;
    if (dy < -0.5f * gravity * time * time) {
        return false;
    }

    if (lengthToTargetXZ > -2.0f + GetMaxThrowDistance(launchVelocity, gravity)) {
        return false;
    }

    if (lengthReturn) {
        *lengthReturn = lengthToTargetXZ;
    }

    if (cosAngleReturn) {
        *cosAngleReturn = cosAngle;
    }

    return true;
}

} // namespace

bool CalcTrajectory(const xVec3* entCenter, const xVec3* point, F32 launchVelocity, F32 gravity, RunningThrow* thr,
                    F32* angle, F32* time)
#else
bool CalcTrajectory(const xVec3* entCenter, const xVec3* point, F32 launchVelocity, F32 gravity, RunningThrow* thr,
                    F32* angle, F32* time, bool enforceConstraints)
#endif
{
    xVec3 direction;
    xVec3Sub(&direction, point, entCenter);
    direction.y = 0.0f;
    xVec3Normalize(&direction, &direction);

    F32 h = point->y - entCenter->y;
    F32 d_x = point->x - entCenter->x;
    F32 d_z = point->z - entCenter->z;
    F32 d2 = xsqr(d_x) + xsqr(d_z);
    F32 V2 = xsqr(launchVelocity);
    F32 oog = 1.0f / gravity;
    F32 a = oog + oog * xsqr(h) / d2;
    F32 b = h - V2 * oog;
    F32 b2_4ac = xsqr(b) - 4.0f * a * (gravity * d2 / 4.0f);
    bool noSolution = false;
    F32 Vxz = 0.0f;
    F32 Vy = 0.0f;

    if (b2_4ac < 0.0f) {
        noSolution = true;
    } else {
        b2_4ac = xsqrt(b2_4ac);
        F32 Vxz1 = (-b + b2_4ac) / (2.0f * a);
        F32 Vxz2 = (-b - b2_4ac) / (2.0f * a);
        Vxz = MAX(Vxz1, Vxz2);
        Vy = V2 - Vxz;
#if !IN_JUL19
        if (Vy < 0.0001f) {
            noSolution = true;
        } else {
#endif
            Vxz = xsqrt(Vxz);
            Vy = xsqrt(Vy);
            if (Vxz / launchVelocity < 0.8660254f) {
                noSolution = true;
            }
            if (Vxz * (h * Vxz) + gravity * d2 / 2.0f < 0.0f) {
                Vy = -Vy;
            }
#if !IN_JUL19
        }
#endif
    }

#if !IN_JUL19
    if (enforceConstraints) {
        F32 tan = Vy / Vxz;
        if (tan > 0.57735026f || tan < -0.36397022f) {
            return false;
        }
        if (tan < -0.17632698f && d2 < xsqr(5.0f)) {
            return false;
        }
    }
#endif

    if (thr) {
        xVec3Cross(&thr->rotationAxis, &g_Y3, &direction);
        if (noSolution) {
            xVec3SMul(&thr->velocity, &direction, 0.8660254f * launchVelocity);
            thr->velocity.y = 0.5f * launchVelocity;
        } else {
            xVec3SMul(&thr->velocity, &direction, Vxz);
            thr->velocity.y = Vy;
        }
    }

    if (angle) {
        *angle = xDangleClamp(xatan2(Vy, Vxz));
    }

    if (time) {
        if (Vxz) {
            *time = xsqrt(d2) / Vxz;
        } else {
            *time = 0.0f;
        }
    }

    return !noSolution;
}

bool CalcTrajectoryLob(const xVec3* entCenter, const xVec3* point, F32 launchVelocity, F32 gravity, RunningThrow* thr,
                       F32* angle, F32* time)
{
    F32 vmax2 = xsqr(launchVelocity);
    F32 y0 = entCenter->y;
    F32 y1 = point->y;
    F32 dx = point->x - entCenter->x;
    F32 dy = y1 - y0;
    F32 dz = point->z - entCenter->z;

    F32 yvel2 = 2.0f * gravity * (1.0f + MAX(y0, y1) - y0);
    if (yvel2 > 0.93301266f * vmax2) {
        return false;
    }

    F32 yvel0 = xsqrt(yvel2);
    F32 rg = 1.0f / gravity;
    F32 yvel1 = xsqrt(yvel2 - 2.0f * gravity * dy);
    F32 t2 = rg * yvel1 + yvel0 * rg;
    F32 xzdist = xsqrt(xsqr(dx) + xsqr(dz));
    F32 xzvel = xzdist / t2;
    F32 xzvel2 = xsqr(xzvel);
    if (xzvel2 > vmax2 - yvel2) {
        return false;
    }

    if (xzvel2 < 0.0669873f * (yvel2 + xzvel2)) {
        return false;
    }

    if (angle) {
        *angle = xDangleClamp(xatan2(yvel0, xzvel));
    }

    if (time) {
        *time = t2;
    }

    if (thr) {
        F32 ixzdist = 1.0f / xzdist;
        F32 xdir = dx * ixzdist;
        F32 zdir = dz * ixzdist;
        thr->velocity.assign(xzvel * xdir, yvel0, xzvel * zdir);
        thr->rotationAxis.assign(zdir, 0.0f, -xdir);
    }

    return true;
}
#endif

#if !IN_JUL19
#if RAT || ROTU
bool CanHit(const xVec3& pos, const xVec3& target, const xVec3& direction, F32 throwRange, F32 cosMaxAngle,
            F32* lengthReturn, F32* cosAngleReturn)
#else
bool CanHit(const xVec3& pos, const xVec3& target, const xVec3& direction, F32 launchVelocity, F32 gravity,
            F32 cosMaxAngle, bool lobAtMe, F32* lengthReturn, F32* cosAngleReturn)
#endif
{
#if RAT || ROTU
    xASSERT(THROW_MAX_ANGLE <= M_PI_4);

    F32 targetHeight;
#endif
    xVec3 posToTargetXZ;
    xVec3Sub(&posToTargetXZ, &target, &pos);
#if RAT || ROTU
    targetHeight = posToTargetXZ.y;
#endif
    posToTargetXZ.y = 0.0f;

    F32 lengthToTargetXZ = xVec3LengthFast(&posToTargetXZ);
    xVec3SMulBy(&posToTargetXZ, 1.0f / MAX(EPSILON, lengthToTargetXZ));

    F32 cosAngle = xVec3Dot(&posToTargetXZ, &direction);
    if (cosAngle < cosMaxAngle) {
        return false;
    }

#if RAT || ROTU
    F32 tanThrowAngle = targetHeight / lengthToTargetXZ;
    if (tanThrowAngle > TAN_THROW_MAX_ANGLE || tanThrowAngle < TAN_THROW_MIN_ANGLE) {
        return false;
    }

    F32 cosThrowAngle = xsqrt(1.0f / (xsqr(tanThrowAngle) + 1.0f));
    if (lengthToTargetXZ / cosThrowAngle > throwRange) {
        return false;
    }

    if (lengthReturn) {
        *lengthReturn = lengthToTargetXZ;
    }

    if (cosAngleReturn) {
        *cosAngleReturn = cosAngle;
    }

    return true;
#else
    bool result;
    if (lobAtMe) {
        result = CalcTrajectoryLob(&pos, &target, launchVelocity, gravity, NULL, NULL, NULL);
    } else {
        result = CalcTrajectory(&pos, &target, launchVelocity, gravity, NULL, NULL, NULL, true);
    }

    if (result) {
        if (lengthReturn) {
            *lengthReturn = lengthToTargetXZ;
        }

        if (cosAngleReturn) {
            *cosAngleReturn = cosAngle;
        }

        return true;
    }

    return false;
#endif
}

#if !RAT && !ROTU
// GUESSED NAMES
struct hacked_target_list
{
    S32 scene;
    const U32* targets;
    S32 targets_size;
    F32 velocity_offset;
};

const U32 nj02_hacked_targets[] = {
    HASH_TUR_TOWER_NPC_01_A,
    HASH_TUR_TOWER_NPC_01_B,
    HASH_TUR_TOWER_NPC_01_C,
};

const hacked_target_list hacked_targets[] = {
    { IDTAG('N','J','0','2'), nj02_hacked_targets, ARRAY_LENGTH(nj02_hacked_targets), 10.0f },
};

void hack_throw_target(const xEnt* target, F32& velocity)
{
    if (!target) {
        return;
    }

    U32 id = target->id;
    for (S32 i = 0; i < (S32)ARRAY_LENGTH(hacked_targets); i++) {
        if ((S32)globals.sceneCur->sceneID != hacked_targets[i].scene) {
            return;
        }

        for (S32 j = 0; j < hacked_targets[i].targets_size; j++) {
            if (id == hacked_targets[i].targets[j]) {
                velocity += hacked_targets[i].velocity_offset;
                return;
            }
        }
    }
}
#endif

} // namespace
#endif

#if !RAT && !ROTU
bool SafeCalcTrajectoryLob(const xVec3* entCenter, const xVec3* point, F32 launchVelocity, F32 gravity,
                           RunningThrow* thr, F32* angle, F32* time)
{
    if (CalcTrajectoryLob(entCenter, point, launchVelocity, gravity, thr, angle, time)) {
        return true;
    }

#if IN_JUL19
    CalcTrajectory(entCenter, point, launchVelocity, gravity, thr, angle, time);
#else
    CalcTrajectory(entCenter, point, launchVelocity, gravity, thr, angle, time, false);
#endif
    return false;
}
#endif

#if RAT || ROTU || IN_JUL19
void DestroyThrow(RunningThrow& thr)
#else
void DestroyThrow(RunningThrow& thr, bool impact)
#endif
{
    xEnt* ent = thr.object;

#if ROTU
    if (ent) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            if (!CURPLAYERS[i]->Get_humanPlayer()) {
                CURPLAYERS[i]->GetHelperAI().InvalidateGuardPosition(*thr.object);
            }
        }
    }
#endif
    thr.object = NULL;

#if RAT || ROTU
    if (thr.ribbon) {
        zFXRibbonPoolDelete(thr.ribbon);
        thr.ribbon = NULL;
    }
#else
    if (thr.useDestroyCB) {
#if IN_JUL19
        U32 result = thr.property->destroyCB(ent, thr.property->destroyCBData);
        if ((result & 1) && thr.property->shrapnel) {
#else
        U32 result = thr.property->destroyCB(ent, thr.property->destroyCBData, impact);
        if (impact && (result & 1) && thr.property->shrapnel) {
#endif
            thr.property->shrapnel->initCB(thr.property->shrapnel, ent->model, NULL, NULL);
        }
    } else {
        ent->chkby |= k_XENT_COLLTYPE_PC;
    }
#endif
}

#if RAT || ROTU
xTWEAKABLE F32 SPARK_EMIT_PER_DIST = 2.0f;
xTWEAKABLE F32 SPARK_EMIT_DIST_RAND = 0.5f;
xTWEAKABLE F32 SPARK_DIR_VARIANCE_ANGLE = M_PI * 15.0f / 180.0f;
xTWEAKABLE F32 SPARK_LIFETIME_MIN = 0.5f;
xTWEAKABLE F32 SPARK_LIFETIME_RAND = 0.5f;
xTWEAKABLE F32 SPARK_VELOCITY_MIN = 10.0f;
xTWEAKABLE F32 SPARK_VELOCITY_RAND = 6.0f;
xTWEAKABLE F32 SPARK_SIZE_MIN = 0.1f;
xTWEAKABLE F32 SPARK_SIZE_RAND = 0.05f;
xTWEAKABLE F32 GLINT_LENGTH_MIN = 0.3f;
xTWEAKABLE F32 GLINT_LENGTH_RAND = 0.15f;
xTWEAKABLE F32 GLINT_LENGTH_CLAMP_MIN = 0.5f;
xTWEAKABLE F32 GLINT_LENGTH_CLAMP_RAND = 0.15f;

#if DEBUG || RELEASE
void AddSparkTweaks(const char* prefix)
{
    xAUTOTWEAK_VAR(prefix, SPARK_EMIT_PER_DIST, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPARK_EMIT_DIST_RAND, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPARK_DIR_VARIANCE_ANGLE, 0.0f, 360.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPARK_LIFETIME_MIN, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPARK_LIFETIME_RAND, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPARK_VELOCITY_MIN, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPARK_VELOCITY_RAND, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPARK_SIZE_MIN, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPARK_SIZE_RAND, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, GLINT_LENGTH_MIN, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, GLINT_LENGTH_RAND, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, GLINT_LENGTH_CLAMP_MIN, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, GLINT_LENGTH_CLAMP_RAND, 0.0f, 1000.0f, NULL, NULL, 0, true);
}
#endif

void EmitSparks(const xVec3& start, const xVec3& dir, F32 distance, F32 dt)
{
    S32 numParticles = zParticleCustomRequestSpark(distance * SPARK_EMIT_PER_DIST + 0.5f, -1);
    if (numParticles > 0) {
        xVec3* locList = (xVec3*)xMEMPUSHTEMP_L(numParticles * sizeof(xVec3), 0, 691);
        xVec3* dirList = (xVec3*)xMEMPUSHTEMP_L(numParticles * sizeof(xVec3), 0, 692);
        F32* lenVelList = (F32*)xMEMPUSHTEMP_L(numParticles * sizeof(F32), 0, 693);
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 696 : 694, locList, "Out of Memory while allocating %d bytes for Spark locs.", numParticles * sizeof(xVec3));
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 697 : 695, dirList, "Out of Memory while allocating %d bytes for Spark dirs.", numParticles * sizeof(xVec3));
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 698 : 696, lenVelList, "Out of Memory while allocating %d bytes for Spark vels.", numParticles * sizeof(F32));

        F32 cosangle = icos(SPARK_DIR_VARIANCE_ANGLE);
        xMat3x3 dirMat;
        xMat3x3LookVec(&dirMat, &dir);

        // BUG: dirList is tested twice
        if (locList && dirList && dirList) {
            S32 particleCounter;
            xVec3* locPtr = locList;
            xVec3* dirPtr = dirList;
            F32* lenPtr = lenVelList;
            for (particleCounter = 0; particleCounter < numParticles; particleCounter++) {
                *locPtr = start;
                locPtr->AddScale(dir, distance * particleCounter / numParticles + xrand_RandomFloatRange(-SPARK_EMIT_DIST_RAND, SPARK_EMIT_DIST_RAND));
                locPtr++;

                F32 ang = 2.0f * M_PI * xurand();
                F32 uz = xurand() * (1.0f - cosangle) + cosangle;
                F32 r = xsqrt(1.0f - xsqr(uz));
                dirPtr->assign(r * icos(ang), r * isin(ang), uz);
                xMat3x3RMulVec(dirPtr, &dirMat, dirPtr);
                dirPtr->Scale(xrand_GenRandFloat() * SPARK_VELOCITY_RAND + SPARK_VELOCITY_MIN);
                dirPtr++;

                F32 length = xrand_GenRandFloat() * GLINT_LENGTH_RAND + GLINT_LENGTH_MIN;
                *lenPtr = MIN(length, GLINT_LENGTH_CLAMP_MIN);
                lenPtr++;
            }

            zParticleCustomEmitSpark(locList, dirList, numParticles, SPARK_LIFETIME_MIN,
                                     SPARK_LIFETIME_RAND, SPARK_SIZE_MIN, SPARK_SIZE_RAND, dt, 20.0f, -1);
            zParticleCustomEmitGlint(locList, dirList, lenVelList, numParticles, SPARK_LIFETIME_MIN,
                                     SPARK_LIFETIME_RAND, SPARK_SIZE_MIN, SPARK_SIZE_RAND, GLINT_LENGTH_MIN, GLINT_LENGTH_RAND, GLINT_LENGTH_CLAMP_MIN, GLINT_LENGTH_CLAMP_RAND, dt, 20.0f, -1);
        }

        xMEMPOPTEMP(lenVelList);
        xMEMPOPTEMP(dirList);
        xMEMPOPTEMP(locList);
    }
}

z::smoke_trail::smoke_config smokeConfig;

void SetupSmoke()
{
    smokeConfig = z::smoke_trail::default_config;
    smokeConfig.SMOKE_ALPHA_DELTA = -0.3f;
    smokeConfig.SMOKE_COLOR = 0.3f;
    smokeConfig.SMOKE_EMIT_RATE = 20.0f;
    smokeConfig.SMOKE_ROTATION_DELTA_MAX = 1.0f;
    smokeConfig.SMOKE_ROTATION_DELTA_MIN = -1.0f;
    smokeConfig.START_ALPHA = 0.6f;
    smokeConfig.SMOKE_SIZE_DELTA = 1.1f;
    smokeConfig.SMOKE_START_SIZE = 0.5f;
#if DEBUG || RELEASE
    z::smoke_trail::add_tweaks("Player|Grab|Smoke trail|", &smokeConfig);
#endif
}

void EmitRibbon(RunningThrow& thr, xVec3& currentPosition, xVec3& lastPosition)
{
    if (thr.ribbon->empty()) {
        thr.ribbon->insert(lastPosition, xVec3::m_Null, 0.0f, 0.0f, 0);
        thr.ribDistance = 0.0f;
        thr.ribAverageWidth = xVec3::m_Null;
    }
    xVec3 dir;
    dir.Sub(currentPosition, thr.lastPosition);
    thr.ribDistance += currentPosition.Distance(thr.lastPosition);

    xVec3* prevWidth = &thr.ribbon->begin()->norm;

    if (xfeq0(dir.length2())) {
        return;
    }

    dir.normalize();
    xVec3 widthDir;
    widthDir.cross(dir, globals.cam->mat.at);
    if (xfeq0(widthDir.length2())) {
        return;
    }
    widthDir.normalize();
    thr.ribAverageWidth += widthDir;
    if (thr.ribDistance >= 0.2f) {
        thr.ribAverageWidth.safe_normalize(widthDir);
        xVec3 negWidthDir;
        negWidthDir.Negate(thr.ribAverageWidth);
        xVec3 norm;
        if (xVec3Dot(prevWidth, &negWidthDir) > xVec3Dot(prevWidth, &thr.ribAverageWidth)) {
            norm = negWidthDir;
        } else {
            norm = thr.ribAverageWidth;
        }
        for (S32 ct = 0; ct < (S32)thr.ribbon->size() && ct < 4; ct++) {
            norm += (thr.ribbon->begin() + ct)->norm;
        }
        xASSERT_L(RT_FIRST_PLAYABLE ? 798 : 796, norm.length() > .0001f);
        norm.normalize();
        thr.ribbon->insert(currentPosition, norm, 1.0f, 1.0f, 0);
        thr.ribAverageWidth = xVec3::m_Null;
        thr.ribDistance = 0.0f;
    }
}
#else
#if IN_JUL19
void CalcTrajectory(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point, const xVec3* velocity,
                    F32 launchVelocity, F32 gravity, RunningThrow* thr, F32* angle, bool lobAtMe)
#else
void LeadCalcTrajectory(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point, const xVec3* velocity,
                        F32 launchVelocity, F32 gravity, RunningThrow* thr, F32* angle, bool lobAtMe,
                        F32* timeReturn)
#endif
{
#if !IN_JUL19
    if (angle) {
        *angle = 0.5235988f;
    }

    if (timeReturn) {
        *timeReturn = 0.0f;
    }

    xVec3 dir = *point - *xBoundCenter(&ent->bound);
    dir.y = 0.0f;
    if (dir.length2() < 1.0f) {
        if (thr) {
            dir.safe_normalize(g_X3);
            xVec3Cross(&thr->rotationAxis, &g_Y3, &dir);
            xVec3SMul(&thr->velocity, &dir, 0.9396926f * launchVelocity);
            thr->velocity.y = -0.34202015f * launchVelocity;
        }
        return;
    }
#endif

    xVec3 last_point = *point;
    F32 miss_distance_2 = HUGE;
    S32 depth = 0;
    while (depth < 10 && miss_distance_2 > xsqr(0.5f)) {
        depth++;

        F32 time;
#if IN_JUL19
        if (lobAtMe) {
            SafeCalcTrajectoryLob(xBoundCenter(&ent->bound), &last_point, launchVelocity, gravity, thr, angle, &time);
        } else {
            CalcTrajectory(xBoundCenter(&ent->bound), &last_point, launchVelocity, gravity, thr, angle, &time);
        }
#else
        bool result;
        if (lobAtMe) {
            result = SafeCalcTrajectoryLob(xBoundCenter(&ent->bound), &last_point, launchVelocity, gravity, thr,
                                           angle, &time);
        } else {
            result = CalcTrajectory(xBoundCenter(&ent->bound), &last_point, launchVelocity, gravity, thr, angle,
                                    &time, false);
        }

        if (!result) {
            return;
        }
#endif

        xVec3 new_point;
#if IN_JUL19
        if (target && target->baseType == eBaseTypeNPC &&
            ((const zNPC::base*)target)->get_type() == NPC_TYPE_VELOCIPOD) {
            new_point = ((const zNPC::velocipod*)target)->get_future_position(time);
        } else {
#else
        if (target && target->baseType == eBaseTypeNPC &&
            (((const zNPC::base*)target)->get_type() == NPC_TYPE_VELOCIPOD ||
             ((const zNPC::base*)target)->get_type() == NPC_TYPE_HELIBOT)) {
            new_point = ((const zNPC::flying_npc_generic<zNPC::common>*)target)->get_future_position(time);
        } else {
#endif
            new_point = *point + *velocity * time;
        }

#if IN_JUL19
        if (!CanHit(*xBoundCenter(&thrower->bound), new_point, *(xVec3*)&thrower->model->Mat->at, launchVelocity,
                    gravity, 0.9396926f, lobAtMe, NULL, NULL)) {
            return;
        }
#endif

        miss_distance_2 = (new_point - last_point).length2();
        last_point = new_point;

#if !IN_JUL19
        if (timeReturn) {
            *timeReturn = time;
        }
#endif
    }
}
#endif

} // namespace

#if RAT || ROTU
void zThrowableSystemAddTarget(const xVec3* target, U8 priority)
#else
void zThrowableSystemAddTarget(const xVec3* target, U8 priority, bool lobAtMe)
#endif
{
#if DEBUG || RELEASE
    for (S32 i = 0; i < addedTargetsCount; i++) {
        xASSERT(addedTargets[i].target != target);
    }
#endif
    xASSERT_FMT(addedTargetsCount < addedTargetsMaxCount, "Increase the max count for throwable added targets");

    addedTargets[addedTargetsCount].target = target;
    addedTargets[addedTargetsCount].priority = priority;
#if !RAT && !ROTU
    addedTargets[addedTargetsCount].lobAtMe = lobAtMe;
#endif
    addedTargetsCount++;
}

namespace {

#if RAT || ROTU
template <class T>
void swap(T& data1, T& data2)
#else
template <class T>
inline void swap(T& data1, T& data2)
#endif
{
    T temp = data1;
    data1 = data2;
    data2 = temp;
}

} // namespace

void zThrowableSystemRemoveTarget(const xVec3* target)
{
    for (S32 i = 0; i < addedTargetsCount; i++) {
        if (addedTargets[i].target == target) {
            swap(addedTargets[i], addedTargets[--addedTargetsCount]);
            return;
        }
    }
    xFAIL_MSG("Trying to remove a target that hasn't been added");
}
void zThrowableSystemClearAddedTargets()
{
    xMemorySetV32A32(addedTargets, 0, sizeof(PointTarget) * addedTargetsMaxCount);
    addedTargetsCount = 0;
}

#if !RAT && !ROTU
void zThrowableSystemAddAdditionalCollisionHandler(zThrowableSystemCollisionHandler* handler)
{
    additionalCollisionHandler = handler;
}
#endif

S32 zThrowableSystemFindRunningThrow(const xEnt* object)
{
#if RAT || ROTU
    if (!runningThrows) {
        return -1;
    }
#endif
    for (S32 i = 0; i < runningThrowsMaxCount; i++)
        if (runningThrows[i].object == object)
            return i;

    return -1;
}

xEnt* zThrowableSystemFindRunningThrowObject(S32 index)
{
    return runningThrows[index].object;
}

#if RAT || ROTU
xEnt* zThrowableSystemFindRunningThrowTarget(S32 index)
{
    if (!runningThrows[index].object) {
        return NULL;
    }
    return (xEnt*)runningThrows[index].target;
}
#elif !IN_JUL19
F32 zThrowableSystemTimeToTarget(S32 index)
{
    return runningThrows[index].targetTime - runningThrows[index].time;
}
#endif

void zThrowableSystemStartScenePrepare()
{
    throwModelMap = NULL;
    throwModelMapCount = 0;
    throwModelMapMaxCount = 0;
#if DEBUG || RELEASE
    throwModelMapUnsorted = true;
#endif
    throwProperties = NULL;
    throwPropertiesCount = 0;
    throwPropertiesMaxCount = 0;
#if !RAT && !ROTU
    additionalCollisionHandler = NULL;
#endif
    runningThrows = NULL;
    addedTargets = (PointTarget*)xMEMALLOC_L(sizeof(PointTarget) * addedTargetsMaxCount, 0, eMemMgrTag_ThrowableSystem, 0, 879);
    zThrowableSystemClearAddedTargets();

#if RAT || ROTU
    SetupSmoke();

    shockwaveConfig.maxTime = SHOCKWAVE_TIME;
    shockwaveConfig.maxScale.assign(1.0f);
    shockwaveConfig.modelFile = xModelFindAtomic(HASH_fx_nuke_bob_shock);
    shockwaveConfig.surface = NULL;
#endif

#if DEBUG
    xDebugModeAdd("DM_THROW", ThrowDebugCallback);
#endif
}

#if !RAT && !ROTU
void zThrowableSystemUseStrongVel(bool strong)
{
    sUseStrongVel = strong;
}
#endif

void zThrowableSystemAddBasicTypes()
{
    xASSERT_MSG_L(RT_FIRST_PLAYABLE ? 899 : 897, throwModelMap == NULL, "AddBasicTypes must be called after scene prepare");

    S32 count = xSTAssetCountByType('TRWT');
    throwPropertiesMaxCount = 0x30;
    throwModelMapMaxCount = 0x90;
    for (S32 i = 0; i < count; i++) {
        U32 size;
        ThrowableTableAsset* table = (ThrowableTableAsset*)xSTFindAssetByType('TRWT', i, &size);
        xTableAssetValidate_L(RT_FIRST_PLAYABLE ? 909 : 907, *table, size, ThrowableTableAsset, ThrowableTableAssetRow, "Throwable Table");
        throwModelMapMaxCount += table->numRows * 2;
        throwPropertiesMaxCount += table->numRows;
    }

    throwModelMapCount = 0;
    throwModelMap = (ThrowableModelMap*)xMEMALLOC_L(throwModelMapMaxCount * sizeof(ThrowableModelMap), 0, eMemMgrTag_ThrowableSystem, 0, 914);

    throwPropertiesCount = 0;
#if IN_JUL19
    throwProperties = (ThrowableProperty*)xMEMALLOC_L(throwPropertiesMaxCount * sizeof(ThrowableProperty), 0, eMemMgrTag_ThrowableSystem, 0, 917);
    xMemorySetV32A32(throwProperties, 0, throwPropertiesMaxCount * sizeof(ThrowableProperty));
#else
    throwProperties = (zThrowableProperty*)xMEMALLOC_L(throwPropertiesMaxCount * sizeof(zThrowableProperty), 0, eMemMgrTag_ThrowableSystem, 0, 917);
    xMemorySetV32A32(throwProperties, 0, throwPropertiesMaxCount * sizeof(zThrowableProperty));
#endif

    for (S32 i = 0; i < count; i++) {
        ThrowableTableAsset* table = (ThrowableTableAsset*)xSTFindAssetByType('TRWT', i, NULL);
        for (U32 j = 0; j < table->numRows; j++) {
            const StaticThrowableProperty& staticProperties = staticThrowableProperties[table->rows[j].type];
#if RAT || ROTU
            throwProperties[throwPropertiesCount].maxThrowSpeed = staticProperties.maxThrowSpeed;
            throwProperties[throwPropertiesCount].minThrowSpeed = staticProperties.minThrowSpeed;
            throwProperties[throwPropertiesCount].dropSpeed = staticProperties.dropSpeed;
            throwProperties[throwPropertiesCount].rotationRate = staticProperties.rotationRate;
            throwProperties[throwPropertiesCount].maxThrowTime = staticProperties.maxThrowTime;
#else
            if (sUseStrongVel) {
                throwProperties[throwPropertiesCount].velocity = staticProperties.strongVelocity;
            } else {
                throwProperties[throwPropertiesCount].velocity = staticProperties.weakVelocity;
            }
            throwProperties[throwPropertiesCount].dropVelocity = staticProperties.dropVelocity;
            throwProperties[throwPropertiesCount].rotationRate = staticProperties.rotationRate;
            throwProperties[throwPropertiesCount].gravity = staticProperties.gravity;
#endif
            throwProperties[throwPropertiesCount].collideCB = staticProperties.collideCB;
            throwProperties[throwPropertiesCount].destroyCB = staticProperties.destroyCB;
            throwProperties[throwPropertiesCount].collideCBData = &table->rows[j];
#if !IN_JUL19
            throwProperties[throwPropertiesCount].destroyCBData = &table->rows[j];
#endif
            throwProperties[throwPropertiesCount].splashID = staticProperties.splashName ? zSplashFindType(staticProperties.splashName) : -1;
#if !IN_JUL19
            throwProperties[throwPropertiesCount].splashID = staticProperties.splashName ? zSplashFindType(staticProperties.splashName) : -1;
            throwProperties[throwPropertiesCount].flags = staticProperties.flags;
#endif
            if (table->rows[j].shrapnel) {
                throwProperties[throwPropertiesCount].shrapnel = (zShrapnelAsset*)xSTFindAsset(table->rows[j].shrapnel);
            }
            throwModelMap[throwModelMapCount].model = table->rows[j].model;
            throwModelMap[throwModelMapCount].property = throwPropertiesCount;
            throwModelMap[throwModelMapCount].animCode = staticProperties.animCode;
            throwModelMapCount++;

            throwModelMap[throwModelMapCount].model = xStrHashCat(table->rows[j].model, ".DFF");
            throwModelMap[throwModelMapCount].property = throwPropertiesCount;
            throwModelMap[throwModelMapCount].animCode = staticProperties.animCode;
            throwModelMapCount++;

            throwModelMap[throwModelMapCount].model = xStrHashCat(table->rows[j].model, ".MINF");
            throwModelMap[throwModelMapCount].property = throwPropertiesCount;
            throwModelMap[throwModelMapCount].animCode = staticProperties.animCode;
            throwModelMapCount++;

            throwPropertiesCount++;
        }
    }
}

#if RAT || ROTU
void zThrowableSystemRegister(U32 baseModel, U32 animCode, F32 minThrowSpeed, F32 maxThrowSpeed, F32 dropSpeed,
                              F32 maxThrowTime, F32 rotationRate, zThrowableCollideCallback collide, void* collideData,
                              zThrowableDestroyCallback destroy, void* destroyData, zShrapnelAsset* shrapnel,
                              const char* splashName, U32 flags, const xVec3* preferOffset, const xVec3* preferUp)
#elif IN_JUL19
void zThrowableSystemRegister(U32 baseModel, U32 animCode, F32 strongVelocity, F32 weakVelocity, F32 dropVelocity,
                              F32 rotationRate, F32 gravity, zThrowableCollideCallback collide, void* collideData,
                              zThrowableDestroyCallback destroy, void* destroyData, zShrapnelAsset* shrapnel,
                              const char* splashName)
#else
void zThrowableSystemRegister(U32 baseModel, U32 animCode, F32 strongVelocity, F32 weakVelocity, F32 dropVelocity,
                              F32 rotationRate, F32 gravity, zThrowableCollideCallback collide, void* collideData,
                              zThrowableDestroyCallback destroy, void* destroyData, zShrapnelAsset* shrapnel,
                              const char* splashName, U32 flags, const xVec3* preferOffset, const xVec3* preferUp)
#endif
{
    if (!throwModelMap) {
        return;
    }

    xASSERT_L(RT_FIRST_PLAYABLE ? 977 : 975, throwPropertiesCount < throwPropertiesMaxCount);
#if IN_JUL19
    if (sUseStrongVel) {
        throwProperties[throwPropertiesCount].velocity = strongVelocity;
    } else {
        throwProperties[throwPropertiesCount].velocity = weakVelocity;
    }
    throwProperties[throwPropertiesCount].dropVelocity = dropVelocity;
    throwProperties[throwPropertiesCount].rotationRate = rotationRate;
    throwProperties[throwPropertiesCount].gravity = gravity;
    throwProperties[throwPropertiesCount].collideCB = collide;
    throwProperties[throwPropertiesCount].collideCBData = collideData;
    throwProperties[throwPropertiesCount].destroyCB = destroy;
    throwProperties[throwPropertiesCount].destroyCBData = destroyData;
    throwProperties[throwPropertiesCount].shrapnel = shrapnel;
    throwProperties[throwPropertiesCount].splashID = splashName ? zSplashFindType(splashName) : -1;
#else
    zThrowableProperty& props = throwProperties[throwPropertiesCount];
#if RAT || ROTU
    props.minThrowSpeed = minThrowSpeed;
    props.maxThrowSpeed = maxThrowSpeed;
    props.maxThrowTime = maxThrowTime;
    props.dropSpeed = dropSpeed;
    props.rotationRate = rotationRate;
#else
    if (sUseStrongVel) {
        props.velocity = strongVelocity;
    } else {
        props.velocity = weakVelocity;
    }
    props.dropVelocity = dropVelocity;
    props.rotationRate = rotationRate;
    props.gravity = gravity;
#endif
    props.collideCB = collide;
    props.collideCBData = collideData;
    props.destroyCB = destroy;
    props.destroyCBData = destroyData;
    props.shrapnel = shrapnel;
    props.splashID = splashName ? zSplashFindType(splashName) : -1;
    props.flags = flags;
    props.preferOffset = !preferOffset ? g_O3 : *preferOffset;
    props.preferUp = !preferUp ? g_Y3 : *preferUp;
#endif

    InsertModelMap(baseModel, throwPropertiesCount, animCode);
    InsertModelMap(xStrHashCat(baseModel, ".DFF"), throwPropertiesCount, animCode);
    InsertModelMap(xStrHashCat(baseModel, ".MINF"), throwPropertiesCount, animCode);

    throwPropertiesCount++;
}

void zThrowableSystemFinishScenePrepare()
{
    if (!throwModelMap) {
        return;
    }

    quicksort_uint(throwModelMap, throwModelMapCount, sizeof(ThrowableModelMap), 0);
#if DEBUG || RELEASE
    throwModelMapUnsorted = false;
#endif

    zScene* sc = globals.sceneCur;
    for (U32 i = 0; i < sc->num_base; i++) {
        xBase* base = sc->base[i];
        xASSERT_L(RT_FIRST_PLAYABLE ? 1019 : 1017, base);
#if RAT || ROTU
        if (base && (base->baseType == eBaseTypeStatic || base->baseType == eBaseTypeBoulder ||
                     base->baseType == eBaseTypePlatform)) {
#else
        if (base && (base->baseType == eBaseTypeStatic || base->baseType == eBaseTypeNPC ||
                     base->baseType == eBaseTypeBoulder)) {
#endif
            xEnt* ent = (xEnt*)base;
            if (GetThrowableProperty(ent->asset->modelInfoID)) {
                ent->moreFlags |= k_MORE_FLAGS_THROWABLE;
                ent->asset->moreFlags |= k_MORE_FLAGS_THROWABLE;
            }
        }
    }

    runningThrows = (RunningThrow*)xMEMALLOC_L(sizeof(RunningThrow) * runningThrowsMaxCount, 0, eMemMgrTag_ThrowableSystem, 0, 1034);
    xMemorySetV32A32(runningThrows, 0, sizeof(RunningThrow) * runningThrowsMaxCount);

#if DEBUG || RELEASE
    static tweak_callback cbAngle = tweak_callback::create_change(OnThrowAngleChange);
    cbAngle.convert_mem_to_tweak = RadiansToDegrees;
    cbAngle.convert_tweak_to_mem = DegreesToRadians;
    xTWEAK("Player|Grab|THROW_MAX_ANGLE", &THROW_MAX_ANGLE, 0.0f, 1000.0f, &cbAngle, NULL, 0);
    xTWEAK("Player|Grab|THROW_MAX_TIME", &THROW_MAX_TIME, 0.0f, 1000.0f, NULL, NULL, 0);

    static tweak_callback cbDropAngle = tweak_callback::create_change(OnDropAngleChange);
    cbDropAngle.convert_mem_to_tweak = RadiansToDegrees;
    cbDropAngle.convert_tweak_to_mem = DegreesToRadians;
    xTWEAK("Player|Grab|DROP_ANGLE", &DROP_ANGLE, 0.0f, 1000.0f, &cbDropAngle, NULL, 0);

    static tweak_callback cbTargetAngle = tweak_callback::create_change(OnThrowTargetAngleChange);
    cbTargetAngle.convert_mem_to_tweak = RadiansToDegrees;
    cbTargetAngle.convert_tweak_to_mem = DegreesToRadians;
    xTWEAK("Player|Grab|THROW_TARGET_MAX_ANGLE", &THROW_TARGET_MAX_ANGLE, 0.0f, 1000.0f, &cbTargetAngle, NULL, 0);

    xTWEAK("Player|Grab|SPLASH_MIN_DIST", &SPLASH_MIN_DIST, 0.0f, 1000.0f, NULL, NULL, 0);

#if RAT || ROTU
    static tweak_callback cbMaxThrowSpeed = tweak_callback::create_change(OnMaxThrowSpeedChange);
    xTWEAK("Player|Grab|Throw Velocity Max|Small", &staticThrowableProperties[0].maxThrowSpeed, 0.1f, 1000.0f, &cbMaxThrowSpeed, &staticThrowableProperties[0], 0);
    xTWEAK("Player|Grab|Throw Velocity Max|Medium", &staticThrowableProperties[1].maxThrowSpeed, 0.1f, 1000.0f, &cbMaxThrowSpeed, &staticThrowableProperties[1], 0);
    xTWEAK("Player|Grab|Throw Velocity Max|Large", &staticThrowableProperties[2].maxThrowSpeed, 0.1f, 1000.0f, &cbMaxThrowSpeed, &staticThrowableProperties[2], 0);

    static tweak_callback cbMinThrowSpeed = tweak_callback::create_change(OnMinThrowSpeedChange);
    xTWEAK("Player|Grab|Throw Velocity Min|Small", &staticThrowableProperties[0].minThrowSpeed, 0.1f, 1000.0f, &cbMinThrowSpeed, &staticThrowableProperties[0], 0);
    xTWEAK("Player|Grab|Throw Velocity Min|Medium", &staticThrowableProperties[1].minThrowSpeed, 0.1f, 1000.0f, &cbMinThrowSpeed, &staticThrowableProperties[1], 0);
    xTWEAK("Player|Grab|Throw Velocity Min|Large", &staticThrowableProperties[2].minThrowSpeed, 0.1f, 1000.0f, &cbMinThrowSpeed, &staticThrowableProperties[2], 0);

    static tweak_callback cbDrop = tweak_callback::create_change(OnDropVelocityChange);
    xTWEAK("Player|Grab|Drop Velocity|Small", &staticThrowableProperties[0].dropSpeed, 0.1f, 1000.0f, &cbDrop, &staticThrowableProperties[0], 0);
    xTWEAK("Player|Grab|Drop Velocity|Medium", &staticThrowableProperties[1].dropSpeed, 0.1f, 1000.0f, &cbDrop, &staticThrowableProperties[1], 0);
    xTWEAK("Player|Grab|Drop Velocity|Large", &staticThrowableProperties[2].dropSpeed, 0.1f, 1000.0f, &cbDrop, &staticThrowableProperties[2], 0);
#endif

    static tweak_callback cbRotationRate = tweak_callback::create_change(OnRotationRateChange);
    cbRotationRate.convert_mem_to_tweak = RadiansToDegrees;
    cbRotationRate.convert_tweak_to_mem = DegreesToRadians;
    xTWEAK("Player|Grab|Rotation Rates|Small", &staticThrowableProperties[0].rotationRate, 0.1f, 1000.0f, &cbRotationRate, &staticThrowableProperties[0], 0);
    xTWEAK("Player|Grab|Rotation Rates|Medium", &staticThrowableProperties[1].rotationRate, 0.1f, 1000.0f, &cbRotationRate, &staticThrowableProperties[1], 0);
    xTWEAK("Player|Grab|Rotation Rates|Large", &staticThrowableProperties[2].rotationRate, 0.1f, 1000.0f, &cbRotationRate, &staticThrowableProperties[2], 0);

    xTWEAK_BOOL("Debugging Options|Player|Draw Throw Collision", &sDrawThrowCollision, NULL, NULL, 0);
    xTWEAK_BOOL("Debugging Options|Player|Draw Throw Targeting", &sDrawThrowTargeting, NULL, NULL, 0);

    const char* prefix = "Player|Grab|";
    xAUTOTWEAK_VAR(prefix, FALLING_DECELERATION_XZ, 0.0f, 10000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, FALLING_GRAVITY, 0.0f, 10000.0f, NULL, NULL, 0, true);

#if RAT || ROTU
    xAUTOTWEAK(prefix, "CarryDamageMult|Normal", &carryDamageMultipliers[0], 0.01f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "CarryDamageMult|Level1", &carryDamageMultipliers[1], 0.01f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "CarryDamageMult|Level2", &carryDamageMultipliers[2], 0.01f, 10000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "CarryRadiusMult|Normal", &carryRadiusMultipliers[0], 0.01f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "CarryRadiusMult|Level1", &carryRadiusMultipliers[1], 0.01f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "CarryRadiusMult|Level2", &carryRadiusMultipliers[2], 0.01f, 10000.0f, NULL, NULL, 0, false);

    shockwaveConfig.AddTweaks("Player|Grab|Shockwave|");

    AddSparkTweaks("Player|Grab|Spark effect|");
#endif
#endif
}

void zThrowableSystemReset()
{
    if (throwModelMap)
        xMemorySetV32A32(runningThrows, 0, sizeof(RunningThrow) * runningThrowsMaxCount);
}

U32 zThrowableSystemGetAnimCode(U32 model)
{
    const ThrowableModelMap* entry = binary_find(throwModelMap, throwModelMap + throwModelMapCount, model, BinaryMapCompare());
    return entry != throwModelMap + throwModelMapCount ? entry->animCode : 0;
}

#if !IN_JUL19
zThrowableProperty* zThrowableSystemGetProperty(U32 model)
{
    return GetThrowableProperty(model);
}
#endif

bool zThrowableSystemModelAddedBeforeSort(U32 model)
{
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1137 : 1135, throwModelMapUnsorted, "Only call this when the model map is unsorted. If it's sorted, then you have a fastest alternative \"zThrowableSystemModelAdded\"");
    for (U32 i = 0; i < throwModelMapCount; i++) {
        if (model == throwModelMap[i].model) {
            return true;
        }
    }
    return false;
}

bool zThrowableSystemModelAdded(U32 model)
{
    xASSERT_FMT(!throwModelMapUnsorted, "Only call this when the model map is sorted. The results to this call will most likely be wrong. You should be calling \"zThrowableSystemModelAddedBeforeSort\"");
    const ThrowableModelMap* entry = binary_find(throwModelMap, throwModelMap + throwModelMapCount, model, BinaryMapCompare());
    return entry != throwModelMap + throwModelMapCount;
}

static xEnt* lastTarget;

#if RAT || ROTU
F32 zThrowableSystemGetLaunchPointAngle(xEnt*, xEnt* ent, const xEnt*, const xVec3* point, const xVec3* velocity)
#else
F32 zThrowableSystemGetLaunchPointAngle(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point,
                                        const xVec3* velocity)
#endif
{
    F32 angle;
#if RAT || ROTU
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
    CalcTrajectory(xBoundCenter(&ent->bound), point, property, velocity, NULL, &angle, NULL);
#elif IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
    CalcTrajectory(thrower, ent, target, point, velocity, property->velocity, property->gravity, NULL, &angle, false);
#else
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
    LeadCalcTrajectory(thrower, ent, target, point, velocity, property->velocity, property->gravity, NULL, &angle,
                       false, NULL);
#endif
    return angle;
}

#if !RAT && !ROTU
bool zThrowableSystemCalcTrajectory(xEnt* ent, const xVec3* point, F32 launchVelocity, F32 gravity, F32* angle,
                                    F32* time)
{
#if IN_JUL19
    return CalcTrajectory(xBoundCenter(&ent->bound), point, launchVelocity, gravity, NULL, angle, time);
#else
    return CalcTrajectory(xBoundCenter(&ent->bound), point, launchVelocity, gravity, NULL, angle, time, false);
#endif
}
#endif

#if RAT || ROTU
void zThrowableSystemLaunchPoint(xEnt*, xEnt* ent, const xEnt* target, const xVec3* point, const xVec3*,
                                 zCommonPlayerUpgradeLevel throwUpgradeLevel, xVec3* throwVelocity)
#else
void zThrowableSystemLaunchPoint(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point,
                                 const xVec3* velocity, bool lobAtMe)
#endif
{
#if IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#else
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#endif
    RunningThrow* thr = AllocateThrow(ent, property);
#if RAT || ROTU
    thr->upgradeLevel = throwUpgradeLevel;
    thr->target = target;
    CalcTrajectory(xBoundCenter(&ent->bound), point, property, NULL, thr, NULL, NULL);

    if (throwVelocity) {
        xVec3Copy(throwVelocity, &thr->velocity);
    }
#elif IN_JUL19
    CalcTrajectory(thrower, ent, target, point, velocity, property->velocity, 25.0f, thr, NULL, lobAtMe);
#else
    F32 launchVelocity = property->velocity;
    hack_throw_target(target, launchVelocity);

    xMat4x3* frame = xEntGetFrame(ent);
    xVec3ScaleC(thr->velocity, frame->at, 0.8660254f * launchVelocity);
    xVec3 up;
    xVec3ScaleC(up, frame->up, 0.5f * launchVelocity);
    xVec3AddTo(thr->velocity, up);

    LeadCalcTrajectory(thrower, ent, target, point, velocity, launchVelocity, 25.0f, thr, NULL, lobAtMe,
                       &thr->targetTime);
#endif
}

F32 zThrowableSystemGetLaunchDirAngle()
{
#if RAT || ROTU
    return 0.0f;
#else
    return 0.5235988f;
#endif
}

F32 zThrowableSystemGetLaunchVelocity(xEnt* ent)
{
#if IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#else
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#endif
    xASSERT(property != NULL);
#if RAT || ROTU
    return property->maxThrowSpeed;
#else
    return property->velocity;
#endif
}

#if RAT || ROTU
void zThrowableSystemLaunchDirection(zPlayer* player, xEnt* ent, const xVec3* directionXZ,
                                     zCommonPlayerUpgradeLevel throwUpgradeLevel, xVec3* throwVelocity)
#else
void zThrowableSystemLaunchDirection(xEnt* ent, const xVec3* directionXZ)
#endif
{
    RunningThrow* thr = AllocateThrow(ent, NULL);
#if RAT || ROTU
    thr->upgradeLevel = throwUpgradeLevel;
    xVec3SMul(&thr->velocity, directionXZ, thr->property->maxThrowSpeed);
    thr->velocity.y = 0.0f;
#else
    xVec3SMul(&thr->velocity, directionXZ, 0.8660254f * thr->property->velocity);
    thr->velocity.y = 0.5f * thr->property->velocity;
#endif
    xVec3Cross(&thr->rotationAxis, &g_Y3, directionXZ);

#if RAT || ROTU
    player->model->Anim->Single->BilinearLerp[0] = 0.0f;

    if (throwVelocity) {
        xVec3Copy(throwVelocity, &thr->velocity);
    }
#else
    ZPLAYER->model->Anim->Single->BilinearLerp[0] = 0.6666667f;
#endif
}

#if !RAT && !ROTU
void zThrowableSystemLaunchWithVelocity(xEnt* ent, const xVec3* velocity)
{
    RunningThrow* thr = AllocateThrow(ent, NULL);
    xVec3Copy(&thr->velocity, velocity);

    xVec3 directionXZ;
    xVec3Init(&directionXZ, velocity->x, 0.0f, velocity->z);
    F32 len = xVec3Length(&directionXZ);
    if (len < EPSILON) {
        xVec3Init(&directionXZ, 1.0f, 0.0f, 0.0f);
    } else {
        xVec3SMulBy(&directionXZ, 1.0f / len);
    }
    xVec3Cross(&thr->rotationAxis, &g_Y3, &directionXZ);

    stats::add("Throws", 1.0f);
    lastTarget = ent;

    ZPLAYER->model->Anim->Single->BilinearLerp[0] = 0.6666667f;
}
#endif

#if !RAT || ALLGAMES_SUPPORT // ADDED (evilengine, --allgames): Rise of the Underminer's Mr. Incredible drops what he carries
void zThrowableSystemDrop(xEnt* ent, const xVec3* direction)
{
    RunningThrow* thr = AllocateThrow(ent, NULL);
#if ROTU || ALLGAMES_SUPPORT
    thr->upgradeLevel = ezCommonPlayerUpgradeLevel_Normal;
    xVec3SMul(&thr->velocity, direction, COS_DROP_ANGLE * thr->property->dropSpeed);
    thr->velocity.y = SIN_DROP_ANGLE * thr->property->dropSpeed;
    thr->rotationRate = 0.0f;
    thr->dropped = true;
#else
    xVec3SMul(&thr->velocity, direction, COS_DROP_ANGLE * thr->property->dropVelocity);
    thr->velocity.y = SIN_DROP_ANGLE * thr->property->velocity;
    thr->rotationRate = 0.0f;
    thr->useDestroyCB = true;
#endif
}
#endif

#if IN_JUL19
void zThrowableSystemDestroy(xEnt* ent)
#else
void zThrowableSystemDestroy(xEnt* ent, bool impact)
#endif
{
    if (!runningThrows) {
        return;
    }

    S32 index = zThrowableSystemFindRunningThrow(ent);
    if (index != -1) {
        runningThrows[index].object = NULL;
    }

#if IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#else
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#endif
    if (property) {
#if IN_JUL19
        U32 result = property->destroyCB(ent, property->destroyCBData);
#else
        U32 result = property->destroyCB(ent, property->destroyCBData, impact);
#endif
        if ((result & 1) && property->shrapnel) {
#if RAT || ROTU
            property->shrapnel->initCB(property->shrapnel, ent->model, NULL, NULL, NULL);
#else
            property->shrapnel->initCB(property->shrapnel, ent->model, NULL, NULL);
#endif
        }
    }
}

#if RAT || ROTU
void zThrowableSystemSweptSpherePrepare(S32 index, xSweptSphere& sws, F32 dt, xVec3& curPos, S32 npcThrow, S32 useOldBound)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 1271 : 1269, index != -1);
    if (index == -1) {
        return;
    }

    RunningThrow& thr = runningThrows[index];
    xASSERT_L(RT_FIRST_PLAYABLE ? 1278 : 1276, thr.object);

    if (thr.firstUpdate) {
        curPos = thr.startPosition;
        xSweptSpherePrepare(&sws, &curPos, &curPos, thr.radius, 1);
        return;
    }

    F32 locTime = thr.time;
    locTime += dt;
    if (locTime > THROW_MAX_TIME) {
        xSweptSpherePrepare(&sws, &xVec3::m_Null, &xVec3::m_Null, 0.0f, 1);
        return;
    }

    xVec3 currentPosition;
    xVec3SMul(&currentPosition, &thr.velocity, locTime);
    xVec3Add(&currentPosition, &currentPosition, &thr.startPosition);
    if (thr.dropped) {
        currentPosition.y -= FALLING_GRAVITY * locTime * locTime / 2.0f;
    }
    else if (locTime >= thr.property->maxThrowTime) {
        F32 fallTime = locTime - thr.property->maxThrowTime;
        currentPosition.y -= FALLING_GRAVITY * fallTime * fallTime / 2.0f;

        xVec3 velDirXZ = { thr.velocity.x, 0.0f, thr.velocity.z };
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1323 : 1321, !xfeq0( velDirXZ.length() ), "Why is this throw straight up?");
        F32 speedXZ = velDirXZ.normalize();
        F32 maxDecelTime = speedXZ / FALLING_DECELERATION_XZ;
        F32 decelTime = MIN(maxDecelTime, fallTime);
        currentPosition.AddScale(velDirXZ, -0.5f * FALLING_DECELERATION_XZ * decelTime * decelTime);
        if (fallTime > maxDecelTime) {
            F32 zeroVelocityTime = fallTime - maxDecelTime;
            currentPosition.AddScale(velDirXZ, -zeroVelocityTime * speedXZ);
        }
    }

    xVec3 posToBoundCenter = g_O3;
    if (!xfeq0(thr.rotationRate) && !npcThrow) {
        xMat3x3 rot;
        xMat3x3RotC(&rot, &thr.rotationAxis, thr.rotationRate * dt);

        const xVec3& position = thr.lastPosition;
        const xVec3& boundCenter = *xBoundCenter(&thr.object->bound);
        posToBoundCenter.Sub(boundCenter, position);

        xMat3x3RMulVec(&posToBoundCenter, &rot, &posToBoundCenter);

        currentPosition -= posToBoundCenter;

        xMat3x3Mul((xMat3x3*)thr.object->model->Mat, (xMat3x3*)thr.object->model->Mat, &rot);
    } else {
        const xVec3& position = thr.lastPosition;
        xVec3 boundCenter;
        if (useOldBound) {
            boundCenter = *xBoundCenter(((zNPC::zNPCCommon*)thr.object)->GetOldBound());
        } else {
            boundCenter = *xBoundCenter(&thr.object->bound);
        }
        posToBoundCenter.Sub(boundCenter, position);
        currentPosition -= posToBoundCenter;
    }

    xVec3 collStart, collEnd;
    xVec3Add(&collStart, &thr.lastPosition, &thr.collisionCenter);
    xVec3Add(&collStart, &collStart, &posToBoundCenter);
    xVec3Add(&collEnd, &currentPosition, &thr.collisionCenter);
    xVec3Add(&collEnd, &collEnd, &posToBoundCenter);

    xSweptSpherePrepare(&sws, &collStart, &collEnd, thr.radius, 1);

    curPos = currentPosition;
}
#endif

void zThrowableSystemUpdate(F32 dt)
{
    if (!runningThrows) {
        return;
    }
#if RAT || ROTU
    xSweptSphere sws;
#endif

    for (U32 i = 0; i < runningThrowsMaxCount; i++) {
        RunningThrow& thr = runningThrows[i];
        if (!thr.object) {
            continue;
        }

#if RAT || ROTU
        if (thr.firstUpdate) {
            thr.firstUpdate = false;
            continue;
        }

        if (thr.object->baseFlags & k_XBASE_IS_UPDATE_CULLED) {
            zEntEvent(thr.object, thr.object, eEventDestroy);
            DestroyThrow(thr);
            continue;
        }

        xVec3 currentPosition;
#if RT_FIRST_PLAYABLE
        xASSERT_FMT_L(1416, thr.object->baseType != eBaseTypeNPCEntity, "There is old IN2 NPC Code Ahead Fix Me!!");
#endif
#if RAT
        if (thr.object->baseType == eBaseTypeNPCEntity &&
#else
        if (thr.object->baseType == eBaseTypeNPC &&
#endif
            ((zNPC::zNPCCommon*)thr.object)->manager.getCurrentBehavior() == ((zNPC::zNPCCommon*)thr.object)->manager.getThrowBehavior()) {
            zThrowableSystemSweptSpherePrepare(i, sws, dt, currentPosition, TRUE, TRUE);
        } else {
            zThrowableSystemSweptSpherePrepare(i, sws, dt, currentPosition, FALSE, FALSE);
        }

        U32 effectFlags = throwEffectFlags[thr.upgradeLevel];
        if (effectFlags) {
            xVec3 dir;
            dir.Sub(sws.end, sws.start);
            F32 dist = dir.safe_normalize(xVec3::m_Null);
            if (dist > 0.0f) {
                if (effectFlags & 1) {
                    xVec3 start;
                    start.AddScale(sws.start, dir, -sws.radius);
                    EmitSparks(start, dir, dist, dt);
                }
                if (effectFlags & 2) {
                    z::smoke_trail::emit(thr.emitRemaining, sws.end, thr.velocity, dt, &smokeConfig);
                }
                if (thr.ribbon) {
                    xVec3 start;
                    start.AddScale(sws.start, dir, -sws.radius);
                    EmitRibbon(thr, sws.end, start);
                }
            }
        }
#endif

        thr.time += dt;
        if (thr.time > THROW_MAX_TIME) {
#if RAT || ROTU
            zEntEvent(thr.object, thr.object, eEventDestroy);
            DestroyThrow(thr);
#elif IN_JUL19
            DestroyThrow(thr);
#else
            DestroyThrow(thr, false);
#endif
            continue;
        }

#if !RAT && !ROTU
        xVec3 currentPosition;
        xVec3SMul(&currentPosition, &thr.velocity, thr.time);
        xVec3Add(&currentPosition, &currentPosition, &thr.startPosition);
        currentPosition.y -= thr.property->gravity * thr.time * thr.time / 2.0f;

        xVec3 posToBoundCenter = g_O3;
        if (!xfeq0(thr.rotationRate)) {
            xMat3x3 rot;
            xMat3x3RotC(&rot, &thr.rotationAxis, thr.rotationRate * dt);

            const xVec3& position = thr.lastPosition;
            const xVec3& boundCenter = *xBoundCenter(&thr.object->bound);
            posToBoundCenter = boundCenter - position;

            xMat3x3RMulVec(&posToBoundCenter, &rot, &posToBoundCenter);

            currentPosition -= posToBoundCenter;

            xMat3x3Mul((xMat3x3*)thr.object->model->Mat, (xMat3x3*)thr.object->model->Mat, &rot);
        }

        xVec3 collStart, collEnd;
        xVec3Add(&collStart, &thr.lastPosition, &thr.collisionCenter);
        xVec3Add(&collStart, &collStart, &posToBoundCenter);
        xVec3Add(&collEnd, &currentPosition, &thr.collisionCenter);
        xVec3Add(&collEnd, &collEnd, &posToBoundCenter);

        xSweptSphere sws(collStart, collEnd, thr.radius);
#endif

#if DEBUG || RELEASE
        if (sDrawThrowCollision) {
            xDrawSetColor(g_PINK);
            xDrawCapsule(&sws.start, &sws.end, sws.radius, 8);
        }
#endif

        S32 result;
#if RAT || ROTU
        U32 old_filter_flags = xClumpColl_SetFilterFlags(0, 0xc, 0xc);
        result = xSweptSphereToScene(&sws, globals.sceneCur, thr.object, k_XENT_COLLTYPE_PC, 0);
        if (sws.optr && xBaseIsEntity((xBase*)sws.optr) &&
            !xEntIsVisible((xEnt*)sws.optr) && !zDestructibleGetFromEntity((xEnt*)sws.optr)) {
            result = 0;
        }
        xClumpColl_RestoreFilterFlags(old_filter_flags);
#elif IN_JUL19
        result = xSweptSphereToScene(&sws, globals.sceneCur, thr.object, k_XENT_COLLTYPE_PC, 0);
#else
        if ((thr.property->flags & 0x4) || globals.sceneCur->sceneID == IDTAG('H','S','0','1')) {
            U32 old_filter_flags = xClumpColl_SetFilterFlags(0, 0xc, 0xc);
            result = xSweptSphereToScene(&sws, globals.sceneCur, thr.object, k_XENT_COLLTYPE_PC, 0);
            xClumpColl_RestoreFilterFlags(old_filter_flags);
        } else {
            result = xSweptSphereToScene(&sws, globals.sceneCur, thr.object, k_XENT_COLLTYPE_PC, 0);
        }
#endif

#if RAT
        result |= xSweptSphereToPlayer(&sws, globals.sceneCur, CURPLAYERS[0], k_XENT_COLLTYPE_PC,
                                       0);
#elif ROTU
        result |= xSweptSphereToPlayer(&sws, globals.sceneCur, CURPLAYERS.GetMrI(), k_XENT_COLLTYPE_PC, 0);
#else
        if (additionalCollisionHandler) {
            result |= (*additionalCollisionHandler)(sws);
        }
#endif
        if (result) {
            xSweptSphereGetResults(&sws);

            xSurface* ground = zSurfaceGetSurface(&sws);
            zSurfaceProps* prop = NULL;
            if (ground) {
                prop = (zSurfaceProps*)ground->moprops;
            }
            if (prop && prop->asset && prop->asset->swimmable_surface) {
#if !IN_JUL19
                thr.splashed = true;
                thr.splashLoc.y = sws.worldContact.y;
#endif
                if (thr.property->splashID != -1) {
#if IN_JUL19
                    zSplashEmit(thr.property->splashID, sws.worldSpaceContact);
#else
                    F32 dx = sws.worldContact.x - thr.splashLoc.x;
                    F32 dz = sws.worldContact.z - thr.splashLoc.z;
                    F32 xzdist2 = xsqr(dx) + xsqr(dz);
                    if (xzdist2 >= xsqr(SPLASH_MIN_DIST)) {
                        zSplashEmit(thr.property->splashID, sws.worldContact);
                        thr.splashLoc = sws.worldContact;
                    }
#endif
                }
            }
#if RAT || ROTU
            else if (zThrowableSystemHandleCollision(thr.property, thr.object, (xEnt*)sws.optr,
                                                     &sws.worldPos, &sws.worldContact, &thr.velocity, thr.upgradeLevel)) {
                DestroyThrow(thr);
                continue;
            }
#else
            else {
#if IN_JUL19
                U32 result = thr.property->collideCB(thr.object, (xEnt*)sws.optr, &sws.worldPos, &thr.velocity,
                                                     thr.property->collideCBData);
#else
                U32 result = thr.property->collideCB(thr.object, (xEnt*)sws.optr, &sws.worldContact, &thr.velocity,
                                                     thr.property->collideCBData);
#endif
                if (result & 1) {
                    if (sws.optr == lastTarget) {
                        stats::add("Throws Hit", 1.0f);
                    }
#if IN_JUL19
                    DestroyThrow(thr);
#else
                    DestroyThrow(thr, true);
#endif
                    continue;
                }
            }
#endif
        }

        thr.lastPosition = currentPosition;
        *(xVec3*)&thr.object->model->Mat->pos = currentPosition;

        if (thr.object->frame) {
            thr.object->frame->mat = *(xMat4x3*)thr.object->model->Mat;
        }

        thr.object->bupdate(thr.object, &thr.lastPosition);
        xModelEval(thr.object->model);
        RwMatrixUpdate(thr.object->model->Mat);
        if (thr.object->baseType == eBaseTypeStatic) {
            zEntSimpleObj_MoveUpdate((zEntSimpleObj*)thr.object);
        }
#if !IN_JUL19
        if (thr.splashed) {
            F32 ymin = thr.splashLoc.y - thr.radius;
            if (xEntGetCenter(thr.object)->y < ymin) {
#if RAT || ROTU
                zEntEvent(thr.object, thr.object, eEventDestroy);
                DestroyThrow(thr);
                continue;
#else
                DestroyThrow(thr, false);
#endif
            }
        }
#endif

#if DEBUG
        if (thr.DEBUG_curPoint < RunningThrow::DEBUG_MAX_POINTS)
            thr.DEBUG_points[thr.DEBUG_curPoint++] = *xBoundCenter(&thr.object->bound);
#endif
    }
}

#if RAT || ROTU
bool zThrowableSystemHandleCollision(const zThrowableProperty* property, xEnt* thrown, xEnt* hit, const xVec3* objectPos,
                                     const xVec3* point, const xVec3* velocity, zCommonPlayerUpgradeLevel upgradeLevel)
{
    F32 blastRadius;

    if (thrown->frame) {
        thrown->frame->mat.pos = *objectPos;
    }

    thrown->model->Mat->pos = *(const RwV3d*)objectPos;

    xEntEnable(thrown);
    U32 result = property->collideCB(blastRadius, thrown, hit, point, velocity,
                                     carryDamageMultipliers[upgradeLevel], carryRadiusMultipliers[upgradeLevel], property->collideCBData);

    if (result & 1) {
        U32 result = property->destroyCB(thrown, property->destroyCBData, true);

        if ((result & 1) && property->shrapnel) {
            property->shrapnel->initCB(property->shrapnel, thrown->model, NULL, NULL, NULL);
        }
        if (upgradeLevel == ezCommonPlayerUpgradeLevel_Level2 && blastRadius > 0.0f) {
            zFXShockwaveStart(&shockwaveConfig, *point, blastRadius);
        }
        return true;
    }

    return false;
}
#endif

namespace {

class TargetFind
{
public:
#if IN_JUL19
    TargetFind(const xEnt* thrown, const xEnt* currentTarget, zThrowableSystemTarget* targets, const xVec3* direction,
               S32 targetSize, S32* numFound, const ThrowableProperty* property);
#else
    TargetFind(const xEnt* thrown, const xEnt* currentTarget, zThrowableSystemTarget* targets, const xVec3* direction,
               S32 targetSize, S32* numFound, const zThrowableProperty* property);
#endif
#if RAT || ROTU
    bool AddPossibleTarget(const xEnt* ent, const xVec3* pos, U8 priority, F32 cosMaxAngle) const;
#else
    bool AddPossibleTarget(const xEnt* ent, const xVec3* pos, U8 priority, bool lobAtMe, F32 cosMaxAngle) const;
#endif

    bool operator()(xEnt& ent) const
    {
        if (*numFound >= targetSize) {
            return false;
        }

#if RAT || ROTU
        if ((!xEntIsVisible(&ent) && !zDestructibleGetFromEntity(&ent)) || !xEntIsEnabled(&ent) || &ent == thrown) {
#elif IN_JUL19
        if (!xEntIsVisible(&ent) || !xEntIsEnabled(&ent)) {
#else
        if (!xEntIsVisible(&ent) || !xEntIsEnabled(&ent) || &ent == thrown) {
#endif
            return true;
        }

        zDestructible* dest;
#if RAT
        if (ent.baseType != eBaseTypeNPCEntity || !((zNPC::zNPCCommon*)&ent)->CanBeTargeted()) {
#elif ROTU
        if (ent.baseType != eBaseTypeNPC || !((zNPC::zNPCCommon*)&ent)->CanBeTargeted()) {
#else
        if (ent.baseType != eBaseTypeNPC || ((zNPC::common*)&ent)->commonFlags.not_throw_target) {
#endif
            dest = zDestructibleGetFromEntity(&ent);
            if (!dest || dest->cur_hit_pts == dest->hit_pts) {
                return true;
            }
        }

        U8 priority;
#if RAT
        if (ent.baseType == eBaseTypeNPCEntity) {
#else
        if (ent.baseType == eBaseTypeNPC) {
#endif
#if RT_FIRST_PLAYABLE
            xASSERT_FMT(ent.baseType != eBaseTypeNPCEntity, "There is old IN2 NPC Code Ahead Fix Me!!");
#endif
#if RAT || ROTU
            priority = ((zNPC::zNPCCommon*)&ent)->get_target_priority();
#else
            priority = ((zNPC::common*)&ent)->get_target_priority();
#endif
        } else {
            xASSERT(dest);
            priority = dest->asset->target_priority;
        }

#if !IN_JUL19
        if (!priority) {
            return true;
        }
#endif

#if ROTU
        if (ent.baseType == eBaseTypeNPC && ((zNPC::zNPCCommon*)&ent)->GetNPCType() == eNPCType_RobotTank) {
            return AddPossibleTarget(&ent, ((zNPC::zNPCRobotTank*)&ent)->GetReticlePos(), priority, COS_THROW_TARGET_MAX_ANGLE);
        }
#endif
#if RAT || ROTU
        return AddPossibleTarget(&ent, xBoundCenter(&ent.bound), priority, COS_THROW_TARGET_MAX_ANGLE);
#elif IN_JUL19
        return AddPossibleTarget(&ent, xBoundCenter(&ent.bound), priority, false, 0.9396926f);
#else
        return AddPossibleTarget(&ent, xBoundCenter(&ent.bound), priority, false, COS_THROW_TARGET_MAX_ANGLE);
#endif
    }

private:
#if !IN_JUL19
    xVec3 boundCenter;
#endif
    const xEnt* thrown;
    const xEnt* currentTarget;
    zThrowableSystemTarget* targets;
    const xVec3* direction;
    S32 targetSize;
    S32* numFound;
#if IN_JUL19
    const ThrowableProperty* property;
#else
    const zThrowableProperty* property;
#endif
};

class zThrowableSortFunctor
{
public:
    S32 operator()(const void* e1, const void* e2) const
    {
        const zThrowableSystemTarget* target1 = (const zThrowableSystemTarget*)e1;
        const zThrowableSystemTarget* target2 = (const zThrowableSystemTarget*)e2;

        if (target1->priority == target2->priority) {
            if (target1->sortKey > target2->sortKey) {
                return 1;
            } else if (target1->sortKey == target2->sortKey) {
                return 0;
            }
            return -1;
        }

#if RAT
        return target1->priority < target2->priority ? 1 : -1;
#else
        return target1->priority > target2->priority ? -1 : 1;
#endif
    }
};

} // namespace

#if RAT || ROTU
S32 zThrowableSystemFindTargets(zPlayer* player, const xEnt* thrown, const xVec3* direction,
                                zThrowableSystemTarget* targets, const xEnt* currentTarget, S32 targetSize)
#else
S32 zThrowableSystemFindTargets(const xEnt* thrown, const xVec3* direction, zThrowableSystemTarget* targets,
                                const xEnt* currentTarget, S32 targetSize)
#endif
{
#if IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(thrown->asset->modelInfoID);
#else
    const zThrowableProperty* property = GetThrowableProperty(thrown->asset->modelInfoID);
#endif

    S32 numFound = 0;

    xSphere searchSphere;
#if RAT || ROTU
    searchSphere.r = property->maxThrowSpeed * property->maxThrowTime;
    xVec3SMul(&searchSphere.center, direction, searchSphere.r);
    xVec3AddTo(&searchSphere.center, &player->frame->mat.pos);
#else
    searchSphere.r = GetMaxThrowDistance(property->velocity, property->gravity);
    xVec3SMul(&searchSphere.center, direction, searchSphere.r);
    xVec3AddTo(&searchSphere.center, &ZPLAYER->frame->mat.pos);
#endif

    TargetFind findCB(thrown, currentTarget, targets, direction, targetSize, &numFound, property);

    S32 i;
#if !IN_JUL19
    for (i = 0; i < addedTargetsCount; i++) {
#if RAT || ROTU
        findCB.AddPossibleTarget(NULL, addedTargets[i].target, addedTargets[i].priority, COS_THROW_TARGET_MAX_ANGLE);
#else
        findCB.AddPossibleTarget(NULL, addedTargets[i].target, addedTargets[i].priority, addedTargets[i].lobAtMe,
                                 COS_THROW_TARGET_MAX_ANGLE);
#endif
    }
#endif

    xBound bound;
    xBoundFromSphere(bound, searchSphere);
    xGridCheckBound(colls_grid, bound, bound.qcd, findCB);
    xGridCheckBound(colls_oso_grid, bound, bound.qcd, findCB);
    xGridCheckBound(npcs_grid, bound, bound.qcd, findCB);

#if IN_JUL19
    for (i = 0; i < addedTargetsCount; i++) {
        findCB.AddPossibleTarget(NULL, addedTargets[i].target, addedTargets[i].priority, addedTargets[i].lobAtMe,
                                 0.9396926f);
    }
#endif

    zThrowableSortFunctor functor;
    quicksort(targets, numFound, sizeof(zThrowableSystemTarget), functor);

#if DEBUG || RELEASE
    xDrawText(*targets[0].target, "%f", targets[0].sortKey);
#endif

    return numFound;
}

namespace {

#if RAT || ROTU
bool TargetFind::AddPossibleTarget(const xEnt* ent, const xVec3* pos, U8 priority, F32 cosMaxAngle) const
#else
bool TargetFind::AddPossibleTarget(const xEnt* ent, const xVec3* pos, U8 priority, bool lobAtMe, F32 cosMaxAngle) const
#endif
{
    F32 lengthToTarget, cosAngle;
#if RAT || ROTU
    if (!CanHit(boundCenter, *pos, *direction, property->maxThrowSpeed * property->maxThrowTime,
                cosMaxAngle, &lengthToTarget, &cosAngle)) {
#elif IN_JUL19
    if (!CanHit(*xBoundCenter(&thrown->bound), *pos, *direction, property->velocity, property->gravity, cosMaxAngle,
                lobAtMe, &lengthToTarget, &cosAngle)) {
#else
    F32 velocity = property->velocity;
    hack_throw_target(ent, velocity);

    if (!CanHit(boundCenter, *pos, *direction, velocity, property->gravity, cosMaxAngle, lobAtMe, &lengthToTarget,
                &cosAngle)) {
#endif
        return true;
    }

    xASSERT(*numFound < targetSize);
    targets[*numFound].target = pos;
    targets[*numFound].ent = ent;
#if RAT || ROTU
    targets[*numFound].sortKey = 1.0f - cosAngle;
#else
    targets[*numFound].sortKey = lengthToTarget * (2.0f - cosAngle);
#endif
    targets[*numFound].priority = priority;
#if !RAT && !ROTU
    targets[*numFound].lobAtMe = lobAtMe;
#endif
    return ++*numFound < targetSize;
}

#if IN_JUL19
TargetFind::TargetFind(const xEnt* thrown, const xEnt* currentTarget, zThrowableSystemTarget* targets,
                       const xVec3* direction, S32 targetSize, S32* numFound, const ThrowableProperty* property)
#else
TargetFind::TargetFind(const xEnt* thrown, const xEnt* currentTarget, zThrowableSystemTarget* targets,
                       const xVec3* direction, S32 targetSize, S32* numFound, const zThrowableProperty* property)
#endif
    : thrown(thrown), currentTarget(currentTarget), targets(targets), direction(direction), targetSize(targetSize),
      numFound(numFound), property(property)
{
#if !IN_JUL19
    xVec3Copy(&boundCenter, xBoundCenter(&thrown->bound));
#endif
}

#if !RAT && !ROTU
} // namespace
#endif

#if !IN_JUL19
#if RAT || ROTU
U32 zThrowableSystemGeneralCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, F32 damageMultiplier, F32 radiusMultiplier, void* userData, F32, S32 defaultDamage)
#else
inline U32 zThrowableSystemGeneralCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                            void* userData, F32, S32 defaultDamage)
#endif
{
    S32 damage = defaultDamage;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }
#if RAT || ROTU
    damage = damage * damageMultiplier;
#endif
    xVec3 knockback;
    xVec3SMul(&knockback, velocity, 0.25f);
    knockback.y = 0.0f;

#if RAT || ROTU
    zHitTarget hitTarget = (zHitTarget)zCombatGetHitTarget(thrown, hit);

#if RAT
    if (hit && hit->baseType == eBaseTypeNPCEntity) {
#else
    if (hit && hit->baseType == eBaseTypeNPC) {
#endif
#if RT_FIRST_PLAYABLE
        xASSERT_FMT_L(1744, hit->baseType != eBaseTypeNPCEntity, "There is old IN2 NPC Code Ahead Fix Me!!");
#endif
        zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)hit;
        npc->AboutToBeHitBy(thrown);
    }

    if (row && !xfeq0(row->damageRadius)) {
        blastRadius = row->damageRadius * radiusMultiplier;
#if RAT
        sphere_damage(CURPLAYERS[0], *pos, blastRadius, 0, damage, knockback.length(), 0.0f, zHS_THROW, hitTarget);
#else
        sphere_damage(CURPLAYERS.GetMrI(), *pos, blastRadius, 0, damage, knockback.length(), 0.0f, zHS_THROW, hitTarget);
#endif
    } else if (hit) {
        blastRadius = 0.0f;
#if RAT
        zCombatDamage(hit, zCombatDamageInfo(CURPLAYERS[0], damage, zHS_THROW, hitTarget, knockback, *pos, xVec3::m_Null));
#else
        zCombatDamage(hit, zCombatDamageInfo(CURPLAYERS.GetMrI(), damage, zHS_THROW, hitTarget, knockback, *pos, xVec3::m_Null));
#endif
    }
#if RAT
    if (hit && hit->baseType == eBaseTypeNPCEntity) {
#else
    if (hit && hit->baseType == eBaseTypeNPC) {
#endif
#if RT_FIRST_PLAYABLE
        xASSERT_FMT_L(1759, hit->baseType != eBaseTypeNPCEntity, "There is old IN2 NPC Code Ahead Fix Me!!");
#endif
        zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)hit;
        return npc->destroy_throwable((zThrowableSize)row->type) ? 1 : 4;
    }
#else
    if (row && !xfeq0(row->damageRadius)) {
        sphere_damage(thrown, *pos, row->damageRadius, 0, damage, knockback.length(), 0.0f);
    } else if (hit) {
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }
#endif

    return 1;
}
#endif

#if RAT || ROTU
} // namespace

U32 zThrowableSystemSmallCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                   F32 damageMultiplier, F32 radiusMultiplier, void* userData)
#else
U32 zThrowableSystemSmallCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData)
#endif
{
#if RAT || ROTU
    return zThrowableSystemGeneralCollideCB(blastRadius, thrown, hit, pos, velocity, damageMultiplier, radiusMultiplier, userData, 0.3f, 25);
#elif IN_JUL19
    S32 damage = 10;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.25f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.25f, 10);
#endif
}
#if RAT || ROTU
U32 zThrowableSystemMediumCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                    F32 damageMultiplier, F32 radiusMultiplier, void* userData)
#else
U32 zThrowableSystemMediumCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData)
#endif
{
#if RAT || ROTU
    return zThrowableSystemGeneralCollideCB(blastRadius, thrown, hit, pos, velocity, damageMultiplier, radiusMultiplier, userData, 0.3f, 25);
#elif IN_JUL19
    S32 damage = 25;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.3f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.3f, 25);
#endif
}
#if RAT || ROTU
U32 zThrowableSystemLargeCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                   F32 damageMultiplier, F32 radiusMultiplier, void* userData)
#else
U32 zThrowableSystemLargeCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData)
#endif
{
#if RAT || ROTU
    return zThrowableSystemGeneralCollideCB(blastRadius, thrown, hit, pos, velocity, damageMultiplier, radiusMultiplier, userData, 0.3f, 25);
#elif IN_JUL19
    S32 damage = 50;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.5f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.5f, 50);
#endif
}

#if !RAT && !ROTU
U32 zThrowableSystemBotCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData)
{
#if IN_JUL19
    S32 damage = 25;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.4f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.4f, 25);
#endif
}

U32 zThrowableSystemLongmediumCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                        void* userData)
{
#if IN_JUL19
    S32 damage = 25;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.3f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.3f, 25);
#endif
}
#endif

#if IN_JUL19
U32 zThrowableSystemDefaultDestroyCB(xEnt* ent, void*)
#else
U32 zThrowableSystemDefaultDestroyCB(xEnt* ent, void*, bool)
#endif
{
#if RAT || ROTU
    xBaseEnable(ent);

    if ((ent->baseType == eBaseTypeStatic || ent->baseType == eBaseTypeRubbleChunk) && ((zEntSimpleObj*)ent)->destructible) {
#else
    if (ent->baseType == eBaseTypeStatic && ((zEntSimpleObj*)ent)->destructible) {
#endif
        F32 params[4] = { 10000000.0f };

#if RAT || ROTU
        S32 runningThrowIndex = zThrowableSystemFindRunningThrow(ent);
        if (runningThrowIndex != -1) {
            DestroyThrow(runningThrows[runningThrowIndex]);
        }
#endif
        zEntEvent(ent, eEventHit, params);

        return 0;
    } else if (ent->baseType == eBaseTypeBoulder) {
        zEntEvent(ent, eEventKill);
        return 1;
    }

    ent->chkby &= (U8)~(k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC);
    xEntHide(ent);

    if (ent->driver) {
        ent->driver->driving_count--;
        ent->driver = NULL;
    }

    zGridUpdateEnt(ent);
    return 1;
}
