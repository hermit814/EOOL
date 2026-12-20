#include "xCommon.h"
#include "zCommonPlayer.h"

#include "zAnimCache.h"
#include "zBase.h"
#include "zCam.h"
#include "zCheat.h"
#include "zCombat.h"
#include "zCombatSystem.h"
#include "zConversation.h"
#include "zEconomics.h"
#include "zEGenerator.h"
#include "zEntButton.h"
#include "zEvent.h"
#include "zFXLightDust.h"
#include "zGoo.h"
#include "zHashes.h"
#if RAT
#include "zINPC.h"
#endif
#include "zNPCCommon.h"
#include "zOneLinerSystem.h"
#include "zPad.h"
#include "zPickup.h"
#if RAT
#include "zRemyPlayerActions.h"
#endif
#include "zRocket.h"
#include "zRubbleGenerator.h"
#include "zScene.h"
#include "zSurface.h"
#include "zSurfAsset.h"
#include "iAnim.h"
#include "xCM.h"
#include "xCollideSweptSphere.h"
#include "xDebugTweak.h"
#include "xDecal.h"
#include "xDraw.h"
#include "xEntBoulder.h"
#include "xFile.h"
#include "xHud.h"
#include "xLight.h"
#include "xMath.h"
#include "xMovePoint.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xSerializer.h"
#include "xSndMgr.h"
#include "xSpline.h"
#include "xSurface.h"
#if RAT
#include "zCarryableObject.h"
#include "zCommonPlayerActions.h"
#include "zCommonPlayerContextActions.h"
#include "zNPCGate.h"
#include "zSpringboard.h"
#else
#include "zInteraction.h"
#endif
#if INCREDIBLES
#include "zCamPlayer.h"
#include "zCombo.h"
#include "zGrid.h"
#include "zHudIncredimeter.h"
#include "zMain.h"
#include "zNPCBossOmnidroid.h"
#include "zNPCBossOmnidroid10.h"
#include "zNPCBotLeap.h"
#include "zOtherAsset.h"
#if IN_JUL19
#include "zReticle.h"
#endif
#include "zThrowableSystem.h"
#if IN_JUL19
#include "zTransient.h"
#endif
#include "zTurret.h"
#include "zUIIncredibles.h"
#if IN_JUL19
#include "iAnimSKB.h"
#endif
#include "xEvent.h"
#include "xOneLinerManager.h"
#include "xSpacePartitionTree.h"
#include "xTRC.h"
#include "xutil.h"
#endif
#if ROTU
#include "zEntTrigger.h"
#include "zGame.h"
#include "zHudExperiencePointMeter.h"
#include "zHudHealthMeter.h"
#include "zMrIncrediblePlayerActions.h"
#include "zSparkEmitter.h"
#include "zSplash.h"
#endif

#include "decomp.h"

#include <stdio.h>
#include <string.h>

struct zCommonPlayer::StepFX::zDecalEmitterWithID
{
    U32 textureID;
    xDecal::emit_context ec;

    void Set(const zFootstepsData& foot);
};

class zCommonPlayer::StepFX::zDecalEmitterList
{
    static const U32 NUM_FOOTSTEP_EMITTERS = 3;

    zDecalEmitterWithID decal_emitters[NUM_FOOTSTEP_EMITTERS];
    U32 currentIndex;
    xResponseCurve curve;

public:
    zDecalEmitterWithID* Get(const zFootstepsData& foot);
    void Init();
};

#if DEBUG || RELEASE
bool DRAW_ATTACK_AIM;
bool DRAW_CLIMAX_POS;
#endif
static xTWEAKABLE bool DRAW_ANIM_PHYSICS = false;
F32 CENTER_OF_MASS_HEIGHT = 1.0f;

namespace {
#if INCREDIBLES
struct RumbleParams
{
    U32 effectID;
    S32 startDamage;
};

const RumbleParams damageRumbleParameters[] = {
    { HASH_LIGHT_PLAYER_DAMAGE, 5 },
    { HASH_MEDIUM_PLAYER_DAMAGE, 10 },
    { HASH_HEAVY_PLAYER_DAMAGE, 15 },
};
const RumbleParams attackRumbleParameters[] = {
    { HASH_LIGHT_PLAYER_ATTACK, 10 },
    { HASH_MEDIUM_PLAYER_ATTACK, 20 },
    { HASH_HEAVY_PLAYER_ATTACK, 30 },
};
#endif

// UNUSED (reconstruction)
const char* INPUT_NAMES[] = { "NONE", "T1", "T2", "T3", "T4", "R1", "R2", "R3", "R4", "END" };

#if INCREDIBLES
xTWEAKABLE S16 INSTANT_KILL_DAMAGE = 1000;
#else
xTWEAKABLE S16 INSTANT_KILL_DAMAGE = 10000;
#endif
xTWEAKABLE bool NO_HIT_POINT_DAMAGE = true;
xTWEAKABLE F32 SPEED_INCREASE_MULTIPLIER = 1.5f;
xTWEAKABLE F32 Y_SPEED_NPC_KNOCK_BACK = 5.0f;
xTWEAKABLE F32 BOULDER_FORCE_MAX = 5.0f;
xTWEAKABLE F32 LEAN_MIN_ANGLE = M_PI * 5.0f / 180.0f;
xTWEAKABLE F32 LEAN_MAX_ANGLE = M_PI * 40.0f / 180.0f;
#if ROTU
xTWEAKABLE F32 LEAN_SMOOTH_CONSTANT = 5.0f;
#else
xTWEAKABLE F32 LEAN_SMOOTH_CONSTANT = 20.0f;
#endif
xTWEAKABLE F32 LEAN_SMOOTH_MINRATE = 1.0f;
xTWEAKABLE F32 LEAN_MOVE_MAXDEFLECT = 0.5f;
xTWEAKABLE F32 THROW_TURN_SPEED = 15.0f;
xTWEAKABLE F32 sAutoMoveMaxParam = 4.0f;
xTWEAKABLE F32 DEFAULT_BLEND_TIME = 0.05f;
xTWEAKABLE F32 MIN_MOVEMENT_ANGLE = M_PI * 60.0f / 180.0f;
xTWEAKABLE F32 MIN_ANIMATE_MOVEMENT_ANGLE = M_PI * 5.0f / 180.0f;
xTWEAKABLE F32 MAX_TURN_INPLACE_TIME = 0.3f;
xTWEAKABLE F32 KNOCKBACK_HORIZ = 10.0f;
xTWEAKABLE F32 KNOCKBACK_VERT = 7.0f;
xTWEAKABLE S32 MAX_JUGGLE_COUNT = 2;
xTWEAKABLE F32 RESPAWN_INVINCIBILITY_TIME = 1.5f;
xTWEAKABLE S32 LOW_HEALTH_THRESHOLD = 15;
xTWEAKABLE F32 SLIDE_AIR_FADE_TIME = 2.15f;
xTWEAKABLE F32 SLIDE_GROUND_FADE_TIME = 0.4f;
xTWEAKABLE F32 MAX_VEL_DOT_NORM = 0.965926f; // 0.965926f = cos(15 degrees)
xTWEAKABLE S32 sAimNumRows = 30;
xTWEAKABLE S32 sAimHalfNumCols = 30;
xTWEAKABLE F32 sAimAtDist = 3.0f;
xTWEAKABLE F32 sAimRightDist = 1.5f;
xTWEAKABLE F32 sAimMinDot = 0.75f;
xTWEAKABLE F32 sAimExtraVel = 5.0f;
#if DEBUG || RELEASE
bool drawLedgeTests;
bool drawLedgeGroundRays;
bool drawLedgeLand;
#endif
xTWEAKABLE F32 LEDGE_TURN_SPEED = 10.0f;
#if RAT
xTWEAKABLE F32 LEDGE_GRAB_OFFSET_UP = 1.589f;
#else
xTWEAKABLE F32 LEDGE_GRAB_OFFSET_UP = 2.61f;
#endif
xTWEAKABLE F32 LEDGE_GRAB_OFFSET_AT = 0.22f;
#if RAT
xTWEAKABLE F32 LEDGE_MOVE_SPEED = 10.0f;
xTWEAKABLE F32 LEDGE_BOXWIDTH = 0.7f;
xTWEAKABLE F32 LEDGE_BOXHEIGHT = 0.5f;
#else
xTWEAKABLE F32 LEDGE_MOVE_SPEED = 2.0f;
xTWEAKABLE F32 LEDGE_BOXWIDTH = 0.6f;
xTWEAKABLE F32 LEDGE_BOXHEIGHT = 0.3f;
#endif
xTWEAKABLE F32 LEDGE_MIN_COSANGLE = 0.86f;
xTWEAKABLE F32 LEDGE_GRAB_HEIGHT = 0.5f;
xTWEAKABLE F32 LEDGE_GROUNDRAY_AT = -0.5f;
xTWEAKABLE F32 LEDGE_GROUNDRAY_LENGTH = 3.0f;
xTWEAKABLE F32 LEDGE_HAND_BOX_AT = -0.02f;
xTWEAKABLE F32 LEDGE_HAND_BOX_RIGHT = 0.56f;
xTWEAKABLE F32 LEDGE_HAND_BOX_UP = 0.02f;
xTWEAKABLE F32 LEDGE_HAND_BOX_WIDTH = 0.3f;
xTWEAKABLE F32 NPC_PERCENTAGE_DPOS = 0.5f;
xTWEAKABLE F32 FADE_IN_TIME = 1.0f;
xTWEAKABLE F32 DAMAGE_BOUNCE_SPEED_XZ = 10.0f;
#if RAT
xTWEAKABLE F32 JAW_TRANSLATION_FAR = 0.2f;
#else
xTWEAKABLE F32 JAW_TRANSLATION_FAR = 0.1f;
#endif
xTWEAKABLE F32 JAW_TRANSLATION_NEAR = 0.05f;
xTWEAKABLE F32 JAW_CAMERA_DIST_NEAR = 4.0f;
xTWEAKABLE F32 JAW_CAMERA_DIST_FAR = 10.0f;
xTWEAKABLE F32 JAW_ROTATION_MAX = M_PI * 90.0f / 180.0f;
xTWEAKABLE S16 HIT_POINT_LEVEL[5] = { 100, 150, 200, 0, 0 };
xTWEAKABLE F32 CARRY_SPHERE_CORRECTION = 0.3f;
#if RAT
xTWEAKABLE bool drawPickup = false;
#endif
zFX::light_dust::config grab_dust_config;

#if RAT
bool StillCarried(xEnt* ent)
{
    switch (ent->baseType) {
    case eBaseTypeNPC:
        return ((zNPC::zNPCCommon*)ent)->carried();
    }
    return true;
}

// UNUSED (reconstruction)
void SetUpGrabDust()
{
    grab_dust_config = zFX::light_dust::default_config;
    grab_dust_config.b = 105;
    grab_dust_config.g = 105;
    grab_dust_config.glow = 0.4f;
    grab_dust_config.gravity = 7.0f;
    grab_dust_config.max_rot = 2.0f;
    grab_dust_config.max_size = 0.35f;
    grab_dust_config.min_life = 0.6f;
    grab_dust_config.min_rot = -2.0f;
    grab_dust_config.r = 105;
    grab_dust_config.size_delta = 0.4f;
    grab_dust_config.slow = 15.0f;
    grab_dust_config.velocity_min = 6.0f;
    grab_dust_config.velocity_max = 6.0f;
    grab_dust_config.emit_rate = 100.0f;
}
#endif

struct MoveParamSingleSpeed
{
    F32 stickMagMin;
    F32 stickMagMax;
    F32 moveSpeedMax;

#if DEBUG || RELEASE
    void AddTweaks(const char* name)
    {
        char prefix[256];
        sprintf(prefix, "Player|Move Speeds|%s|", name);
        xAUTOTWEAK_VAR(prefix, stickMagMin, 0.0f, 1.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, stickMagMax, 0.0f, 1.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, moveSpeedMax, 0.0f, 100.0f, NULL, NULL, 0, true);
    }
#endif
};

xTWEAKABLE MoveParamSingleSpeed CARRY_RUN_MOVE_PARAMS = { 0.1f, 1.0f, 1.0f };
xTWEAKABLE F32 FAST_RUN_TURN_FACTOR = 1.0f;
xTWEAKABLE F32 MIN_WALK_ANALOGMAG = 0.76f;
bool WALK_USE_MINSPEED;
xTWEAKABLE F32 GLIDE_DAMP_FACTOR = 0.45f;
#if DEBUG || RELEASE
S32 DM_COMBO = -1;
S32 DM_PLAYERANIM = -1;
S32 DM_DAMAGE = -1;

#if RAT || ROTU
void zCommonPlayerDamageDebug()
{
    xprintf("\npress X to cause damage.\n");
    xprintf("press Y to kill player.\n");

    if (zPad::GetDebugPad()->Pressed(k_XPAD_D)) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Damage(zCombatDamageInfo(NULL, 10, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
    }

    if (zPad::GetDebugPad()->Pressed(k_XPAD_C)) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Damage(zCombatDamageInfo(NULL, 100000, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
    }
}
#endif

bool drawPlayerBounds;
#endif

#if RAT
// UNUSED (reconstruction)
void ApplyRotation(xEntFrame* frame)
{
    xMat3x3 rot, temp;

    xMat3x3Rot(&rot, &frame->drot.axis, frame->drot.angle);
    xMat3x3Mul(&temp, &frame->mat, &rot);
    xMat3x3Copy(&frame->mat, &temp);
}
#endif

xTWEAKABLE F32 LEVITATE_RATE = 1.56f;
xTWEAKABLE F32 SOME_MOVE_CONSTANT = 7.0f;

struct zDamageResponse
{
    F32 impulse_power;
    xVec3 impulse_dir;
};

zDamageResponse damageResponseMelee = { 20.0f, { 0.0f, 1.0f, 0.0f } };
zDamageResponse damageResponseEnergy = { 10.0f, { 0.0f, 1.0f, 0.0f } };
zDamageResponse damageResponseFire = { 20.0f, { 0.0f, 1.0f, 0.0f } };
#if INCREDIBLES
zDamageResponse damageResponseSurface = { 25.0f, { 0.0f, 1.0f, 0.0f } };
#endif

#if ROTU
bool walkOnEnabled = true;
zSparkEmitterAsset sparkEmitter;
#endif

#if INCREDIBLES
xRumble::effect** SetupRumbleEffects(const RumbleParams* params, S32 count)
{
    xRumble::effect** effects = (xRumble::effect**)xMEMALLOC(count * sizeof(xRumble::effect*), 0, eMemMgrTag_Player, 0);
    for (S32 i = 0; i < count; i++) {
        effects[i] = (xRumble::effect*)zSceneFindObject(params[i].effectID);
    }
    return effects;
}

#if IN_JUL19
class BoundHitsObject
{
    const xSphere* sphere;
    bool* done;

public:
    BoundHitsObject(const xSphere* _sphere, bool* _done) : sphere(_sphere), done(_done) {}

    bool operator()(xEnt& ent) const
    {
        if (ent.baseType != eBaseTypePlayer && (ent.chkby & k_XENT_COLLTYPE_PC)) {
            xCollis collis;
            collis.flags = 0;
            xSphereHitsBound(sphere, &ent.bound, &collis);
            if (collis.flags & k_HIT_IT) {
                *done = true;
                return false;
            }
        }

        return true;
    }
};

bool SphereCollideCheck(const xSphere* sphere)
{
    xCollis collis;
    collis.flags = 0;
    xSphereHitsEnv(sphere, globals.sceneCur->env, &collis);
    if (collis.flags & k_HIT_IT) {
        return true;
    }

    xBound tempBound;
    tempBound.type = k_XBOUNDTYPE_SPHERE;
    xQuickCullForSphere(&tempBound.qcd, sphere);
    tempBound.sph = *sphere;

    bool hitIt = false;
    BoundHitsObject callback(sphere, &hitIt);
    xGridCheckBound(npcs_grid, tempBound, tempBound.qcd, callback);
    if (!hitIt) {
        xGridCheckBound(colls_grid, tempBound, tempBound.qcd, callback);
    }
    if (!hitIt) {
        xGridCheckBound(colls_oso_grid, tempBound, tempBound.qcd, callback);
    }

    return hitIt;
}
#endif

bool lowHealth(void* context, zHud::TextureFlasher* pFlasher)
{
    zCommonPlayer* pPlayer = (zCommonPlayer*)context;
    F32 healthFraction = (F32)pPlayer->GetCurrentHitPoints() / pPlayer->GetMaximumHitPoints();
    if (healthFraction <= 0.3f) {
        pFlasher->setFlashingParams(0.9f - 0.89f * ((0.3f - healthFraction) / 0.3f), 0.1f);
        return true;
    }
    return false;
}

DECOMP_FORCEBLOCK((zCommonPlayer* pPlayer) {
    (F32)pPlayer->GetCurrentIncrediPower() / pPlayer->GetMaximumIncrediPower();
})
#endif

S32 envCollisionCB(xEnt* ent, xSweptSphere* sphere, xEnv* env)
{
    zCommonPlayer* player = (zCommonPlayer*)ent;
    return player->EnvCollision(sphere, env);
}

void angleRadToDeg(const tweak_info&, void* value)
{
    F32* v = (F32*)value;
    *v *= 180.0f / M_PI;
}

void angleDegToRad(const tweak_info&, void* value)
{
    F32* v = (F32*)value;
    *v /= 180.0f / M_PI;
}

#if RAT || ROTU
inline S32 GetSurfaceDamage(xSurface* surface, zHitSource& source)
{
    if (surface && surface->moprops) {
        zSurfAssetIN* surface_asset = ((zSurfaceProps*)surface->moprops)->asset;
        if (surface_asset && surface_asset->damage_amount > 0) {
            source = surface_asset->damage_type;
            return surface_asset->damage_amount;
        }
    }
    return 0;
}

inline bool SurfDamageCheckSurface(zCommonPlayer* player, xSurface* surface, S32& max_damage, zHitSource& max_damage_type)
{
    zHitSource source;
    S32 damage = GetSurfaceDamage(surface, source);

    if (damage > max_damage) {
        max_damage = damage;
        max_damage_type = source;
        return true;
    }

    if (player->IsSwimming() == true && zSurfaceOutOfBounds(*surface) == true) {
        max_damage = INSTANT_KILL_DAMAGE;
        max_damage_type = zHS_GENERAL;
        return true;
    }

    return false;
}
#endif

#if ROTU
#define NUM_FRUSTUM_PLANES 5 // GUESSED NAME

F32 GetApproxNavMeshDist(const zMeshPosition& from, const zMeshPosition& to)
{
    F32 dist = 0.0f;
    zMeshPosition current(from);

    while (true) {
        zMeshPosition next;
        if (current.InSameTriangle(to)) {
            return dist + current.GetPoint().Distance(to.GetPoint());
        }

        xVec3 portal[2];
        S32 side = current.GetPortal(to, portal, 0.0f);
        if (side == -1) {
            return HUGE;
        }

        xVec3 oldPos = current.GetPoint();
        xVec3 portalCenter;
        portalCenter.Add(portal[0], portal[1]);
        portalCenter.Scale(0.5f);
        current.AdvanceThroughPortal(side, portalCenter);
        current.CorrectHeight();
        dist += oldPos.Distance(current.GetPoint());
    }
}

bool InBetweenPlanes(const xVec3& pos, const xPlane& plane1, const xPlane& plane2)
{
    return plane1.Dist(pos) < 0.0f && plane2.Dist(pos) < 0.0f;
}

S32 CheckCollisionWithFrustumPlanes(xVec3& result, const zMeshPosition& meshPos, const xVec3& dest, xPlane* planes, F32 radius)
{
    const xVec3& start = meshPos.GetPoint();
    F32 bestT = HUGE;
    xVec3 delta;
    xVec3Sub(delta, dest, start);
    S32 bestPlane = NUM_FRUSTUM_PLANES;

    for (S32 i = 0; i < NUM_FRUSTUM_PLANES; i++) {
        xVec3 hit;
        xVec3 normal = planes[i].norm;
        F32 d = planes[i].d;
        F32 denom = normal.dot(delta);
        if (denom < 0.0f) {
            F32 t = (d - normal.dot(start)) / denom;
            if (t >= 0.0f && t <= 1.0f && t <= bestT) {
                hit.AddScale(start, delta, t);

                xCamGroup* cam = globals.cam;
                xVec3 camToHit;
                xVec3Sub(camToHit, hit, cam->mat.pos);
                if (cam->mat.at.dot(camToHit) > 0.0f) {
                    bool inside;
                    if (i == 4) {
                        inside = InBetweenPlanes(hit, planes[2], planes[3]) && InBetweenPlanes(hit, planes[1], planes[0]);
                    } else {
                        inside = planes[4].Dist(hit) < 0.0f;
                        if (inside) {
                            if (i == 0 || i == 1) {
                                inside = InBetweenPlanes(hit, planes[2], planes[3]);
                            } else {
                                inside = InBetweenPlanes(hit, planes[1], planes[0]);
                            }
                        }
                    }

                    if (inside && !zSpecialTriggersTree::IntersectingSphere(hit, radius, eJumpVolume | eNoEnterVolume, ePlayerJumpVolume)) {
                        bestT = t;
                        result = hit;
                        bestPlane = i;
                    }
                }
            }
        }
    }

    return bestPlane;
}

void SetupFrustumPlanes(xPlane* planes, F32 dist)
{
    RwCamera* camera = xglobals->screen->icam;
    xMat4x3* mat = (xMat4x3*)&RwCameraGetFrame(camera)->modelling;
    RwFrustumPlane* frustum = camera->frustumPlanes;

    (RwV3d&)planes[0].norm = frustum[3].plane.normal;
    planes[0].d = frustum[3].plane.distance;

    xVec3 point;
    point.AddScale(mat->pos, mat->at, dist);
    planes[4].Init((xVec3&)frustum[0].plane.normal, point);

    point.AddScale(mat->pos, mat->right, -0.5f);
    planes[2].Init((xVec3&)frustum[2].plane.normal, point);

    point.AddScale(mat->pos, mat->right, 0.5f);
    planes[3].Init((xVec3&)frustum[4].plane.normal, point);

    point.AddScale(mat->pos, mat->up, -1.8f);
    planes[1].Init((xVec3&)frustum[5].plane.normal, point);
}

S32 FindFrustumCollision(zMeshPosition& meshPos, const zMeshPosition& dest, F32 radius, F32 dist)
{
    xPlane planes[NUM_FRUSTUM_PLANES];
    SetupFrustumPlanes(planes, dist);

    F32 travelled = 0.0f;
    while (true) {
        zMeshPosition next;
        if (meshPos.InSameTriangle(dest)) {
            next = dest;
        } else {
            xVec3 portal[2];
            S32 side = meshPos.GetPortal(dest, portal, 0.0f);
            if (side == -1) {
                return NUM_FRUSTUM_PLANES;
            }

            xVec3 portalCenter;
            portalCenter.Add(portal[0], portal[1]);
            portalCenter.Scale(0.5f);
            next = meshPos;
            next.AdvanceThroughPortal(side, portalCenter);
            next.CorrectHeight();
            travelled += meshPos.GetPoint().Distance(next.GetPoint());
            if (travelled > 40.0f) {
                return NUM_FRUSTUM_PLANES;
            }
        }

        xVec3 hit;
        S32 plane = CheckCollisionWithFrustumPlanes(hit, next, meshPos.GetPoint(), planes, radius);
        if (plane != NUM_FRUSTUM_PLANES) {
            meshPos.SetPoint(hit);
            return plane;
        }

        if (meshPos.InSameTriangle(dest)) {
            return NUM_FRUSTUM_PLANES;
        }

        meshPos = next;
    }
}

bool FindGroundPoint(xVec3& result, const xVec3& pos, const xEnt* ent, F32 radius)
{
    xSweptSphere sws;
    xVec3 start = pos;
    start.y += 3.0f + radius;
    xVec3 dir = { 0.0f, -1.0f, 0.0f };
    F32 toleranceHigh = 6.0f + (pos.y + radius);
    F32 toleranceLow;

    zEntTrigger* trigger = zSpecialTriggersTree::IntersectingSphere(start, radius, eHeightVolume, ePlayerJumpVolume);
    if (trigger) {
        zSpecialTriggersTree::GetTolerance(trigger, toleranceLow, toleranceHigh);
    }

    for (S32 i = 0; i < 3; i++) {
        if (start.y > toleranceHigh) {
            start.y = toleranceHigh;
        }

        xSweptSpherePrepare(sws, start, dir, 5.0f, radius, 0);
        if (xSweptSphereToScene(&sws, globals.sceneCur, ent, k_XENT_COLLTYPE_PC, 0)) {
            xSweptSphereGetResults(&sws);
            if (xfeq0(sws.curdist)) {
                if (start.y >= toleranceHigh) {
                    return false;
                }

                start.y += 5.0f;
            } else {
                if (sws.optr && zGooIs((xEnt*)sws.optr)) {
                    return false;
                }

                zHitSource source;
                if (GetSurfaceDamage(zSurfaceGetSurface(&sws), source) > 0) {
                    return false;
                }

                if (sws.worldNormal.y < 0.7f) {
                    return false;
                }

                xVec3 slope;
                slope.Sub(sws.worldPos, sws.worldContact);
                slope.normalize();
                if (slope.y < 0.5f) {
                    return false;
                }

                result = sws.worldPos;
                result.y -= radius;
                return true;
            }
        } else {
            return false;
        }
    }

    return false;
}

inline F32 GetCameraDist(const xVec3& pos)
{
    return globals.cam->get_dist_in_front(pos);
}
#endif
bool IsLedgeGrabbable(xNearFloorPoly& nfpoly)
{
    if (!nfpoly.mptr) {
        return true;
    }

    const xSurface* surface = nfpoly.mptr->Surf;
    return surface && (((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE);
}

#if RAT || ROTU
void BeforeAnimMatricesWrapper(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    zCommonPlayer* player = (zCommonPlayer*)play->Object;
    player->BeforeAnimMatrices(play, quat, tran, boneCount);
}

xRumble::compositeEffect rumbleEffects[ezCommonPlayerRumbleType_Count];
#endif
} // namespace

#if IN_JUL19
void jump_ledge::Init(zCommonPlayer* p, const char* n)
{
    jump::Init(p, n);

    char temp[100];
    sprintf(temp, "%sJumpCheckDelay", name);
    player->GetParameter(temp, &check_delay, 0.25f);
}

bool jump_ledge::Check()
{
    return (xEntGetAnimFlags(player) & 0x400) && jump::Check();
}

bool jump_ledge::ShouldCheckLedge()
{
    return time > check_delay;
}

bool gInfinitePower;
static zNPC::light_dust::config ledge_dirt_config;
#endif

#if RAT || ROTU
#if ROTU
void zCommonPlayer::WalkOnEnable(bool enable)
{
    walkOnEnabled = enable;
}
#endif

void zCommonPlayer::SetupRumbles()
{
    rumbleEffects[0].asset.time = 0.2f;
    rumbleEffects[0].asset.intensity = 0.3f;
    rumbleEffects[0].asset.id = IDTAG('P','L','Y','R');
    rumbleEffects[0].asset.type = 3;
    rumbleEffects[0].asset.param1 = 0.1f;

    rumbleEffects[1].asset.time = 0.2f;
    rumbleEffects[1].asset.intensity = 0.5f;
    rumbleEffects[1].asset.id = IDTAG('P','L','Y','R');
    rumbleEffects[1].asset.type = 3;
    rumbleEffects[1].asset.param1 = 0.1f;

    rumbleEffects[2].asset.time = 0.2f;
    rumbleEffects[2].asset.intensity = 0.7f;
    rumbleEffects[2].asset.id = IDTAG('P','L','Y','R');
    rumbleEffects[2].asset.type = 3;
    rumbleEffects[2].asset.param1 = 0.1f;
}

void zCommonPlayer::Rumble(U32 rumbleType)
{
    if (!Get_humanPlayer()) {
        return;
    }

    xASSERT_L(538, rumbleType < ezCommonPlayerRumbleType_Count);
    xRumble::Manager::Get().Add(pad->GetXPad(), &rumbleEffects[rumbleType]);
}

#if RAT
F32 zCommonPlayer::GetCarrySphereCorrection()
{
    return CARRY_SPHERE_CORRECTION;
}
#endif

#if ROTU
bool zCommonPlayer::IsDefinitelyOnScreen() const
{
    return zPlayerIsOnScreen(frame->mat.pos);
}

bool zCommonPlayer::TeleportFadeInOnScreen(const zPlayer* other, zMeshPosition& meshPos, xVec3& pos) const
{
    F32 fadeDist = GetStartFadeDistance();
    if (GetCameraDist(meshPos.GetPoint()) < fadeDist && zPlayerIsOnScreen(meshPos.GetPoint()) &&
        GetApproxNavMeshDist(meshPos, other->GetValidMeshPos()) < 40.0f) {
        return FindGroundPoint(pos, meshPos.GetPoint(), this, bound.sph.r);
    }

    return false;
}
#endif

zCommonPlayer* zCommonPlayer::GetOtherPlayer() const
{
    return (zCommonPlayer*)CURPLAYERS[index == 0];
}

#if ROTU
bool zCommonPlayer::TeleportNearOtherPlayer()
{
    if (GetJump() == &helper_ai_jump) {
        return false;
    }

    zCommonPlayer* other = GetOtherPlayer();
    bool fadeIn = true;
    bool teleported = TeleportFadeInOnScreen(other, validMeshPos, frame->mat.pos);
    if (!teleported) {
        teleported = TeleportSlightlyOffScreen(other, validMeshPos, frame->mat.pos);
        if (teleported) {
            fadeIn = false;
            SetAIController();
            Set_walkingOn(true);
        } else {
            teleported = TeleportNextToOtherPlayer(other, validMeshPos, frame->mat.pos);
            if (!teleported) {
                teleported = TeleportAtOtherPlayer(other, validMeshPos, frame->mat.pos);
            }
        }
    }

    if (teleported) {
        if (fadeIn) {
            StartFadeIn();
        } else {
            ResetFade();
        }

        UpdatePosToValid();
        return true;
    }

    return false;
}

void zCommonPlayer::UpdatePosToValid()
{
    currentMeshPos = validMeshPos;
    trigLastFramePos = frame->mat.pos;
    xVec3Copy((xVec3*)&model->Mat->pos, &frame->mat.pos);
    BoundUpdate(&frame->mat.pos);
}

bool zCommonPlayer::TeleportSlightlyOffScreen()
{
    if (TeleportSlightlyOffScreen(GetOtherPlayer(), validMeshPos, frame->mat.pos)) {
        UpdatePosToValid();
        SetAIController();
        Set_walkingOn(true);
        return true;
    }

    return false;
}

bool zCommonPlayer::TeleportSlightlyOffScreen(const zPlayer* other, zMeshPosition& meshPos, xVec3& pos) const
{
    if (!walkOnEnabled) {
        return false;
    }

    zMeshPosition otherPos(other->GetValidMeshPos());
    if (FindFrustumCollision(otherPos, meshPos, bound.sph.r, GetEndFadeDistance()) != NUM_FRUSTUM_PLANES &&
        FindGroundPoint(pos, otherPos.GetPoint(), this, bound.sph.r)) {
        meshPos = otherPos;
        return true;
    }

    return false;
}

bool zCommonPlayer::TeleportNextToOtherPlayer(const zCommonPlayer* other, zMeshPosition& meshPos, xVec3& pos) const
{
    F32 dist = 0.2f + (bound.sph.r + other->bound.sph.r);
    xVec3 center;
    if (other->IsFloorColliding() && other->currentHitType != eHitType_OffMesh) {
        center = other->frame->mat.pos;
    } else {
        center = other->GetValidMeshPos().GetPoint();
    }

    for (S32 i = 0; i < 4; i++) {
        F32 angle = 2.0f * M_PI * i / 4.0f;
        zMeshPosition testPos(other->GetValidMeshPos());
        xVec3 testPoint = center;
        testPoint.x += dist * icos(angle);
        testPoint.z += dist * isin(angle);
        F32 yLow = testPoint.y - 2.0f;
        F32 yHigh = 3.0f + testPoint.y;
        if (testPos.UpdatePosition(testPoint, &yLow, &yHigh)) {
            xVec3 spherePos = testPoint;
            spherePos.y += bound.sph.r;
            if (!zSpecialTriggersTree::IntersectingSphere(spherePos, bound.sph.r, eJumpVolume | eNoEnterVolume, ePlayerJumpVolume) &&
                FindGroundPoint(pos, testPoint, this, bound.sph.r)) {
                meshPos = testPos;
                return true;
            }
        }
    }

    return false;
}

bool zCommonPlayer::TeleportAtOtherPlayer(const zCommonPlayer* other, zMeshPosition& meshPos, xVec3& pos) const
{
    if (other->IsFloorColliding() && !other->IsDead() && other->currentHitType != eHitType_FallInGoo &&
        other->currentHitType != eHitType_OffMesh && !other->IsCheating()) {
        xVec3 offset = { 0.1f, 0.0f, 0.1f };
        pos.Add(other->frame->mat.pos, offset);
        meshPos.UpdatePositionAutoY(pos, ePlayerJumpVolume);
        return true;
    }

    return false;
}
#endif
#endif

xModelInstance* zCommonPlayer::GetAtomic(S32 atomic)
{
    xModelInstance* result = model;
    for (S32 curr = 0; curr < atomic && result != NULL; curr++) {
        result = result->Next;
    }
    return result;
}

void zCommonPlayer::GetBonePos(xVec3* result, S32 index, const xVec3* offset, xMat4x3* matArray)
{
    if (index == 0) {
        xMat3x3RMulVec(result, matArray, offset);
        xVec3AddTo(result, &matArray->pos);
    } else {
        xMat4x3 tmpMat;
        xMat4x3Mul(&tmpMat, &matArray[index], matArray);
        xMat3x3RMulVec(result, &tmpMat, offset);
        xVec3AddTo(result, &tmpMat.pos);
    }
}

void zCommonPlayer::GetBoneDir(xVec3* result, S32 index, const xVec3* dir, xMat4x3* matArray)
{
    if (index == 0) {
        xMat3x3RMulVec(result, matArray, dir);
    } else {
        xMat4x3 tmpMat;
        xMat4x3Mul(&tmpMat, &matArray[index], matArray);
        xMat3x3RMulVec(result, &tmpMat, dir);
    }
}

#if INCREDIBLES
bool zCommonPlayer::IsStaticCarry(xEnt* carried)
{
    if (carried->baseType != eBaseTypeNPC) {
        return true;
    }
    return ((zNPC::common*)carried)->static_object_carry();
}
#endif

void zCommonPlayer::GetBoneMat(xMat4x3* result, S32 index, xMat4x3* matArray)
{
    if (index == 0) {
        xMat4x3Copy(result, matArray);
    } else {
        xMat4x3Mul(result, &matArray[index], matArray);
    }
}

#if INCREDIBLES
static zNPC::light_dust::config dust_config;
#else
static zFX::light_dust::config dust_config;
static zFX::light_dust::config sFootstepDustConfig;
#endif
static z::smoke_trail::smoke_config smoke_settings;

#if RAT || ROTU
zCommonPlayer::zCommonPlayer() : oneLinerData(this)
{
}
#endif

void zCommonPlayer::Init(xEntAsset* asset)
{
#if RAT
    zFX::light_dust::setup();
#endif
#if RAT || ROTU
    actionManager.Setup();
#endif
    zPlayer::Init(asset);

#if ROTU
    splashType = zSplashFindType("Default Splash");

    sparkEmitter.SetDefaults();
    sparkEmitter.num_sparks = 5;
    sparkEmitter.lifetime_min = 0.2f;
    sparkEmitter.lifetime_rand = 0.2f;
#endif
    smoke_settings = z::smoke_trail::default_config;
    smoke_settings.SMOKE_ALPHA_DELTA = -0.2f;
    smoke_settings.SMOKE_EMIT_RATE = 20.0f;
    smoke_settings.SMOKE_SIZE_DELTA = 0.0f;
    smoke_settings.SMOKE_START_SIZE = 1.3f;
    smoke_settings.SMOKE_VELOCITY.y = 1.0f;
    smoke_settings.START_ALPHA = 0.2f;
    smoke_settings.VELOCITY_RANDOM = 2.0f;
#if RAT || ROTU
    z::smoke_trail::setup();
#endif

#if IN_JUL19
    zNPC::light_dust::setup();
#endif
#if INCREDIBLES
    dust_config = zNPC::light_dust::default_config;
#else
    dust_config = zFX::light_dust::default_config;
#endif
    dust_config.emit_rate = 300.0f;
    dust_config.fade_start = 0.2f;
    dust_config.glow = 0.06f;
    dust_config.max_life = 0.4f;
    dust_config.min_life = 0.4f;
    dust_config.max_size = 0.25f;
    dust_config.min_size = 0.25f;
    dust_config.size_delta = 1.5f;
    dust_config.slow = 40.0f;
#if INCREDIBLES
    dust_config.slow = 40.0f;
    dust_config.velocity_min = 9.0f;
    dust_config.velocity_max = 7.0f;

#if IN_JUL19
    ledge_dirt_config = zNPC::light_dust::default_config;
    ledge_dirt_config.emit_rate = 100.0f;
    ledge_dirt_config.glow = 1.0f;
    ledge_dirt_config.gravity = 2.0f;
    ledge_dirt_config.max_life = 0.7f;
    ledge_dirt_config.max_rot = 15.0f;
    ledge_dirt_config.max_size = 0.1f;
    ledge_dirt_config.min_life = 0.5f;
    ledge_dirt_config.min_rot = -15.0f;
    ledge_dirt_config.min_size = 0.1f;
    ledge_dirt_config.size_delta = 0.5f;
    ledge_dirt_config.slow = 0.0f;
    ledge_dirt_config.velocity_min = 0.5f;
    ledge_dirt_config.velocity_max = 0.5f;
#endif

    pIncredimeter->m_DotFlasher.setCallback(lowHealth, this);
    pIncredimeter->m_HealthFlasher.setCallback(lowHealth, this);

    turret = NULL;
#else
    dust_config.velocity_min = 7.0f;
    dust_config.velocity_max = 9.0f;

    sFootstepDustConfig = zFX::light_dust::default_config;
    sFootstepDustConfig.emit_rate = 150.0f;
    sFootstepDustConfig.fade_start = 0.2f;
    sFootstepDustConfig.glow = 0.06f;
    sFootstepDustConfig.max_life = 0.4f;
    sFootstepDustConfig.min_life = 0.4f;
    sFootstepDustConfig.max_size = 0.25f;
    sFootstepDustConfig.min_size = 0.25f;
    sFootstepDustConfig.size_delta = 1.5f;
    sFootstepDustConfig.slow = 40.0f;
    sFootstepDustConfig.velocity_min = 3.5f;
    sFootstepDustConfig.velocity_max = 4.5f;
#endif

    uCommonPlayerFlags = 0;

#if RAT || ROTU
#if DEBUG || RELEASE
    if (DM_COMBO == -1)
        DM_COMBO = xDebugModeAdd("DM_COMBO", NULL);
    if (DM_PLAYERANIM == -1)
        DM_PLAYERANIM = xDebugModeAdd("DM_PLAYERANIM", NULL);
    if (DM_DAMAGE == -1) {
        DM_DAMAGE = xDebugModeAdd("DM_DAMAGE", zCommonPlayerDamageDebug);
    }
#endif
#if ROTU
    normal_jump.Init(this, "Normal");
    helper_ai_jump.Init(this, "Helper AI Jump");
    SetJump(NULL);
#endif
#else
    normal_jump.Init(this, "Normal");
    slide_jump.Init(this, "Slide");
    swing_jump.Init(this, "Swing");
#if IN_JUL19
    ledge_up_jump.Init(this, "LedgeUp");
    ledge_away_jump.Init(this, "LedgeAway");
    ledge_away_jump.SetButton(k_XPAD_B);
#endif
    SetJump(NULL);

    Init_AttackTable();
    if (attackTableStates) {
        zAnimCacheCreateData(attackTableStates, attackTableStateCount, model->Anim);
    }
    Init_Combat();
#if IN_JUL19
    Init_Ledge();
#endif
#endif

    stepfx.Init_StepFX();

#if RAT || ROTU
    Init_Ledge();
#endif

    collisionMasterRadius = 0.55f;
#if RAT || ROTU
    pushedPlayerLastFrame = false;

    model->Anim->BeforeAnimMatrices = BeforeAnimMatricesWrapper;

    SetExperiencePointsToUpgrade(100);
    ClearExperiencePoints();
    globals.XPMultiplier = 1.0f;

    SetupRumbles();
#endif
#if IN_JUL19
    left_hand_bone_index = 0;
    npc_to_grab = NULL;
    gInfinitePower = false;
#endif
}

#if INCREDIBLES
void zCommonPlayer::SceneSetup()
{
    zPlayer::SceneSetup();
    zThrowableSystemAddBasicTypes();
    damageRumbles = SetupRumbleEffects(damageRumbleParameters, 3);
    attackRumbles = SetupRumbleEffects(attackRumbleParameters, 3);
}
#endif

#if RAT || ROTU
void zCommonPlayer::LoadSetupUpgrades()
{
    memset(powerUpTbl, 0, sizeof(powerUpTbl));
    LoadUpgrades();
    ClearNukes();
}

#if DEBUG || RELEASE
void zCommonPlayer::LoadINIUpgrades(U32* upgrades)
{
    memcpy(powerUpTbl, upgrades, sizeof(powerUpTbl));
    LoadUpgrades();

    S32 boughtUpgrades = 0;
    for (S32 i = 0; i < ARRAY_LENGTH(powerUpTbl); i++) {
        boughtUpgrades += GetUpgradeLevel((zCommonPlayerUpgradeType)i);
    }

    U32 totalPoints = globals.economics->GetTotalPoints2UpgradeLevel(boughtUpgrades);

    ClearExperiencePoints();
    GiveExperiencePoints(totalPoints);
}
#endif
#endif

void zCommonPlayer::Reset()
{
#if RAT || ROTU
    actionManager.Reset();
#if RAT
    contextManager.Reset();
#else
    ResetWalkOn();
    Set_attemptTeleport(false);
#endif

    oneLinerData.Reset();

    ResetFade();

#if RAT
    carry.Reset();
#endif

    ledge.flags.hasGrabbedLedge = false;
    ledge.state = LedgeState_None;
    ledge.delay = 0.0f;
    ledge.flags.inLedgeAnim = false;
#elif IN_JUL19
    ledge_dirt_time = 0.0f;
    ledge_dirt_wait = 0.0f;
#endif

    dust_emit_time = 0.1f;
    dust_time = 0.0f;
    dust_emit_remaining = 0.0f;
    smoke_emit_timer = 0.0f;
    smoke_emit_remaining = 0.0f;
    max_smoke_emit_time = 2.0f;
    smoke_emit_increment = 0.5f;
    smoke_offset = 1.6f;

    zPlayer::Reset();

#if INCREDIBLES
    if (turret) {
        zTurret_Dismount(turret);
    }
#endif

    zCombat* combat = GetCombat();
    combat->currentHitPoints = combat->maximumHitPoints;

#if INCREDIBLES
    incrediPower = 0;
    powerToTake = 0.0f;
    comboWorkingInput = (zAttackTableInput)0;
#if IN_JUL19
    Set_comboDispatched(false);
    Set_comboFirst(true);
#else
    Clear_comboDispatched();
    Set_comboFirst();
#endif
    comboWaitAnimation = NULL;
    comboCurrentState = NULL;
    comboSectionStart = 0;
    comboSectionCount = 0;
    comboRunDelayTimer = 0.0f;
    comboCount = 0;
#endif

    currentHitType = eHitType_None;
    hitTimer = 0.0f;
#if ROTU
    respawnTimer = 0.0f;
#endif
    hitJuggleCount = 0;

    speed = 0;
    Set_nearEnemy(false);
    extraIdleTimer = 0.0f;
#if IN_JUL19
    idleAnimationTimer = 0.0f;
#endif
    walkLerp = 0.0f;
    runTimer = 0.0f;
    turnInPlaceTimer = 0.0f;
    lastMag = 0.0f;
    lastAngle = 0.0f;
#if IN_JUL19
    Set_stopping(false);
#else
    Clear_stopping();
#endif

    numExtraSpheres = 0;

    xMat4x3Copy(&playerAbsMat, &globals.cam->mat);

    surfSlickRatio = 0.0f;
    surfSlickTimer = 0.0f;
    surfPeakRatio = 1.25f;
    maxVelmag = 10.0f;
    leanLerp = 0.0f;
    autoMoveSpeed = 0.0f;
    autoMoveMode = eAutoMoveOff;

    shouldTurnToFace = false;
    allowTurnToFaceAbort = false;

#if DEBUG || RELEASE
    for (S32 i = 0; i < MAX_STATES; i++)
        stateStack[i] = NULL;
    lastState = NULL;
#endif
#if INCREDIBLES
    landHint = 0;
#endif

    Clear_gravityDisabled();

    move_supress.num_segments = 0;

#if INCREDIBLES
    xVec3Init(lastAxis, 0.0f, 0.0f, 1.0f);
    xVec3Init(targUp, 0.0f, 1.0f, 0.0f);
    xVec3Init(currUp, 0.0f, 1.0f, 0.0f);
    upSpeed = 1.0f;
    upDist = 0.0f;
#endif

    stickMagnitude = 0.0f;
    stickAngle = 0.0f;
    facingAngleValid = false;

    BoundUpdate(&frame->mat.pos);

#if IN_JUL19
    Set_upCloseAndPersonal(true);
#else
    Set_upCloseAndPersonal();
#endif

#if INCREDIBLES
    zCamGetDefault()->set_rest_dist(3.5f, false, 0.0f);

    lockTurnTimer = 0.0f;
    attackAimTarget = NULL;
    extraAttackVel = 0.0f;
#endif
#if IN_JUL19
    Set_stopAiming(false);
#else
    Clear_stopAiming();
#endif
#if INCREDIBLES
    triggeredAnimIndex = 4;
#endif

    currAction = NULL;

#if RAT
    springboard = NULL;

    interactingNPC = NULL;
#endif

    has_picked_up_incredimeter = false;
#if IN_JUL19
    has_grabbed_ledge = false;
#else
    has_picked_up_health = false;
#endif
    has_grabbed_zipline = false;

#if ROTU
    normal_jump.Init(this, "Normal");
    helper_ai_jump.Init(this, "Helper AI Jump");
#endif
#if RAT || ROTU
    finishingMove = 0;
    lastHitNPC = NULL;
#endif

#if RAT
    Set_UseMidSphere();
#endif
}

#if INCREDIBLES
#if IN_JUL19
void zCommonPlayer::AttackHit()
{
    RumbleForDamage(GetCombat()->runningAttack->damage);
}
#endif

void zCommonPlayer::RumbleForDamage(S32 damage)
{
    for (S32 i = 2; i >= 0; i--) {
        if (damage >= attackRumbleParameters[i].startDamage) {
            xRumble::Manager::Get().Add(globals.pad0, attackRumbles[i]);
            break;
        }
    }
}
#endif

#if !IN_JUL19
void zCommonPlayer::AttackHit(bool)
{
#if INCREDIBLES
    RumbleForDamage(GetCombat()->runningAttack->damage);
#endif
}
#endif

#if INCREDIBLES
void zCommonPlayer::Update(F32 dt)
{
#if !IN_JUL19
    if (incrediPower < 0) {
        incrediPower = 0;
    }
#endif

    if ((globals.player.ControlOff & ~CONTROL_OWNER_INTERACTION) || globals.cmgr) {
        globals.player.ControlOffTimer = 1.0f;
    }

    dust_time -= dt;
    if (dust_time > 0.0f) {
        zNPC::light_dust::emit(frame->mat.pos, frame->mat.up, dust_emit_remaining, g_O3, dt, &dust_config);
    }

    smoke_emit_timer -= dt;
    if (smoke_emit_timer > 0.0f) {
        z::smoke_trail::emit(smoke_emit_remaining, frame->mat.pos + frame->mat.up * smoke_offset, g_O3, dt, &smoke_settings);
    } else {
        smoke_emit_remaining = 0.0f;
    }

    last_dt = dt;
#if IN_JUL19
    bool nearEnemy = Get_nearEnemy();
    bool nearEnemyPrevious = Get_nearEnemyPrevious();
    if (nearEnemy != nearEnemyPrevious) {
        if (nearEnemy) {
            pOneLinerSys->Inform(eOL_ENEMY_IN_RANGE, (void*)NULL, -1.0f);
        } else {
            pOneLinerSys->Inform(eOL_ENEMY_OUT_OF_RANGE, (void*)NULL, -1.0f);
        }
        Set_nearEnemyPrevious(nearEnemy);
    }
#endif
    Update_CommonTimers(dt);

    zPickup::TryBeGrabbedAll();

    Update_MoveSupression(dt);

    zPlayer::Update(dt);
#if IN_JUL19
    Update_MiscDamage(dt);
#endif

    if (!turret) {
        pIncredimeter->set((F32)GetCurrentHitPoints() / GetMaximumHitPoints(),
                           (F32)GetCurrentIncrediPower() / GetMaximumIncrediPower(), GetCurrentCharge(), false);
    }

    Update_TurretState(dt);
    Update_Combo(dt);

    zCombat* combat = GetCombat();
    zAttackTableState* attack = combat->FindAttackState(model->Anim->Single->State->ID);
    if (!combat->runningAttack && !attack) {
#if IN_JUL19
        Set_usingPower(false);
#else
        Clear_usingPower();
#endif
    } else if ((combat->runningAttack &&
                (combat->runningAttack->drainRate > 0.00001f || (combat->runningAttack->flags & 0x40))) ||
               (attack && (attack->drainRate > 0.00001f || (attack->flags & 0x40)))) {
#if IN_JUL19
        Set_usingPower(true);
#else
        Set_usingPower();
#endif
    }

#if IN_JUL19
    if ((&ledge_up_jump != GetJump() || ledge_up_jump.ShouldCheckLedge()) &&
        (&ledge_away_jump != GetJump() || ledge_away_jump.ShouldCheckLedge())) {
        Update_Ledge(dt);
    }
#endif

    if (!IsBadlyHurt()) {
        extraIdleTimer += dt;
    }

#if IN_JUL19
    if (xEntGetAnimFlags(this) & 0x2000000) {
        idleAnimationTimer += dt;
    } else {
        idleAnimationTimer = 0.0f;
    }

    pOneLinerSys->Inform(eOL_IDLE, idleAnimationTimer > 0.0f, -1.0f);
#endif

#if IN_JUL19
    bool running = (MoveInfo() & 0x4) != 0;
#else
    U32 playerMove = MoveInfo();
    bool running = (playerMove & 0x4) != 0;
#endif
#if !IN_JUL19
    static F32 run_timer = 0.0f;
    if (model->Anim->Single->State->ID == xStrHash("Idle05") || model->Anim->Single->State->ID == xStrHash("Idle06")) {
        if (run_timer > 0.0f) {
            pOneLinerSys->Inform(eOL_STOP_RUNNING, (S32)run_timer, -1.0f);
        }
    }

    if (running) {
        run_timer += xglobals->update_dt;
    } else {
        run_timer = 0.0f;
    }
#endif

    pOneLinerSys->Inform(eOL_RUNNING, running, -1.0f);
    pOneLinerSys->Inform(eOL_WALKING, model->Anim->Single->State->ID == xStrHash("Move01"), -1.0f);
    U32 animType = xEntGetAnimFlags(this) & 0xF;
    pOneLinerSys->Inform(eOL_FALLING, animType == 4 || animType == 7, -1.0f);

    if (surfSlickRatio) {
        lastFloorNorm = floorNorm;
    }

    EGenUpdate(dt);

    CollideTrigger(sc);

    if (IsFloorColliding()) {
        xEnt* test = GetFloorEntity();
        if (test && test->baseType == eBaseTypeButton) {
            zEntButton_Hold((zEntButton*)test, 0x400);
        }
    }

    Update_Camera(dt);

    SurfDamageCheck(dt);
}

namespace {
bool HackSurfDamageCheck(const xSurface& surface, const zCombatDamageInfo& info)
{
    if (globals.sceneCur->sceneID == IDTAG('N','J','0','3') && surface.id == HASH_RIPPLES_SURF) {
        hack_nj03_lava_damage_player(surface, info);
        return true;
    }
    return false;
}

#if IN_JUL19
inline void SurfDamageCheckSurface(zCommonPlayer* player, xSurface* surface, S32& max_damage, zHitSource& max_damage_type,
                            S32& max_damage_entity, S32 entity)
#else
inline bool SurfDamageCheckSurface(zCommonPlayer* player, xSurface* surface, S32& max_damage, zHitSource& max_damage_type,
                            S32& max_damage_entity, S32 entity)
#endif
{
#if IN_JUL19
    if (surface->moprops) {
#else
    if (surface && surface->moprops) {
#endif
        zSurfAssetIN* surface_asset = ((zSurfaceProps*)surface->moprops)->asset;
        if (surface_asset && surface_asset->damage_amount > max_damage) {
            max_damage = surface_asset->damage_amount;
            max_damage_type = surface_asset->damage_type;
            max_damage_entity = entity;
#if !IN_JUL19
            return true;
#endif
        }
    }

    if (player->IsSwimming() == true && zSurfaceOutOfBounds(*surface) == true) {
        max_damage = INSTANT_KILL_DAMAGE;
        max_damage_type = zHS_GENERAL;
        max_damage_entity = entity;
#if !IN_JUL19
        return true;
#endif
    }

#if !IN_JUL19
    return false;
#endif
}
} // namespace

void zCommonPlayer::SurfDamageCheck(F32)
{
    if (!CanTakeDamage()) {
        return;
    }

    S32 max_damage = 0;
    zHitSource max_damage_type = zHS_GENERAL;
    S32 max_damage_entity = 0;

    SurfDamageCheckSurface(this, floor_surface, max_damage, max_damage_type, max_damage_entity, 0);
    if (max_damage > 0) {
#if IN_JUL19
        zCombatDamage(this, zCombatDamageInfo(floor_surface, max_damage, max_damage_type, (zHitTarget)0, xVec3::m_Null,
                                              frame->mat.pos, xVec3::m_Null));
        hitTimer = 0.0f;
#else
        zCombatDamageInfo dam(floor_surface, max_damage, max_damage_type, (zHitTarget)0, xVec3::m_Null, frame->mat.pos,
                              xVec3::m_Null);
        if (!HackSurfDamageCheck(*floor_surface, dam)) {
            zCombatDamage(this, dam);
            hitTimer = 0.0f;
        }
#endif
    } else {
#if !IN_JUL19
        xSurface* surface;
        xSurface* best_surface = NULL;
#endif

        for (S32 i = collis->dyn_sidx; i < collis->dyn_eidx; i++) {
#if IN_JUL19
            SurfDamageCheckSurface(this, zSurfaceGetSurface(&collis->colls[i]), max_damage, max_damage_type,
                                   max_damage_entity, i);
#else
            surface = zSurfaceGetSurface(&collis->colls[i]);
            if (SurfDamageCheckSurface(this, surface, max_damage, max_damage_type, max_damage_entity, i)) {
                best_surface = surface;
            }
#endif
        }

        for (S32 i = collis->stat_sidx; i < collis->stat_eidx; i++) {
#if IN_JUL19
            SurfDamageCheckSurface(this, zSurfaceGetSurface(&collis->colls[i]), max_damage, max_damage_type,
                                   max_damage_entity, i);
#else
            surface = zSurfaceGetSurface(&collis->colls[i]);
            if (SurfDamageCheckSurface(this, surface, max_damage, max_damage_type, max_damage_entity, i)) {
                best_surface = surface;
            }
#endif
        }

        for (S32 i = collis->env_sidx; i < collis->env_eidx; i++) {
#if IN_JUL19
            SurfDamageCheckSurface(this, zSurfaceGetSurface(&collis->colls[i]), max_damage, max_damage_type,
                                   max_damage_entity, i);
#else
            surface = zSurfaceGetSurface(&collis->colls[i]);
            if (SurfDamageCheckSurface(this, surface, max_damage, max_damage_type, max_damage_entity, i)) {
                best_surface = surface;
            }
#endif
        }

        if (max_damage > 0) {
            xVec3 knockback = collis->colls[max_damage_entity].depen;
            knockback.normalize();
            knockback *= 4.0f;
#if IN_JUL19
            Damage(zCombatDamageInfo((xBase*)collis->colls[max_damage_entity].optr, max_damage, max_damage_type,
                                     (zHitTarget)0, knockback, frame->mat.pos, xVec3::m_Null));
#else
            zCombatDamageInfo dam((xBase*)collis->colls[max_damage_entity].optr, max_damage, max_damage_type,
                                  (zHitTarget)0, knockback, frame->mat.pos, xVec3::m_Null);
            if (!HackSurfDamageCheck(*best_surface, dam)) {
                Damage(dam);
            }
#endif
        }
    }
}

void zCommonPlayer::Update_UpVector(F32 dt)
{
    xVec3 delta;
    xVec3Cross(&delta, &currUp, &targUp);
    F32 delLen = xVec3Length(&delta);
    upDist = xasin(delLen);

    F32 dot = xVec3Dot(&targUp, &currUp);
    if (dot < 0.0f) {
        upDist = M_PI - upDist;
    }

    if (upDist > M_PI) {
        upDist -= 2.0f * M_PI;
    }

    if (upDist < upSpeed * dt && upDist > -upSpeed * dt) {
        xVec3Copy(&currUp, &targUp);
    } else {
        if (delLen > 0.00001f) {
            xVec3SMulBy(&delta, 1.0f / delLen);
        } else {
            delta.x = currUp.y - currUp.z;
            delta.y = currUp.z - currUp.x;
            delta.z = currUp.x - currUp.y;
            xVec3Normalize(&delta, &delta);
        }

        xMat3x3 rotCurr;
        if (upDist > 0.0f) {
            xMat3x3Rot(&rotCurr, &delta, upSpeed * dt);
        } else {
            xMat3x3Rot(&rotCurr, &delta, -upSpeed * dt);
        }
        xMat3x3RMulVec(&currUp, &rotCurr, &currUp);
    }

    F32 lastAng;
    if (currUp.y < -0.999f) {
        lastAng = M_PI;
    } else {
        xVec3 cross;
        xVec3Cross(&cross, &rootMat.up, &currUp);
        F32 dot = xVec3Dot(&rootMat.up, &currUp);
        F32 len = xVec3Normalize(&cross, &cross);
        lastAng = xasin(len);
        if (dot < 0.0f) {
            lastAng = M_PI - lastAng;
        }
        xVec3Copy(&lastAxis, &cross);
    }

    xMat3x3 trans;
    xMat3x3Rot(&trans, &lastAxis, lastAng);
    xMat3x3Mul((xMat3x3*)model->Mat, &rootMat, &trans);
    model->Mat->pos.y += CENTER_OF_MASS_HEIGHT;
    xVec3AddScaled((xVec3*)&model->Mat->pos, (xVec3*)&model->Mat->up, -CENTER_OF_MASS_HEIGHT);

    for (xModelInstance* minst = model; minst; minst = minst->Next) {
        xMat4x3Copy((xMat4x3*)minst->Mat, (xMat4x3*)model->Mat);
    }
}

void zCommonPlayer::EndUpdate(F32 dt)
{
    Update_Velocity(dt);
    zCombatSystemUpdateEntity(this, dt);

    zPlayer::EndUpdate(dt);

    xMat4x3Copy(&rootMat, (xMat4x3*)model->Mat);
    xVec3Normalize(&targUp, &targUp);
    Update_UpVector(dt);
}
#endif

#if ROTU
void zCommonPlayer::Update(F32 dt)
{
    actionManager.Update(dt);
}
#endif

#if RAT || ROTU
void zCommonPlayer::Save(xSerial* serial)
{
    serial->Write(expPoints);
    serial->Write(expPointsToUpgrade);
    serial->Write(nukes);
#if ROTU
    serial->Write(galleryPickupPoints);
#endif

    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++)
        serial->Write(powerUpTbl[i]);
}

void zCommonPlayer::Load(xSerial* serial)
{
    serial->Read(&expPoints);
    serial->Read(&expPointsToUpgrade);
    serial->Read(&nukes);
#if ROTU
    serial->Read(&galleryPickupPoints);
#endif

    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++)
        serial->Read(&powerUpTbl[i]);

    LoadUpgrades();
}

#if RAT
void zCommonPlayer::DefaultUpdate(F32 dt)
#else
void zCommonPlayer::DefaultUpdate(F32 dt, bool defeated)
#endif
{
    if ((GetControlOff() & ~CONTROL_OWNER_INTERACTION) || globals.cmgr) {
        controlOffTimer = 1.0f;
    }

    dust_time -= dt;
    if (dust_time > 0.0f) {
        zFX::light_dust::emit(frame->mat.pos, frame->mat.up, dust_emit_remaining, g_O3, dt, &dust_config);
    }

    smoke_emit_timer -= dt;
    if (smoke_emit_timer > 0.0f) {
        xVec3 emitPos;
        emitPos.AddScale(frame->mat.pos, frame->mat.up, smoke_offset);
        z::smoke_trail::emit(smoke_emit_remaining, emitPos, g_O3, dt, &smoke_settings);
    } else {
        smoke_emit_remaining = 0.0f;
    }

    last_dt = dt;
    Update_CommonTimers(dt);

    zPickup::TryBeGrabbedAll(this);

    Update_MoveSupression(dt);

#if RAT
    zPlayer::DefaultUpdate(dt);
#else
    zPlayer::Update(dt);

    pHealthMeter->SetCurValue(GetCurrentHitPoints(), defeated);
    pHealthMeter->SetMaxValue(GetMaximumHitPoints());
    pExperiencePointMeter->SetExpPoints(GetExperiencePoints());
    pExperiencePointMeter->SetExpPointsToUpgrade(GetExperiencePointsToUpgrade());
#endif

#if DEBUG || RELEASE
    if (!xDebugIDontWantYourXprintsOnMyScreen()) {
        xprintf("%s %.4f\n", model->Anim->Single->State->Name, model->Anim->Single->Time);
    }

    if (model->Anim->Single->State != lastState) {
        for (S32 i = MAX_STATES - 1; i >= 1; i--)
            stateStack[i] = stateStack[i - 1];
        stateStack[0] = model->Anim->Single->State;
        lastState = model->Anim->Single->State;
    }

    if (xDebugModeGet() == DM_PLAYERANIM) {
        for (S32 i = 0; i < MAX_STATES; i++) {
            if (!stateStack[i])
                break;
            xprintf("%2d: %s\n", i, stateStack[i]->Name);
        }
    }
    else if (xDebugModeGet()) {
    }
#endif

#if RAT
    if (hitTimer > 0.0f) {
#else
    if (actionManager.GetCurrentActionID() != ezCommonPlayerActions_Hit &&
        actionManager.GetCurrentActionID() != ezCommonPlayerActions_Launch && hitTimer > 0.0f) {
#endif
        hitTimer -= dt;
        if (hitTimer < 0.0f) {
            hitTimer = 0.0f;
            hitJuggleCount = 0;
        }
    }

#if ROTU
    if (respawnTimer > 0.0f) {
        respawnTimer -= dt;
        if (respawnTimer < 0.0f) {
            respawnTimer = 0.0f;
            hitJuggleCount = 0;
        }
    }
#endif
    if (!IsBadlyHurt())
        extraIdleTimer += dt;
    bool running = (MoveInfo() & 0x4) != 0;
    static F32 run_timer = 0.0f;
    if (model->Anim->Single->State->ID == xStrHash("Idle05") || model->Anim->Single->State->ID == xStrHash("Idle06")) {
    }

    if (running)
        run_timer += xglobals->update_dt;
    else
        run_timer = 0.0f;

    oneLinerData.Update(dt);

    if (surfSlickRatio) {
        lastFloorNorm = floorNorm;
    }
    EGenUpdate(dt);

    CollideTrigger(sc);

    if (IsFloorColliding()) {
        xEnt* test = GetFloorEntity();
        if (test && test->baseType == eBaseTypeButton) {
            zEntButton_Hold((zEntButton*)test, 0x400);
        }
    }

#if DEBUG || RELEASE
    if (drawPlayerBounds) {
        DrawBounds();
    }
#endif

    Update_Camera(dt);

    Update_Ledge(dt);
#if ROTU
    UpdateWalkOn(dt);
#endif

    UpdateFade(dt);

    Update_Control();
}

void zCommonPlayer::SetModelAlpha(F32 alpha)
{
    for (xModelInstance* modelItr = model; modelItr; modelItr = modelItr->Next) {
        modelItr->Alpha = alpha;
    }
}

void zCommonPlayer::SetExternalColorControl(bool set)
{
    for (xModelInstance* modelItr = model; modelItr; modelItr = modelItr->Next) {
        if (set) {
            modelItr->Flags |= ModelInstance_ExternalColor;
        } else {
            modelItr->Flags &= (U16)~ModelInstance_ExternalColor;
        }
    }
}

void zCommonPlayer::ResetFade()
{
    SetModelAlpha(1.0f);
    SetExternalColorControl(false);
    Clear_FadeIn();
#if ROTU
    Clear_FadeOut();
#endif
}

void zCommonPlayer::StartFadeIn()
{
    SetModelAlpha(0.0f);
#if RAT
    SetExternalColorControl(true);
    Set_FadeIn();
#else
    StartFadeInFromCurrentOpacity();
#endif
}

#if ROTU
void zCommonPlayer::StartFadeInFromCurrentOpacity()
{
    Clear_FadeOut();
    SetExternalColorControl(true);
    Set_FadeIn();
}

void zCommonPlayer::StartFadeOut()
{
    Clear_FadeIn();
    SetExternalColorControl(true);
    Set_FadeOut();
}
#endif

void zCommonPlayer::UpdateFade(F32 dt)
{
    if (Get_FadeIn()) {
        F32 newAlpha = model->Alpha + dt / FADE_IN_TIME;
        if (newAlpha < 1.0f) {
            SetModelAlpha(newAlpha);
        } else {
            ResetFade();
        }
#if ROTU
    } else if (Get_FadeOut()) {
        F32 newAlpha = model->Alpha - dt / FADE_IN_TIME;
        if (newAlpha > 0.0f) {
            SetModelAlpha(newAlpha);
        } else {
            SetModelAlpha(0.0f);
        }
#endif
    }
}

#if ROTU
void zCommonPlayer::UpdateWalkOn(F32 dt)
{
    if (Get_attemptTeleport()) {
        if ((zPlayerIsOnScreen(frame->mat.pos) && globals.cam->get_dist_in_front(frame->mat.pos) < GetEndFadeDistance()) ||
            TeleportNearOtherPlayer()) {
            Set_attemptTeleport(false);
            if (!Get_walkingOn()) {
                SetHumanController(pad);
            }
        }
    }

    if (Get_walkingOn() || Get_defeated()) {
        F32 camDist = GetCameraDist(frame->mat.pos);
        F32 startFade = GetStartFadeDistance();
        if (!Get_FadeIn() && !Get_FadeOut()) {
            if (camDist < startFade) {
                SetModelAlpha(1.0f);
                SetExternalColorControl(false);
            } else {
                F32 endFade = GetEndFadeDistance();
                F32 alpha = MAX(0.0f, (endFade - camDist) / (endFade - startFade));
                SetModelAlpha(alpha);
                SetExternalColorControl(true);
            }
        }

        if (Get_walkingOn()) {
            walkOnTimer += dt;

            bool teleport = false;
            if (IsDefinitelyOnScreen()) {
                if (camDist < startFade) {
                    ResetWalkOn();
                } else if (walkOnTimer > 3.0f) {
                    teleport = true;
                }
            } else if (walkOnTimer >= 1.0f) {
                teleport = true;
            }

            if (teleport) {
                zCommonPlayer* other = GetOtherPlayer();
                if (TeleportNextToOtherPlayer(other, validMeshPos, frame->mat.pos) ||
                    TeleportAtOtherPlayer(other, validMeshPos, frame->mat.pos)) {
                    StartFadeIn();
                    UpdatePosToValid();
                    ResetWalkOn();
                } else {
                    Set_cameraFocus(true);
                    if (!zPlayerIsOnScreen(frame->mat.pos) && TeleportSlightlyOffScreen(other, validMeshPos, frame->mat.pos)) {
                        UpdatePosToValid();
                        ResetWalkOn();
                    }
                }
            }
        }
    } else if (Get_attemptTeleport() && !Get_cameraFocus()) {
        Set_cameraFocus(true);
    }
}

void zCommonPlayer::ResetWalkOn()
{
    walkOnTimer = 0.0f;
    Set_walkingOn(false);

    if (Get_humanPlayer()) {
        SetHumanController(pad);
    }

    if (globals.enableHelperAI) {
        helperAI.EnableAttackState(true);
    }
}

void zCommonPlayer::EndUpdate(F32 dt)
{
    actionManager.EndUpdate(dt);
}
#endif

void zCommonPlayer::DefaultEndUpdate(F32 dt)
{
    Update_Velocity(dt);
    zCombatSystemUpdateEntity(this, dt);

#if RAT
    zPlayer::DefaultEndUpdate(dt);

    if (carry.grabbed) {
        UpdateGrabObject(dt);
    }
#else
    zPlayer::EndUpdate(dt);
#endif
}

#if RAT
void zCommonPlayer::UpdateGrabObject(F32 dt)
{
    if (!StillCarried(carry.grabbed)) {
        RemoveCarriedObject();
        return;
    }
    carry.grab_dust_time -= dt;
    if (carry.grab_dust_time > 0.0f && carry.grab_dust_time < 0.3f) {
        zFX::light_dust::emit(xEntGetFrame(carry.grabbed)->pos, g_Y3, carry.grab_emit_remaining,
                              g_O3, dt, &grab_dust_config);
    }

    char tmpStateName[256];
    xAnimSingle* playerAnim = model->Anim->Single;
    bool finishedAnimation;
    carry.grabbed->penby &= (U8)~k_XENT_COLLTYPE_PC;
    carry.grabbed->chkby &= (U8)~k_XENT_COLLTYPE_PC;

    strcpy(tmpStateName, playerAnim->State->Name);
    strcat(tmpStateName, "X");
    xAnimState* itemAnim = xAnimTableGetState(model->Anim->Table, tmpStateName);
    DECOMP_FORCEREGISTER(finishedAnimation);
    DECOMP_FORCEREGISTER(itemAnim);
    DECOMP_FORCEREGISTER(itemAnim);

    if (carry.grabbed->baseType == eBaseTypeBoulder) {
        xEntBoulder* boul = (xEntBoulder*)carry.grabbed;
        xVec3Init(&boul->vel, 0.0f, 0.0f, 0.0f);
        boul->angVel = 0.0f;
    }

    if (itemAnim) {
        if (itemAnim->BeforeEnter) {
            itemAnim->BeforeEnter(model->Anim, itemAnim, this);
        }
        xVec3 tmptran;
        xQuat tmpquat;
        F32 time = 0.03336667f + model->Anim->Single->Time;
        DECOMP_FORCEVREGS(time);
        xAnimFileEval(itemAnim->Data, time, model->Anim->Single->BilinearLerp, 1, &tmptran, &tmpquat);
        xAnimSingle* single = model->Anim->Single;
        if (single->Blend && single->Blend->State) {
            strcpy(tmpStateName, single->Blend->State->Name);
            strcat(tmpStateName, "X");
            xAnimState* blendState = xAnimTableGetState(model->Anim->Table, tmpStateName);

            if (blendState) {
                if (blendState->BeforeEnter) {
                    blendState->BeforeEnter(model->Anim, blendState, this);
                }
                xQuat blendquat;
                xVec3 blendtran;
                xAnimFileEval(blendState->Data, 0.03336667f + single->Blend->Time,
                              single->Blend->BilinearLerp, 1, &blendtran, &blendquat);

                iAnimBlend(single->BlendFactor, single->Tran->BlendRecip, single->Tran->BlendOffset, NULL, 1, &blendtran, &blendquat, &tmptran, &tmpquat, &tmptran, &tmpquat);
            }
        }

        xMat4x3 objMat;
        tmpquat.s = -tmpquat.s;

        xQuatToMat(&tmpquat, &objMat);
        objMat.pos = tmptran;
        DECOMP_FORCEVREGS(carry.grabbed->model != NULL);

        xVec3 rotatedLC;
        xEntBoulder* boul = NULL;
        F32 restHeight;
        if (carry.grabbed->baseType == eBaseTypeBoulder) {
            boul = (xEntBoulder*)carry.grabbed;
            xMat3x3RMulVec(&rotatedLC, (xMat4x3*)boul->model->Mat, &boul->localCenter);

            F32 rsqr = xsqr(boul->bound.sph.r);
            restHeight = rsqr - CARRY_SPHERE_CORRECTION;
            if (restHeight > 0.0f) {
                restHeight = xsqrt(restHeight);
            } else {
                restHeight = 0.0f;
            }
        }

        if (carry.grabTarget) {
            xMat4x3 targetMat;
            xMat3x3Rot(&targetMat, &g_Y3, carry.targetRot);
            targetMat.pos = frame->mat.pos;
            xMat4x3Mul(&objMat, &objMat, &targetMat);

            if (carry.grabLerpLast < 0.2f) {
                F32 lerp = carry.grabLerpLast / 0.2f;

                if (lerp <= 0.0f) {
                    objMat.pos.x -= carry.grabOffset.x;
                    objMat.pos.z -= carry.grabOffset.z;
                } else {
                    objMat.pos.x -= carry.grabOffset.x * (1.0f - lerp);
                    objMat.pos.z -= carry.grabOffset.z * (1.0f - lerp);
                }
            }
        } else {
            xMat4x3Mul(&objMat, &objMat, &frame->mat);
        }
        if (model->Anim->Single->State->Data->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw)) {
            carry.physicsTranslation.AddSub(frame->mat.pos, frame->oldmat.pos);
        }
        objMat.pos -= carry.physicsTranslation;

        if (drawPickup) {
            xDrawSetColor(g_RED);
            xDrawSphere(&objMat.pos, 0.3f);
        }
        if (carry.orientToPlayer) {
            F32 lerp = carry.grabLerpLast / 0.2f;
            lerp = MIN(1.0f, lerp);
            lerp = MAX(0.0f, lerp);

            xQuat orient;
            xQuatSlerp(&orient, &carry.startQuat, &carry.endQuat, lerp);
            xQuatToMat(&orient, &carry.spin);
            xMat3x3MulScale(&carry.spin, &carry.spin, &carry.objScale);
        }

        xMat4x3Mul(&objMat, &carry.spin, &objMat);

        if (carry.grabTarget) {
            if (!carry.grabYclear) {
                if (!carry.grabbed->model) {
                    RemoveCarriedObject();
                    return;
                }

                F32 bottom;
                if (carry.grabbed->baseType == eBaseTypeBoulder) {
                    bottom = boul->model->Mat->pos.y + rotatedLC.y - restHeight;
                } else {
                    bottom = carry.grabbed->model->Mat->pos.y;
                }

                if (bottom > objMat.pos.y) {
                    objMat.pos.y = bottom;
                } else {
                    carry.grabYclear = 1;
                }
            }
        }

        if (carry.grabbed->baseType == eBaseTypeBoulder) {
            objMat.pos.y += restHeight;
            xVec3Copy(&boul->bound.sph.center, &objMat.pos);
            xMat3x3RMulVec(&rotatedLC, &objMat, &boul->localCenter);
            xVec3SubFrom(&objMat.pos, &rotatedLC);
        }

        if (carry.grabbed->model) {
            xVec3 old_center;
            xBoundGetCenter(&carry.grabbed->bound, &old_center);
            xMat4x3& model_mat = *(xMat4x3*)carry.grabbed->model->Mat;
            model_mat = objMat;

            if (carry.grabbed->frame) {
                carry.grabbed->frame->mat = model_mat;
            }
            xASSERT_L(1510, carry.grabbed->bupdate != 0);
            carry.grabbed->bupdate(carry.grabbed, &objMat.pos);

            xModelEval(carry.grabbed->model);
            RwMatrixUpdate(carry.grabbed->model->Mat);
            if (carry.grabbed->baseType == eBaseTypeStatic) {
                zEntSimpleObj_MoveUpdate(carry.grabbed);
            }
        } else {
            RemoveCarriedObject();
        }
    } else {
        RemoveCarriedObject();
    }
}

void zCommonPlayer::RemoveCarriedObject()
{
    if (carry.grabbed) {
        if (carry.grabbed->baseType != eBaseTypeNPC) {
            xBaseEnable(carry.grabbed);
        }
        carry.grabbed->chkby |= k_XENT_COLLTYPE_PC;
        carry.grabbed->penby |= k_XENT_COLLTYPE_PC;
        carry.grabbed->Dropped();
        carry.grabbed = NULL;
    }
}
#endif
#endif

void zCommonPlayer::Render()
{
    zPlayer::Render();

    zCombat* combat = GetCombat();
    if (combat)
        combat->RenderEffectModel(this);
}

void zCommonPlayer::RenderCustomUI()
{
#if INCREDIBLES
#if IN_JUL19
    if (turret) {
#else
    if (turret && !globals.cmgr) {
#endif
        zTurret_RenderTarget(turret);
    }
#endif
}

void zCommonPlayer::PostRenderCleanup()
{
#if INCREDIBLES
    xMat4x3Copy((xMat4x3*)model->Mat, &rootMat);
#endif
}

#if ROTU
void zCommonPlayer::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    actionManager.Move(s, dt, frame);
}
#endif

namespace {
#if INCREDIBLES
inline xEnt* GetEnemyStandingOn(xEnt* ent)
{
    if (!ent) {
        return NULL;
    }

    return ent->baseType == eBaseTypeNPC ? ent : NULL;
}
#else
inline bool PushOffEnt(xEnt* ent_standing_on)
{
#if RAT
    return ent_standing_on && ((zINPC::IsNPCEntity(ent_standing_on) && zINPC::PushOffPlayer(ent_standing_on)) || ent_standing_on->baseType == eBaseTypePlayer);
#else
    return ent_standing_on && (ent_standing_on->baseType == eBaseTypeNPC || ent_standing_on->baseType == eBaseTypePlayer);
#endif
}
#endif

inline void AddDposOffStandingOn(F32 dt, const xVec3& enemy_pos, const xVec3& player_pos, const xVec3& player_facing, xVec3& dpos)
{
    xVec3 separation;
    xVec3Sub(separation, player_pos, enemy_pos);
    separation.y = 0.0f;

    if (0.0f == xVec3NormalizeSafe(separation)) {
        separation = player_facing;
    }

#if INCREDIBLES
    xVec3AddScaled(dpos, separation, 5.0f * dt);
#else
    dpos.AddScale(separation, 5.0f * dt);
#endif
}
} // namespace

#if INCREDIBLES
void zCommonPlayer::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (!(flags & k_XENT_IS_VISIBLE)) {
        return;
    }

    zPlayer::Move(s, dt, frame);

    if (globals.player.bCheatMode) {
        if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_C)) {
            frame->setDpos().y += LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
            frame->mode |= k_XENT_SET_DPOS;
        } else if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_D)) {
            frame->setDpos().y -= LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
            frame->mode |= k_XENT_SET_DPOS;
        }
    }

    if (shouldTurnToFace) {
        F32 curAngle = xClampAngle0_2PI(xatan2(frame->mat.at.z, frame->mat.at.x));
        F32 diffAngle = xClampAnglePI_PI(turnToFaceAngle - curAngle);

        if (diffAngle < -0.0001f) {
            F32 max = -turnToFaceSpeed * dt;
            frame->drot.angle = -(diffAngle < max ? max : diffAngle);
            frame->mode |= k_XENT_SET_DROT;
        } else if (diffAngle > 0.0001f) {
            F32 max = turnToFaceSpeed * dt;
            frame->drot.angle = -(diffAngle > max ? max : diffAngle);
            frame->mode |= k_XENT_SET_DROT;
        } else {
            shouldTurnToFace = false;
        }
    }

#if IN_JUL19
    if (!globals.player.bCheatMode && !Get_gravityDisabled() && (!Get_floor_collision() || floor_normal.y < 0.85f) &&
        !(globals.player.SlideTrackSliding & 0x2) && !(xEntGetAnimFlags(this) & 0x400) && !GetJump() &&
#else
    if (!globals.player.bCheatMode && !Get_gravityDisabled() && (!Get_floor_collision() || floor_normal.y < 0.85f) &&
        !(xEntGetAnimFlags(this) & 0x400) && !GetJump() &&
#endif
        !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)) {
        frame->mode |= k_XENT_SET_VEL;
        frame->vel.y += globals.sceneCur->gravity * dt;
    }

    if (!(model->Anim->Single->State->UserFlags & 0x4000000) || !IsNearLedge()) {
        ApplyAnimPhysics(dt);
    }

#if IN_JUL19
    if (!(globals.player.SlideTrackSliding & 0x2)) {
        xEntApplyPhysics(this, sc, dt);
    }
#else
    xEntApplyPhysics(this, sc, dt);
#endif

    xEnt* enemy = GetEnemyStandingOn(get_floor_entity());
    static bool pushed_player_last_frame = false;
    static xVec3 pushed_player_enemy_pos;

    bool shouldPushThisFrame = false;
    if (Get_floor_collision() == true && enemy) {
        shouldPushThisFrame = true;
    }

    if (shouldPushThisFrame == true) {
        pushed_player_enemy_pos = *xEntGetPos(enemy);
    }

    if (shouldPushThisFrame == true || pushed_player_last_frame == true) {
        AddDposOffStandingOn(dt, pushed_player_enemy_pos, *xEntGetPos(this), *xEntGetFacingDirection(this), frame->setDpos());
    }

    pushed_player_last_frame = shouldPushThisFrame;

#if IN_JUL19
    bool isHanging = xEntGetAnimFlags(this) & 0x400;
    bool bLedgeMoving = false;
    if (isHanging) {
        bLedgeMoving = LedgeMove(dt);
    }

    if (bLedgeMoving) {
        pOneLinerSys->Inform(eOL_LEDGE_MOVE, true, -1.0f);
    } else {
        pOneLinerSys->Inform(eOL_LEDGE_MOVE, 0, -1.0f);
    }

    if (!(xEntGetAnimFlags(this) & 0x400) && !(globals.player.SlideTrackSliding & 0x2)) {
#else
    if (!(xEntGetAnimFlags(this) & 0x400)) {
#endif
        Collide(sc, dt, 10.0f, 1.0f, 0.9f);
    }
}
#endif

#if RAT || ROTU
bool zCommonPlayer::DefaultCollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos)
{
    if (sceneCollide.optr) {
        xBase* base = (xBase*)sceneCollide.optr;
        xEnt* ent = (xEnt*)sceneCollide.optr;

        if (base->baseType == eBaseTypeBoulder || base->baseType == eBaseTypeFrozenProjectile) {
            xEntBoulder* boulder = (xEntBoulder*)base;
            if (!(boulder->basset->flags & 0x2)) {
                xVec3 force;
                xVec3 normResponse = responseDpos;
                normResponse.safe_normalize(xVec3::m_Null);
                force.Scale(sceneCollide.normal, -BOULDER_FORCE_MAX);
                xEntBoulder_AddInstantForce(boulder, &force);
            }
        }
#if RAT
        else if (base->baseType == eBaseTypeSpringboard) {
            zSpringboard* collidedBoard = (zSpringboard*)base;
            if (collidedBoard->GetType() != zSpringboardAsset::Chargeboard && collidedBoard->Mount(sceneCollide)) {
                springboard = collidedBoard;
            }
        }
        else if (zINPC::IsInteractingNPC(ent)) {
            zICompLogic* npcLogic = zINPC::GetNPCLogic(ent);
            if (npcLogic && npcLogic->InteractionCheck(sceneCollide)) {
                interactingNPC = zINPC::GetNPCBase(ent);
#else
        else if (base->baseType == eBaseTypeNPC) {
            zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)ent;
            if (IsInteractioning() && npc->IsFrozen()) {
                zCombatDamage(npc, zCombatDamageInfo(this, npc->GetMaxHitPoints(), zHS_DODGE_ROLL_LEVEL1, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
#endif
            }
        }
    }

    if (sceneCollide.collisionFlags & 0x80) {
        zPlayerConstrainer::FarWallCollisionResponse(currentDir, sceneCollide, responseDpos);
    } else {
        responseDpos.AddScale(sceneCollide.normal, -responseDpos.dot(sceneCollide.normal));
    }

    return true;
}

#if ROTU
bool zCommonPlayer::CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos)
{
    return actionManager.CollisionResponse(currentDir, sceneCollide, responseDpos);
}
#endif

void zCommonPlayer::HandleControl(F32 dt)
{
#if RAT
    if (!IsDead() && !OnLedge() && !(xEntGetAnimFlags(this) & 0x80)) {
#else
    if (!IsDead() && !OnLedge() && !(xEntGetAnimFlags(this) & 0x100)) {
#endif
        AbsControl(playerInput.stick1.x, playerInput.stick1.y, dt);
    } else {
        speed = 0;
    }
}

#if RAT
void zCommonPlayer::HandleMovement(xScene*, F32 dt, xEntFrame* frame)
#else
void zCommonPlayer::HandleMovement(xScene* s, F32 dt, xEntFrame* frame)
#endif
{
    xFIX_NAN_VEC3_L(1694, frame->dpos);

    if (!(flags & k_XENT_IS_VISIBLE)) {
        return;
    }

#if ROTU
    zPlayer::Move(s, dt, frame);
#endif

    if (cheatMode && pad) {
        if (pad->On(k_XPAD_C)) {
            frame->setDpos().y += LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
            frame->mode |= k_XENT_SET_DPOS;
        }
        else if (pad->On(k_XPAD_D)) {
            frame->setDpos().y -= LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
            frame->mode |= k_XENT_SET_DPOS;
        }
    }

    if (shouldTurnToFace) {
        F32 curAngle = xClampAngle0_2PI(xatan2(frame->mat.at.z, frame->mat.at.x));
        F32 diffAngle = xClampAnglePI_PI(turnToFaceAngle - curAngle);

        if (diffAngle < -0.0001f) {
            F32 max = -turnToFaceSpeed * dt;
            frame->drot.angle = -(diffAngle < max ? max : diffAngle);
            frame->mode |= k_XENT_SET_DROT;
        }
        else if (diffAngle > 0.0001f) {
            F32 max = turnToFaceSpeed * dt;
            frame->drot.angle = -(diffAngle > max ? max : diffAngle);
            frame->mode |= k_XENT_SET_DROT;
        }
        else shouldTurnToFace = false;
    }

#if RAT
    if (!cheatMode && !Get_gravityDisabled() && (!Get_floor_collision() || floor_normal.y < 0.85f) &&
#else
    if (!cheatMode && !Get_gravityDisabled() && (!Get_floor_collision() || floor_normal.y < 0.85f) && !GetJump() &&
#endif
        !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)) {
        frame->mode |= k_XENT_SET_VEL;
        frame->vel.y += globals.sceneCur->gravity * dt;
    }

    if (!(model->Anim->Single->State->UserFlags & 0x4000000) || !IsNearLedge()) {
        ApplyAnimPhysics(dt);
    }
    xEntApplyPhysics(this, sc, dt);

    bool shouldPushThisFrame = Get_floor_collision() == true && PushOffEnt(GetFloorEntity());

    if (shouldPushThisFrame == true) {
        pushedPlayerEnemyPos = *xEntGetPos(GetFloorEntity());
#if ROTU
        noStandFloorTimer += dt;
        if (noStandFloorTimer > 0.4f) {
            Set_noStandFloorEnts();
        }
    } else {
        noStandFloorTimer = 0.0f;
#endif
    }

    if (shouldPushThisFrame == true || pushedPlayerLastFrame == true) {
        AddDposOffStandingOn(dt, pushedPlayerEnemyPos, *xEntGetPos(this), *xEntGetFacingDirection(this), frame->setDpos());
    }

    pushedPlayerLastFrame = shouldPushThisFrame;
#if RAT
    contextManager.Update(this, dt);
    contextManager.UpdateProximityFX(this, dt);
}

void zCommonPlayer::HandleCustomWidgetCollisions(xScene*, F32)
{
    zNPCGateMgr::HandlePlayerCollisions();
}

void zCommonPlayer::DoCollision(F32 dt)
{
#endif
    surfaceDamage = 0;

#if RAT
    HandleCustomWidgetCollisions(sc, dt);
#endif

    HandleCollision(sc, dt, 10.0f);
    if (!Get_defeated()) {
        zHitSource source = zHS_SURFACE;
#if RAT
        if ((GetFloorEntity() && zGooIs(GetFloorEntity())) || GetSurfaceDamage(GetFloorSurface(), source) > 0) {
#else
        if (GetFloorEntity() && zGooIs(GetFloorEntity())) {
#endif
            Damage(zCombatDamageInfo(NULL, GetMaximumHitPoints(), source, zHT_GENERAL,
                                     xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 14));
#if ROTU
            zSplashEmit(splashType, frame->mat.pos);
#endif

            currentHitType = eHitType_FallInGoo;
        } else if (surfaceDamage > 0) {
            Damage(zCombatDamageInfo(NULL, surfaceDamage, surfaceSource, zHT_GENERAL,
                                     surfaceKnockback, xVec3::m_Null, xVec3::m_Null));
        }
#if ROTU
        if (!Get_onMesh() && Get_floor_collision() && !IsCheating() && GetCurrentHitPoints() > 0) {
            zMeshPosition closest;
            zMeshPosition::GetClosestPosition(frame->mat.pos, closest);
            if (closest.GetPoint().Distance2(frame->mat.pos) <= xsqr(bound.sph.r)) {
                validMeshPos = closest;
            } else {
                Damage(zCombatDamageInfo(NULL, GetMaximumHitPoints(), zHS_DEATHPLANE, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 6));
                currentHitType = eHitType_OffMesh;
            }
        }
#endif
    }

    bool bLedgeMoving = false;
    if (OnLedge()) {
        bLedgeMoving = LedgeMove(dt);
    }
}

void zCommonPlayer::DefaultMove(xScene* s, F32 dt, xEntFrame* frame)
{
    HandleControl(dt);
#if ROTU
    actionManager.PostControlUpdate(dt);
#endif
    HandleMovement(s, dt, frame);
#if RAT
    DoCollision(dt);
#endif
}

#if ROTU
void zCommonPlayer::ClearCurrentAction()
{
    if (currAction) {
        zEntEvent(currAction, eEventStop);
        currAction = NULL;
        walkToActionTimer = -1.0f;
    }
}
#endif
#endif

bool zCommonPlayer::GotoInteraction(zInteraction* action, pointer_asset* pointer)
{
    if (!AllowInteraction(action)) {
        return false;
    }

#if INCREDIBLES
    zPlayerControlOff(CONTROL_OWNER_INTERACTION);
#else
    TurnControlOff(CONTROL_OWNER_INTERACTION);
#endif

    currAction = action;

#if IN_JUL19
    F32 toParam[4] = { 2.0f, 0.2f, 0.0f, 0.0f };
#else
    F32 toParam[4] = { 2.0f, 0.5f, 0.0f, 0.0f };
#endif
    zEntEvent(NULL, 0, this, eEventMoveToTarget, toParam, (xBase*)pointer);

#if !IN_JUL19
    walkToActionTimer = 3.0f;
#endif

    return true;
}

#if !IN_JUL19
void zCommonPlayer::StopInteraction(zInteraction* action)
{
    if (action == currAction) {
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
#if INCREDIBLES
        zPlayerControlOn(CONTROL_OWNER_INTERACTION);
#else
        TurnControlOn(CONTROL_OWNER_INTERACTION);
#endif
        currAction = NULL;
    }
}
#endif

#if RAT || ROTU
void zCommonPlayer::SavedFriend()
{
}
#endif

#if INCREDIBLES
struct AttackAimCheckCB
{
    xVec3* pos;
    xVec3* dir;
    xEnt* result;
    F32 maxDist;
    F32 bestUtil;

    AttackAimCheckCB(xVec3* pos, xVec3* dir, F32 maxDist)
    {
        this->pos = pos;
        this->dir = dir;
        this->maxDist = maxDist;
        result = NULL;
        bestUtil = 0.0f;
    }

    F32 AimUtility(xVec3* target)
    {
        xVec3 delta;
        xVec3Sub(&delta, target, pos);
        if (delta.y > 1.0f || delta.y < -1.0f) {
            return -1.0f;
        }

        delta.y = 0.0f;
        F32 dist = xVec3Length(&delta);
        if (dist < EPSILON) {
            return -1.0f;
        }

#if IN_JUL19
        if (xVec3Dot(&delta, dir) / dist < 0.8f) {
#else
        if (xVec3Dot(&delta, dir) / dist < 0.75f) {
#endif
            return -1.0f;
        }

        if (dist > maxDist) {
            return -1.0f;
        }

        return (maxDist - dist) / maxDist;
    }

    bool operator()(xEnt& ent)
    {
        if (!xEntIsVisible(&ent)) {
            return true;
        }

        if (ent.baseType == eBaseTypeNPC) {
            if (!((zNPC::common*)&ent)->punchable()) {
                return true;
            }
#if IN_JUL19
        }
#else
        } else if (ent.baseType != eBaseTypeOmnidroidal) {
            return true;
        }
#endif

        F32 util = AimUtility((xVec3*)&ent.model->Mat->pos);
        if (util < bestUtil) {
            return true;
        }

        bestUtil = util;
        result = &ent;
        return true;
    }
};

void zCommonPlayer::FindAttackAimTarget()
{
    const zAttackTableState* attack = GetCombat()->runningAttack;
    F32 currTime = model->Anim->Single->Time;
    F32 endAttack = attack->attackEnd;

    F32 timeToClimax = attack->climaxTime - currTime;
    if (timeToClimax < 0.0f) {
        timeToClimax = 0.0f;
    }

    F32 distLeft = attack->climaxOffset.z + 5.0f * timeToClimax;

    if (model->Anim->Single->State->Data->PhysicsData) {
        F32 interp;
        S32 index = (S32)(30.0f * endAttack);
        if (index >= model->Anim->Single->State->Data->PhysicsData->tranCount - 1 || endAttack < 0.0f) {
            index = model->Anim->Single->State->Data->PhysicsData->tranCount - 1;
            distLeft += model->Anim->Single->State->Data->PhysicsData->tranTable[index].z;
        } else {
            interp = 30.0f * endAttack - index;
            distLeft += interp * model->Anim->Single->State->Data->PhysicsData->tranTable[index + 1].z;
            distLeft += (1.0f - interp) * model->Anim->Single->State->Data->PhysicsData->tranTable[index].z;
        }

        index = (S32)(30.0f * currTime);
        if (index >= model->Anim->Single->State->Data->PhysicsData->tranCount - 1) {
            index = model->Anim->Single->State->Data->PhysicsData->tranCount - 1;
            distLeft -= model->Anim->Single->State->Data->PhysicsData->tranTable[index].z;
        } else {
            interp = 30.0f * currTime - index;
            distLeft -= interp * model->Anim->Single->State->Data->PhysicsData->tranTable[index + 1].z;
            distLeft -= (1.0f - interp) * model->Anim->Single->State->Data->PhysicsData->tranTable[index].z;
        }
    }

    if (attack->moveDistanceZ > EPSILON && attack->moveTime > EPSILON && currTime >= attack->holdTime &&
        currTime <= attack->moveTime) {
        F32 startMove = attack->holdTime;
        F32 endMove = attack->moveTime;
        F32 velZ = attack->moveDistanceZ / (endMove - startMove);
        if (endAttack >= 0.0f && endMove > endAttack) {
            distLeft += velZ * (endAttack - currTime);
        } else {
            distLeft += velZ * (endMove - currTime);
        }
    }

    AttackAimCheckCB checkCB((xVec3*)&model->Mat->pos, (xVec3*)&model->Mat->at, distLeft);
    if (0) {
        checkCB.AimUtility(NULL);
    }

    xBound bound;
    xBoundFromSphere(bound, *(xVec3*)&model->Mat->pos, distLeft);
    xGridCheckBound(npcs_grid, bound, bound.qcd, checkCB);
#if !IN_JUL19
    xGridCheckBound(colls_grid, bound, bound.qcd, checkCB);
#endif

    if (checkCB.result) {
        attackAimTarget = checkCB.result;

        xVec3 delta;
#if IN_JUL19
        xVec3Sub(&delta, (xVec3*)&attackAimTarget->model->Mat->pos, (xVec3*)&model->Mat->pos);
#else
        xVec3 climaxPos;
        xMat3x3RMulVec(&climaxPos, &frame->mat, &attack->climaxOffset);
        xVec3AddTo(&climaxPos, &frame->mat.pos);

        xVec3Sub(&delta, &climaxPos, (xVec3*)&attackAimTarget->model->Mat->pos);
        delta.y = 0.0f;
#endif

        F32 leftOver = xVec3Length(&delta) - distLeft;
        leftOver += 5.0f * timeToClimax;
        if (leftOver > 0.0f && !xfeq0(timeToClimax)) {
            extraAttackVel = leftOver / timeToClimax;
        } else {
            extraAttackVel = 0.0f;
        }
    }
}

DECOMP_FORCEBLOCK((U32 u) {
    *(F32*)0 = u;
})
#endif

void zCommonPlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventControlOff:
    case eEventControlOn:
#if RAT
    case eEventControlOffNoLetterbox:
#endif
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        break;

    case eEventMoveToTarget:
#if INCREDIBLES
        if (globals.player.ControlOff && toParamWidget) {
#else
        if (GetControlOff() && toParamWidget) {
#endif
            autoMoveSpeed = 1.0f + toParam[0];
            autoMoveDist = toParam[1];
            autoMovePointer = (pointer_asset*)toParamWidget;
            autoMoveSender = from;

            if (autoMoveSpeed > 3.0f)
                autoMoveSpeed = 3.0f;
            if (autoMoveSpeed < 1.0f) {
                autoMoveSpeed = 1.0f;
            }
            autoMoveMode = eAutoMoveMoving;

#if !IN_JUL19
            walkToActionTimer = -1.0f;
#endif
        }
        return;

#if RAT || ROTU
    case eEventFallToDeath:
        if (!IsDead()) {
            Damage(zCombatDamageInfo(from, GetMaximumHitPoints(), zHS_INFINITE_FALL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 14));
        }

        currentHitType = eHitType_InfiniteFall;
        break;
#else
    case eEventTurretDestroyed:
    {
        globals.player.ControlOffTimer = 0.0f;
        hitTimer = 0.0f;
        hitJuggleCount = 0;

        xVec3 throwVelocity = { 0.0f, 30.0f, 0.0f };
        xVec3AddScaled(&throwVelocity, (xVec3*)&model->Mat->at, -3.0f);
        frame->mat.pos.y += 0.5f;

        Damage(zCombatDamageInfo(this, GetCurrentHitPoints(), zHS_GENERAL, zHT_GENERAL, throwVelocity, xVec3::m_Null, xVec3::m_Null));
        return;
    }
#endif

    case eEventNPCPatrolOff:
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        return;

    case eEventTriggerAnim:
#if RAT || ROTU
    {
        zPlayerTriggered* triggered = (zPlayerTriggered*)actionManager.GetAction(ezCommonPlayerActions_Triggered);
        xASSERT_FMT_L(2020, triggered, "No triggered action, but we are triggering an animation");
        triggered->TriggerAnim(toParam[0], from);
        break;
    }
#else
        triggeredAnimIndex = toParam[0];
        triggeredAnimSender = from;
        break;
#endif

    case eEventFirstIncredimeterPickup:
        has_picked_up_incredimeter = true;
        return;

#if !IN_JUL19
    case eEventFirstHealthPickup:
        has_picked_up_health = true;
        return;
#endif

    case eEventFirstZipLine:
        has_grabbed_zipline = true;
        return;

#if RAT || ROTU
    case eEventFirstLedgeGrab:
        ledge.flags.hasGrabbedLedge = true;
        return;
#elif IN_JUL19
    case eEventFirstLedgeGrab:
        has_grabbed_ledge = true;
        return;
#endif
    }

    zPlayer::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

#if INCREDIBLES
void zCommonPlayer::StoreCheckPoint()
{
    zPlayer::StoreCheckPoint();
    checkpoint.incrediPower = incrediPower;
}

void zCommonPlayer::LoadCheckPoint()
{
    zPlayer::LoadCheckPoint();
    incrediPower = checkpoint.incrediPower;
    powerToTake = 0.0f;
}
#endif

S32 zCommonPlayer::EnvCollision(xSweptSphere* sphere, xEnv*)
{
    if (IsEnemyNear()) {
        return FALSE;
    }
    xSweptSphereGetResults(sphere);

#if !IN_JUL19
    static xTWEAKABLE F32 up_thresh = 0.707f;

    if (xabs(sphere->worldNormal.y) > up_thresh)
        return FALSE;
#endif
    if (floor_oid) {
        return sphere->oid != floor_oid;
    }
#if INCREDIBLES
    if (get_floor_entity()) {
        return sphere->optr != get_floor_entity();
    }
#else
    if (GetFloorEntity()) {
        return sphere->optr != GetFloorEntity();
    }
#endif

    return TRUE;
}

#if RAT || ROTU
void zCommonPlayer::DamagedFX(zHitSource source, const xVec3& hitLocation)
{
    if (source == zHS_SURFACE || source == zHS_DEATHPLANE || source == zHS_INFINITE_FALL || source == zHS_WATER ||
        source == zHS_EVENT || source == zHS_FIRE) {
        return;
    }

    smoke_emit_timer = MIN(MAX(smoke_emit_increment, smoke_emit_timer + smoke_emit_increment), max_smoke_emit_time);

    if (!xfeq0(hitLocation.x) || !xfeq0(hitLocation.y) || !xfeq0(hitLocation.z)) {
        xVec3 dir;
        dir.Sub(hitLocation, frame->mat.pos);
        dir.y = 0.0f;
        dir.safe_normalize(xVec3::m_Null);
#if ROTU
        zSparkEmitter::EmitSparks(sparkEmitter, hitLocation, dir, globals.update_dt, -1, -1, ISND_INVALID_SND_GROUP_HANDLE);
    } else {
        xVec3 pos;
        pos.AddScale(frame->mat.pos, frame->mat.up, smoke_offset);
        zSparkEmitter::EmitSparks(sparkEmitter, pos, frame->mat.at, globals.update_dt, -1, -1, ISND_INVALID_SND_GROUP_HANDLE);
#endif
    }
}

void zCommonPlayer::EnemyKilled(zNPC::zNPCCommon* npc)
{
    zPlayer::EnemyKilled(npc);
    oneLinerData.AddKillCount();
    GetOtherPlayer()->oneLinerData.ResetKillCount();
}
#endif

#if INCREDIBLES
bool zCommonPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
#if IN_JUL19
    if (GetCurrentHitPoints() <= 0 || globals.player.bCheatMode || !globals.player.g.TakeDamage || globals.cmgr) {
#else
    if (GetCurrentHitPoints() <= 0 || globals.player.bCheatMode || !globals.player.g.TakeDamage || Get_turretTime()) {
#endif
        return false;
    }

#if !IN_JUL19
    if (globals.sceneCur->sceneID == IDTAG('H','S','0','1') && zNPC::curHp <= 0 && damageInfo.damage < 100) {
        return false;
    }
#endif

#if IN_JUL19
    if (globals.player.ControlOffTimer > 0.0f) {
#else
    if (globals.player.ControlOffTimer > 0.0f && damageInfo.source != zHS_INFINITE_FALL) {
#endif
        return false;
    }

    zHitSource hitSource = damageInfo.source;
#if !IN_JUL19
    bool force_knockback = (damageInfo.flags & 0x1) || hitSource == zHS_KNOCKBACK;
    bool noJuggleDamage = true;
#endif
    if (hitSource == zHS_LASERBEAM) {
        hitJuggleCount = 0;
#if !IN_JUL19
        if (currentHitType == eHitType_None) {
            noJuggleDamage = false;
        }
#endif
    }

    S32 damage = damageInfo.damage;
#if !IN_JUL19
    if (damageInfo.source != zHS_INFINITE_FALL) {
#endif
        for (S32 i = 2; i >= 0; i--) {
            if (damage >= damageRumbleParameters[i].startDamage) {
                xRumble::Manager::Get().Add(globals.pad0, damageRumbles[i]);
                break;
            }
        }
#if !IN_JUL19
    }

    if (xCMisRunning()) {
        damage = 0;
    } else if (damage >= GetMaximumHitPoints()) {
        hitTimer = -1.0f;
    } else if (gCheats.halfDamage) {
        damage = 0.5f * damage;
    }
#endif

    if (hitTimer > 0.0f) {
        if (hitJuggleCount >= MAX_JUGGLE_COUNT) {
            return false;
        }
#if !IN_JUL19
        if (noJuggleDamage)
#endif
            damage = 0;
        hitJuggleCount++;
    } else {
        hitJuggleCount = 0;
    }

#if IN_JUL19
    currentJump = NULL;
#else
    if (hitSource != zHS_INFINITE_FALL) {
        SetJump(NULL);
    }
#endif

#if IN_JUL19
    hitTimer = globals.player.g.DamageInvincibility;
#else
    hitTimer = get_invincibility_time();
#endif

    zCombat* combat = GetCombat();
    combat->lastHitDamage = damage;
    combat->lastHitSource = damageInfo.source;
    combat->lastHitTarget = damageInfo.target;
    combat->currentHitPoints -= (S16)damage;
    if (combat->currentHitPoints < 0) {
        combat->currentHitPoints = 0;
    }

    bool isLightHit = IsFloorColliding();

    const U32* hitSoundsMap = GetHitSoundsMap();
    if (hitSoundsMap[damageInfo.source]) {
        xSndMgrPlay(xSndMgrGetSoundGroup(hitSoundsMap[damageInfo.source]), 0, NULL);
    }

    switch (hitSource) {
#if IN_JUL19
    case zHS_MELEE_HIGH:
    case zHS_MELEE_MID:
    case zHS_MELEE_LOW:
        pOneLinerSys->Inform(eOL_HIT, damage, -1.0f);
        pOneLinerSys->Inform(eOL_HIT_BY_ENEMIES, damageInfo.from, -1.0f);
        break;
#endif
    case zHS_PROJECTILE:
        isLightHit = false;
        break;

    case zHS_SURFACE:
        frame->vel.y = damageResponseSurface.impulse_power;
        break;

    case zHS_LASER:
    case zHS_LASERBEAM:
        smoke_emit_timer = MIN(MAX(smoke_emit_increment, smoke_emit_timer + smoke_emit_increment), max_smoke_emit_time);
#if IN_JUL19
        pOneLinerSys->Inform(eOL_ZAPPED, damage, -1.0f);
#endif
        break;

    case zHS_EXPLOSION:
#if IN_JUL19
        pOneLinerSys->Inform(eOL_BOOMED, damage, -1.0f);
#endif
        isLightHit = false;
        break;

    case zHS_FIRE:
#if IN_JUL19
        pOneLinerSys->Inform(eOL_BURNT, damage, -1.0f);
#else
        smoke_emit_timer = MIN(MAX(smoke_emit_increment, smoke_emit_timer + smoke_emit_increment), max_smoke_emit_time);
#endif
        break;
#if IN_JUL19
    case zHS_KNOCKBACK:
        isLightHit = false;
        break;
#endif
    }

#if !IN_JUL19
    if (force_knockback) {
        isLightHit = false;
    }
#endif

#if IN_JUL19
    if (globals.player.ControlOffTimer <= 0.0f && !turret) {
        if (damageInfo.source != zHS_KNOCKBACK && damageInfo.from && xBaseIsEntity(damageInfo.from)) {
#else
    if (globals.player.ControlOffTimer <= 0.0f && !turret && hitSource != zHS_INFINITE_FALL) {
        if (!force_knockback && damageInfo.from && xBaseIsEntity(damageInfo.from)) {
#endif
            xVec3Sub(&damageVec, (xVec3*)&model->Mat->pos, (xVec3*)&((xEnt*)damageInfo.from)->model->Mat->pos);
        } else {
            xVec3Copy(&damageVec, &damageInfo.knockback);
        }

        if (isLightHit) {
            if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                currentHitType = eHitType_FrontGround;
            } else {
                currentHitType = eHitType_BackGround;
            }
        } else {
            if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                currentHitType = eHitType_FrontAir;
            } else {
                currentHitType = eHitType_BackAir;
            }

            xVec3Copy(&frame->vel, &damageVec);
#if IN_JUL19
            if (damageInfo.source != zHS_KNOCKBACK) {
#else
            if (!force_knockback) {
#endif
                frame->vel.y = 0.0f;
                F32 horiz = xVec3Length(&frame->vel);
                if (horiz > EPSILON) {
                    xVec3SMulBy(&frame->vel, KNOCKBACK_HORIZ / horiz);
                } else {
                    xVec3SMul(&frame->vel, (xVec3*)&model->Mat->at, -KNOCKBACK_HORIZ);
                }
                frame->vel.y = KNOCKBACK_VERT;
            }
        }
    }

    extraIdleTimer = 0.0f;
    return zPlayer::Damage(damageInfo);
}
#else
bool zCommonPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
#if RAT
    if (IsDead() || cheatMode || !globals.settings.TakeDamage || Get_Invincibility() || Get_turretTime()) {
#else
    if (IsDead() || cheatMode || !globals.settings.TakeDamage ||
        (Get_Invincibility() && damageInfo.source != zHS_INFINITE_FALL) || Get_turretTime()) {
#endif
        return false;
    }

    if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
        if (!(damageInfo.flags & 0x4) &&
            (currentHitType == eHitType_FrontPlayerHit || currentHitType == eHitType_BackPlayerHit || currentHitType == eHitType_None)) {
            if (damageInfo.source == zHS_NUKE_FRO) {
                Rumble(ezCommonPlayerRumbleType_Medium);
            } else {
                Rumble(ezCommonPlayerRumbleType_Small);
            }
        }

        if (currentHitType == eHitType_None) {
            xVec3 damageVec;
            if (damageInfo.flags & 0x10) {
                xVec3Sub(&damageVec, (xVec3*)&model->Mat->pos, &damageInfo.hitLocation);
            } else {
                xVec3Sub(&damageVec, (xVec3*)&model->Mat->pos, (xVec3*)&((xEnt*)damageInfo.from)->model->Mat->pos);
            }

            if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                currentHitType = eHitType_FrontPlayerHit;
            } else {
                currentHitType = eHitType_BackPlayerHit;
            }
        }
        return false;
    }

    if (controlOffTimer > 0.0f && !(damageInfo.flags & 0x2)) {
        return false;
    }

    zHitSource hitSource = damageInfo.source;
    bool force_knockback = (damageInfo.flags & 0x1) || hitSource == zHS_KNOCKBACK;
    bool noJuggleDamage = true;
#if RAT
    if (hitSource == zHS_LASERBEAM) {
#else
    if (hitSource == zHS_FIRE) {
#endif
        hitJuggleCount = 0;
        if (currentHitType == eHitType_None) {
            noJuggleDamage = false;
        }
    }

    HitType oldHitType = currentHitType;
    S32 damage = damageInfo.damage;
    if (!(damageInfo.flags & 0x4)) {
        if (damageInfo.damage >= 20) {
            Rumble(ezCommonPlayerRumbleType_Large);
        }
        else if (damageInfo.damage >= 10) {
            Rumble(ezCommonPlayerRumbleType_Medium);
#if RAT
        }
        else if (damageInfo.damage >= 5) {
#else
        } else {
#endif
            Rumble(ezCommonPlayerRumbleType_Small);
        }
    }

    if (xCMisRunning()) {
        damage = 0;
    }
    else if (damageInfo.flags & 0x2) {
        hitTimer = -1.0f;
    }
#if RAT
    else if (gCheats.halfDamage) {
#else
    else if (gCheats.halfDamage || gCheats.makeEasier) {
#endif
        damage = 0.5f * damage;
    }
#if RAT
    else if (NO_HIT_POINT_DAMAGE) {
        damage = 0;
#else
    else if (gCheats.makeHarder) {
        damage *= 2;
#endif
    }

#if RAT
    if (hitTimer > 0.0f) {
        if (hitJuggleCount >= MAX_JUGGLE_COUNT) {
            return false;
        }
        if (noJuggleDamage)
            damage = 0;
        hitJuggleCount++;
    } else {
        hitJuggleCount = 0;
        ResetInvincibilityTimer();
    }
#else
    if ((hitTimer > 0.0f || respawnTimer > 0.0f) && !(damageInfo.flags & 0x2)) {
        if (hitSource == zHS_LASERBEAM) {
            if (hitJuggleCount < 6) {
                damage = 0;
            } else {
                hitJuggleCount = 0;
            }
        } else {
            if (hitJuggleCount >= MAX_JUGGLE_COUNT) {
                return false;
            }
            if (respawnTimer > 0.0f || noJuggleDamage)
                damage = 0;
        }
        hitJuggleCount++;
    } else {
        hitJuggleCount = 0;
        ResetInvincibilityTimer();
    }

    if (hitSource != zHS_INFINITE_FALL) {
        SetJump(NULL);
    }
#endif

    zCombat* combat = GetCombat();
    combat->lastHitDamage = damage;
    combat->lastHitSource = damageInfo.source;
    combat->lastHitTarget = damageInfo.target;
    S16 newHitPoints = combat->currentHitPoints - (S16)damage;

    if (newHitPoints > 0 && !oneLinerData.Damage(damage)) {
#if ROTU
        PlayGetHitSound();
#endif
        if (combat->currentHitPoints > LOW_HEALTH_THRESHOLD && newHitPoints <= LOW_HEALTH_THRESHOLD) {
            zOneLinerSystemPlay(this, (zOneLinerTypes)0x12);
#if RAT
        } else {
            zOneLinerSystemPlay(this, (zOneLinerTypes)0x3);
#endif
        }
    }

    combat->currentHitPoints = newHitPoints;
    if (combat->currentHitPoints < 0) {
        combat->currentHitPoints = 0;
    }

#if RAT
    bool isLightHit = false;
#else
    bool isLightHit = IsFloorColliding();
#endif
    xVec3 knockback = damageInfo.knockback;

    const U32* hitSoundsMap = GetHitSoundsMap();
    if (hitSoundsMap[damageInfo.source]) {
        xSndMgrPlay(xSndMgrGetSoundGroup(hitSoundsMap[damageInfo.source]), 0, NULL);
    }

    DamagedFX(hitSource, damageInfo.hitLocation);

    switch (hitSource) {
#if ROTU
    case zHS_GENERAL:
#endif
    case zHS_LASER:
    case zHS_ENEMY_DAMAGE:
        break;

    case zHS_PROJECTILE:
        isLightHit = false;
        break;

#if ROTU
    case zHS_LASERBEAM:
        isLightHit = false;
        break;
#endif

    case zHS_EXPLOSION:
        isLightHit = false;
        break;

    case zHS_ENEMY_FLYBACK:
        isLightHit = false;
        break;
    case zHS_MELEE_HIGH:
    case zHS_MELEE_MID:
    case zHS_MELEE_LOW:
        if (xabs(knockback.x) > 0.0f) {} // FAKEMATCH: invented condition
    case zHS_FIRE:
#if RAT
    case zHS_LASERBEAM:
#endif
    case zHS_LEDGE_UP:
    case zHS_MELEE_UP:
        if (xabs(knockback.x) > 0.0f) {} // FAKEMATCH: invented condition
        break;
    }
#if RAT
    if (force_knockback || (xEntGetAnimFlags(this) & 0x80)) {
#else
    if (force_knockback || (xEntGetAnimFlags(this) & 0x100)) {
#endif
        isLightHit = false;
    }

    if (controlOffTimer <= 0.0f) {
        if (!(damageInfo.flags & 0x8)) {
            if (!force_knockback && damageInfo.from && xBaseIsEntity(damageInfo.from)) {
                xEnt* ent = (xEnt*)damageInfo.from;
                xVec3* entPos = ent->frame ? &ent->frame->mat.pos : (xVec3*)&ent->model->Mat->pos;
                xVec3Sub(&damageVec, (xVec3*)&model->Mat->pos, entPos);
            } else {
                xVec3Copy(&damageVec, &knockback);
            }
            if (isLightHit) {
                if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                    currentHitType = eHitType_FrontGround;
                } else {
                    currentHitType = eHitType_BackGround;
                }
            } else {
                if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                    currentHitType = eHitType_FrontAir;
                } else {
                    currentHitType = eHitType_BackAir;
                }
                xVec3Copy(&frame->vel, &damageVec);
                if (!force_knockback) {
                    frame->vel.y = 0.0f;
                    F32 horiz = xVec3Length(&frame->vel);
                    if (horiz > EPSILON) {
                        xVec3SMulBy(&frame->vel, KNOCKBACK_HORIZ / horiz);
                    } else {
                        xVec3SMul(&frame->vel, (xVec3*)&model->Mat->at, -KNOCKBACK_HORIZ);
                    }
                    frame->vel.y = KNOCKBACK_VERT;
                }
            }
        }
    }

    extraIdleTimer = 0.0f;
    return zPlayer::Damage(damageInfo);
}
#endif

#if RAT || ROTU
bool zCommonPlayer::IsDead() const
{
    xASSERT_L(2451, GetCombat());
    return GetCurrentHitPoints() <= 0 || actionManager.GetCurrentActionID() == ezCommonPlayerActions_Defeated;
}

F32 zCommonPlayer::GetHealthPercentage()
{
    if (IsDead()) {
        return 0.0f;
    }
    zCombat* combat = GetCombat();
    F32 perc = (F32)combat->currentHitPoints / (F32)combat->maximumHitPoints;
    return perc;
}
#endif

#if IN_JUL19
bool zCommonPlayer::GiveHealth(S32 hitPoints)
#else
void zCommonPlayer::GiveHealth(S32 hitPoints, bool from_pickup)
#endif
{
    if (IsDead()) {
#if IN_JUL19
        return false;
#else
        return;
#endif
    }

    zCombat* combat = GetCombat();
    if (combat->currentHitPoints + hitPoints < combat->maximumHitPoints) {
        combat->currentHitPoints = combat->currentHitPoints + (S16)hitPoints;
#if IN_JUL19
        return true;
#endif
    }
    else if (combat->currentHitPoints < combat->maximumHitPoints) {
        combat->currentHitPoints = combat->maximumHitPoints;
#if IN_JUL19
        return true;
#endif
    }

#if IN_JUL19
    return false;
#else
    if (from_pickup == true && !has_picked_up_health && hitPoints > 0) {
        zEntEvent(this, eEventFirstHealthPickup);
    }
#endif
}

void zCommonPlayer::ResetHealth()
{
    zCombat* combat = GetCombat();
    combat->currentHitPoints = combat->maximumHitPoints;
}

#if RAT
bool zCommonPlayer::IsFloorColliding() const
{
    return zPlayer::IsFloorColliding() || actionManager.GetCurrentActionID() == ezCommonPlayerActions_Tightrope;
}

const xVec3* zCommonPlayer::GetFloorPosition() const
{
    if (actionManager.GetCurrentActionID() == ezCommonPlayerActions_Tightrope) {
        return &frame->mat.pos;
    }

    return zPlayer::GetFloorPosition();
}

F32 zCommonPlayer::PredictY(F32 time) const
{
    if (IsJumping()) {
        return ((zPlayerJump*)actionManager.GetAction(ezCommonPlayerActions_Jump))->PredictY(time);
    }

    return zPlayer::PredictY(time);
}

bool zCommonPlayer::IsJumping() const
{
    return actionManager.GetCurrentActionID() == ezCommonPlayerActions_Jump;
}
#endif

bool zCommonPlayer::NeedsHealth() const
{
    const zCombat* combat = GetCombat();
    return combat->currentHitPoints < combat->maximumHitPoints;
}

#if INCREDIBLES
#if IN_JUL19
void zCommonPlayer::SetTakeDamage(bool takeDamage)
{
    globals.player.g.TakeDamage = takeDamage;
}

bool zCommonPlayer::CanTakeDamage() const
{
    return hitTimer <= 0.0f && globals.player.ControlOffTimer <= 0.0f && globals.player.g.TakeDamage;
}
#endif

bool zCommonPlayer::NeedsIncrediPower() const
{
    return incrediPower < 100;
}

F32 zCommonPlayer::GetCurrentCharge()
{
    xAnimSingle* single = model->Anim->Single;
    xAnimState* state = single->State;

    if (currAction && currAction->type == eInteractionTypeLift) {
        if (((zLift*)currAction)->liftState == eLiftStateStruggle) {
            return single->Time / state->Data->Duration;
        }

        return 0.0f;
    }

    const zAttackTableState* attack = GetCombat()->runningAttack;
    if (attack && (attack->drainRate > EPSILON || attack->drainRate < -EPSILON) && (state->Flags & AnimState_EndTransition)) {
        return single->Time / state->Data->Duration;
    }

    return 0.0f;
}

void zCommonPlayer::GiveIncrediPower(S16 amount, bool from_pickup)
{
    stats::add("IncrediPoints", MIN(amount, 100 - incrediPower));

    incrediPower = incrediPower + amount;
    if (incrediPower > 100) {
        incrediPower = 100;
    }
    if (incrediPower < 0) {
        incrediPower = 0;
    }

    if (from_pickup == true && !has_picked_up_incredimeter && amount > 0) {
        zEntEvent(this, eEventFirstIncredimeterPickup);
    }
}
#endif

void zCommonPlayer::ParseIni()
{
    zPlayer::ParseIni();

#if IN_JUL19
    GetParameter("Ledge.characterHeight", &ledge.characterHeight, 0.0f);
    GetParameter("Ledge.characterForward", &ledge.characterForward, 0.9f);
    ledge.characterForward = 0.55f;
    GetParameter("Ledge.shimmySpeed", &ledge.shimmySpeed, 1.0f);
#endif

    GetParameter("SurfAccelWalk", &surfAccelWalk, 4.0f);
    GetParameter("SurfAccelRun", &surfAccelRun, 8.0f);
    GetParameter("SurfDecelIdle", &surfDecelIdle, 2.0f);
    GetParameter("SurfDecelSkid", &surfDecelSkid, 8.0f);

#if INCREDIBLES
    GetParameter("HitPoints", &defaultMaxHitpoints, 100);
#endif

#if RAT
    GetParameter("NormalTurnFactor", &normalTurnFactor, 6.0f);
#else
    GetParameter("NormalTurnFactor", &normalTurnFactor, 7.0f);
#endif
    GetParameter("StoppedTurnSpeedUp", &stoppedTurnSpeedUp, 1.0f);
    GetParameter("AttackTurnFactor", &attackTurnFactor, 2.0f);
#if INCREDIBLES
    GetParameter("CrouchTurnFactor", &crouchTurnFactor, 2.0f);
#endif
#if RAT
    GetParameter("AirTurnFactor", &airTurnFactor, 5.0f);
#else
    GetParameter("AirTurnFactor", &airTurnFactor, 4.0f);
    GetParameter("SwimTurnFactor", &swimTurnFactor, 3.0f);
#endif

    F32 DEFAULT_SPEED[6] = { 0.6f, 3.0f, 7.0f, 0.1f, 0.5f, 1.0f };
    GetParameterList("MoveSpeedNormal", moveSpeedNormal, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
#if INCREDIBLES
    GetParameterList("MoveSpeedCrouch", moveSpeedCrouch, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedCrouchJump", moveSpeedCrouchJump, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
#endif
    GetParameterList("MoveSpeedJump", moveSpeedJump, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
#if !RAT
    GetParameterList("MoveSpeedSwim", moveSpeedSwim, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedSneak", moveSpeedSneak, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
#endif

#if ROTU
    memcpy(helperAIMoveSpeedNormal, moveSpeedNormal, sizeof(helperAIMoveSpeedNormal));
    memcpy(helperAIMoveSpeedJump, moveSpeedNormal, sizeof(helperAIMoveSpeedJump));
    memcpy(helperAIMoveSpeedSwim, moveSpeedNormal, sizeof(helperAIMoveSpeedSwim));
    helperAIMoveSpeedSwim[0] = moveSpeedNormal[0];
    helperAIMoveSpeedSwim[1] = 2.0f * moveSpeedNormal[1];
    helperAIMoveSpeedSwim[2] = 3.0f * moveSpeedNormal[2];
#endif

    F32 DEFAULT_ANIM[3] = { 3.0f, 0.5f, 2.5f };
    GetParameterList("AnimWalk", animWalk, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
    GetParameterList("AnimRun", animRun, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
#if INCREDIBLES
    GetParameterList("AnimCrouch", animCrouch, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
#endif
#if !RAT
    GetParameterList("AnimSwim", animSwim, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
#endif
#if IN_JUL19
    GetParameter("LedgeAwayJumpHorizontalSpeed", &ledgeAwayJumpHorizontalSpeed, 5.0f);
#endif

    GetParameter("MoveAcceleration", &moveAcceleration, 10000.0f);
    GetParameter("MoveDeceleration", &moveDeceleration, 10000.0f);

    GetParameter("SkidStopDeceleration", &skidStopDeceleration, 10000.0f);
    GetParameter("SkidStopDecelTime", &skidStopDecelTime, 0.0f);
    GetParameter("SkidStopLerpTime", &skidStopLerpTime, 0.0f);

    GetParameter("MinimumRunTime", &minimumRunTime, -1.0f);

#if RAT
    GetParameter("UseMinimumWalkSpeed", &WALK_USE_MINSPEED, false);
#endif
}

#if IN_JUL19
void zCommonPlayer::SetEnemyIsNear(bool isNear)
{
    Set_nearEnemy(isNear);
}
#endif

bool zCommonPlayer::IsSneaking() const
{
    xAnimState* astate = model->Anim->Single->State;
    if ((astate->UserFlags & 0x2000000) || (astate->UserFlags & 0xF) == 1 || (astate->UserFlags & 0xF) == 2) {
        return true;
    }
    return false;
}

U32 zCommonPlayer::MoveInfo() const
{
    U32 animflags, infoflags = 0;
    const char* nam_ast;
    animflags = model->Anim->Single->State->UserFlags, nam_ast = model->Anim->Single->State->Name;

    if (!(animflags & 0xF) || (animflags & 0x2000000)) {
        infoflags |= 0x1;
    }
#if INCREDIBLES
    if ((animflags & 0xF) == 2 || (animflags & 0xF) == 11) {
#else
    if ((animflags & 0xF) == 2 || (animflags & 0xF) == 10) {
#endif
        infoflags |= 0x2;
    }
#if INCREDIBLES
    if ((animflags & 0xF) == 3 || (animflags & 0xF) == 12) {
#else
    if ((animflags & 0xF) == 3 || (animflags & 0xF) == 12 || (animflags & 0xF) == 11) {
#endif
        infoflags |= 0x4;
    }

    if ((animflags & 0xF) == 1 || (infoflags & 0x2)) {
        infoflags |= 0x8;
    }

    return infoflags;
}

#if DEBUG || RELEASE
namespace {
void _AddMoveSpeedTweak(const char* base, const char* name, F32* values)
{
    char prefix[128], buffer[128];
    sprintf(prefix, "%s%s", base, name);

    sprintf(buffer, "%s|Walk Speed", prefix);
    xTWEAK(buffer, &values[1], 0.0f, 1000.0f, NULL, NULL, 0x2);

    sprintf(buffer, "%s|Run Speed", prefix);
    xTWEAK(buffer, &values[2], 0.0f, 1000.0f, NULL, NULL, 0x2);

    sprintf(buffer, "%s|Walk Start", prefix);
    xTWEAK(buffer, &values[3], 0.0f, 1.0f, NULL, NULL, 0x2);

    sprintf(buffer, "%s|Run Start", prefix);
    xTWEAK(buffer, &values[4], 0.0f, 1.0f, NULL, NULL, 0x2);
}

void _AddAnimTweak(const char* base, const char* name, F32* values)
{
    char prefix[128], buffer[128];
    sprintf(prefix, "%s|%s|", base, name);

    sprintf(buffer, "%s|Scale", prefix);
    xTWEAK(buffer, &values[0], 0.0f, 1000.0f, NULL, NULL, 0x2);
    sprintf(buffer, "%s|Min", prefix);
    xTWEAK(buffer, &values[1], 0.0f, 1000.0f, NULL, NULL, 0x2);
    sprintf(buffer, "%s|Max", prefix);
    xTWEAK(buffer, &values[2], 0.0f, 1000.0f, NULL, NULL, 0x2);
}

S32 sTweakDamagePoints = 1;
xVec3 sTweakDamageKnockback = { 0.0f, 0.0f, -1.0f };

#if RAT || ROTU
void DoDamageTweakCB(const tweak_info&)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        xVec3 knockback;
        xMat3x3RMulVec(&knockback, (xMat3x3*)CURPLAYERS[i]->model->Mat, &sTweakDamageKnockback);

        zCombatDamage(CURPLAYERS[i],
                      zCombatDamageInfo(NULL, sTweakDamagePoints, zHS_GENERAL, zHT_GENERAL, knockback, xVec3::m_Null, xVec3::m_Null));
    }
}
#endif

#if RAT || ROTU
void DebugLightOnCB(const tweak_info& info)
{
    zCommonPlayer* player = (zCommonPlayer*)info.context;
    if (player->lightOn) {
        player->light = xLightCreateTemp_L(true, 2687);
        if (player->light) {
            xLightSetColor(player->light, 1.0f, 1.0f, 1.0f, 0.0f);
            xLightSetRadius(player->light, 5.0f);
            player->light->attachedTo = player;
            player->light->attachedOffset.assign(0.0f, 3.0f, 0.0f);
            xLightOn(player->light, true, 0.0f);
        } else {
            player->lightOn = false;
        }
    } else {
        xASSERT_L(2703, player->light);
        xLightDestroyTemp_L(player->light, 2704);
    }
}
#endif
} // namespace

#if RAT || ROTU
void zCommonPlayer::ReloadUpgradesCB(const tweak_info& info)
{
    zCommonPlayer* player = (zCommonPlayer*)info.context;
    player->LoadUpgrades();
}
#endif

void zCommonPlayer::SetupTweaks()
{
    zPlayer::SetupTweaks();

    char prefix[128];
    sprintf(prefix, "Player|");

#if RAT || ROTU
    constrainer.SetupTweaks("Player|");
#endif

    xAUTOTWEAK(prefix, "Carry|Sphere correction", &CARRY_SPHERE_CORRECTION, 0.01f, 1000.0f, NULL, NULL, 0, false);
#if RAT || ROTU
    zFX::light_dust::add_tweaks(prefix, &grab_dust_config);
#endif

    xAUTOTWEAK(prefix, "Jaw|Camera Dist Far", &JAW_CAMERA_DIST_FAR, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Jaw|Camera Dist Near", &JAW_CAMERA_DIST_NEAR, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Jaw|Translation Far", &JAW_TRANSLATION_FAR, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Jaw|Translation Near", &JAW_TRANSLATION_NEAR, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Jaw|Rotation Max", &JAW_ROTATION_MAX, 0.0f, 1000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Collision|NPC percentage dpos", &NPC_PERCENTAGE_DPOS, 0.0f, 1.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Collision|Boulder Force Max", &BOULDER_FORCE_MAX, 0.0f, 10000.0f, NULL, NULL, 0, false);

    z::smoke_trail::add_tweaks(prefix, &smoke_settings);

    xAUTOTWEAK(prefix, "smoke|smoke_emit_inc", &smoke_emit_increment, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "smoke|smoke_offset", &smoke_offset, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "smoke|max_smoke_emit_time", &max_smoke_emit_time, 0.0f, 1000.0f, NULL, NULL, 0, false);

#if RAT || ROTU
    zFX::light_dust::add_tweaks(prefix, &dust_config);
#endif
    xAUTOTWEAK(prefix, "dust|dust_emit_time", &dust_emit_time, 0.0f, 1000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK_BOOL(prefix, "Draw Ledge Tests", &drawLedgeTests, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Ledge Ground Rays", &drawLedgeGroundRays, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Ledge Landing", &drawLedgeLand, NULL, NULL, 0, false);

#if RAT || ROTU
    xAUTOTWEAK(prefix, "Combat|Take Damage", &globals.settings.TakeDamage, 0.0f, 10.0f, NULL, NULL, 0, false);
#endif
    xAUTOTWEAK(prefix, "Combat|Take No Hit Points", &NO_HIT_POINT_DAMAGE, 0, 1, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "ledge grab|\001Grab Offset Up", &LEDGE_GRAB_OFFSET_UP, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|\001Grab Offset At", &LEDGE_GRAB_OFFSET_AT, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|BOXHEIGHT", &LEDGE_BOXHEIGHT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|BOXWIDTH", &LEDGE_BOXWIDTH, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|GRAB_HEIGHT", &LEDGE_GRAB_HEIGHT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|GROUNDRAY_AT", &LEDGE_GROUNDRAY_AT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|GROUNDRAY_LENGTH", &LEDGE_GROUNDRAY_LENGTH, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|HAND_BOX_AT", &LEDGE_HAND_BOX_AT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|HAND_BOX_RIGHT", &LEDGE_HAND_BOX_RIGHT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|HAND_BOX_UP", &LEDGE_HAND_BOX_UP, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|HAND_BOX_WIDTH", &LEDGE_HAND_BOX_WIDTH, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|MIN_COSANGLE", &LEDGE_MIN_COSANGLE, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|MOVE_SPEED", &LEDGE_MOVE_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|TURN_SPEED", &LEDGE_TURN_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, false);

    static tweak_callback angleCallback = tweak_callback::create_converter(angleRadToDeg, angleDegToRad);
    xAUTOTWEAK(prefix, "Turn Rates|THROW_TURN_SPEED", &THROW_TURN_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|LEAN_MIN_ANGLE", &LEAN_MIN_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|LEAN_MAX_ANGLE", &LEAN_MAX_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|LEAN_SMOOTH_CONSTANT", &LEAN_SMOOTH_CONSTANT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|LEAN_MOVE_MAXDEFLECT", &LEAN_MOVE_MAXDEFLECT, 0.0f, 1.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|MIN_MOVEMENT_ANGLE", &MIN_MOVEMENT_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|MIN_ANIMATE_MOVEMENT_ANGLE", &MIN_ANIMATE_MOVEMENT_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);

    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_MIN_ANGLE", &LEAN_MIN_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_MAX_ANGLE", &LEAN_MAX_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_SMOOTH_CONSTANT", &LEAN_SMOOTH_CONSTANT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_SMOOTH_MINRATE", &LEAN_SMOOTH_MINRATE, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_MOVE_MAXDEFLECT", &LEAN_MOVE_MAXDEFLECT, 0.0f, 1.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Damage Response|Energy|Impulse power", &damageResponseEnergy.impulse_power, 0.0f, 45.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Energy|Impulse direction", &damageResponseEnergy.impulse_dir, 0, 0, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Melee|Impulse power", &damageResponseMelee.impulse_power, 0.0f, 45.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Melee|Impulse direction", &damageResponseMelee.impulse_dir, 0, 0, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Fire|Impulse power", &damageResponseFire.impulse_power, 0.0f, 45.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Fire|Impulse direction", &damageResponseFire.impulse_dir, 0, 0, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Move Speeds|MAX_TURN_INPLACE_TIME", &MAX_TURN_INPLACE_TIME, 0.0f, 10000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "AutoMove|maxParam", &sAutoMoveMaxParam, 1.0f, 1000.0f, NULL, NULL, 0, false);

#if RAT || ROTU
    static const tweak_callback doDamageTweakCB = { DoDamageTweakCB };
    xAUTOTWEAK_MESSAGE(prefix, "Go!", "Damage|Do Damage", &doDamageTweakCB, NULL, 0, false);
#endif
    xAUTOTWEAK(prefix, "Damage|Damage Points", &sTweakDamagePoints, 0, 100, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage|Knockback", &sTweakDamageKnockback, 0, 0, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage|Respawn invincibility time", &RESPAWN_INVINCIBILITY_TIME, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage|Low Health Threshold", &LOW_HEALTH_THRESHOLD, 1, 100, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Combat|DEFAULT_BLEND_TIME", &DEFAULT_BLEND_TIME, 0.0f, 100.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Aim|Num Rows", &sAimNumRows, 0, 100, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|Num Cols", &sAimHalfNumCols, 0, 100, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|At Dist", &sAimAtDist, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|Right Dist", &sAimRightDist, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|Min Dot", &sAimMinDot, -1.0f, 1.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|Extra Vel", &sAimExtraVel, 0.0f, 1000000000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Combat|DEFAULT_BLEND_TIME", &DEFAULT_BLEND_TIME, 0.0f, 100.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Hit|NPC Knockback Speed Multiplier", &SPEED_INCREASE_MULTIPLIER, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Hit|NPC Knockback Y Speed", &Y_SPEED_NPC_KNOCK_BACK, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Hit|Air|Horizontal", &KNOCKBACK_HORIZ, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Hit|Air|Vertical", &KNOCKBACK_VERT, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Hit|Max Juggle Count", &MAX_JUGGLE_COUNT, 0, 10, NULL, NULL, 0, false);

    xAUTOTWEAK_VAR(prefix, CENTER_OF_MASS_HEIGHT, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK_BOOL(prefix, "Draw Player Bounds", &drawPlayerBounds, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Attack Aim", &DRAW_ATTACK_AIM, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Climax Pos", &DRAW_CLIMAX_POS, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Anim Physics", &DRAW_ANIM_PHYSICS, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Fade|Fade in time", &FADE_IN_TIME, 0.0f, 100000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Bounce|Damage bounce speed xz", &DAMAGE_BOUNCE_SPEED_XZ, 0.0f, 100000.0f, NULL, NULL, 0, false);

    CARRY_RUN_MOVE_PARAMS.AddTweaks("Carry Run");

    xAUTOTWEAK(prefix, "Run|Min Walk Magnitude", &MIN_WALK_ANALOGMAG, 0.0f, 1.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Run|Use Minimum Magnitude", &WALK_USE_MINSPEED, 0, 1, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Glide|Damp Factor", &GLIDE_DAMP_FACTOR, 0, 1, NULL, NULL, 0, false);

    sprintf(prefix, "Player|%s|", xSceneID2Name(xglobals->sceneCur, id));

#if RAT || ROTU
    oneLinerData.AddTweaks(prefix);
#endif

    _AddMoveSpeedTweak(prefix, "Move Speeds|Normal", moveSpeedNormal);
    _AddMoveSpeedTweak(prefix, "Move Speeds|Normal Jump", moveSpeedJump);

    xAUTOTWEAK(prefix, "Move Speeds|Normal|MinimumRunTime", &minimumRunTime, -1.0f, 1000.0f, NULL, NULL, 0, false);

    _AddAnimTweak(prefix, "Animation Speeds|Walk", animWalk);
    _AddAnimTweak(prefix, "Animation Speeds|Run", animRun);

    xAUTOTWEAK(prefix, "Turn Rates|NormalTurnFactor", &normalTurnFactor, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|StoppedTurnSpeedUp", &stoppedTurnSpeedUp, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|AttackTurnFactor", &attackTurnFactor, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|AirTurnFactor", &airTurnFactor, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|FastRunTurnFactor", &FAST_RUN_TURN_FACTOR, 0.0f, 1000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Slippery|Walk Acceleration", &surfAccelWalk, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Slippery|Run Acceleration", &surfAccelRun, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Slippery|Idle Deceleration", &surfDecelIdle, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Slippery|Skid Deceleration", &surfDecelSkid, 0.0f, 10000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Move Speeds|Move Acceleration", &moveAcceleration, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Move Speeds|Move Deceleration", &moveDeceleration, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Move Speeds|Skid stop decel", &skidStopDeceleration, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Move Speeds|Skid stop time", &skidStopDecelTime, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Move Speeds|Skid stop lerp time", &skidStopLerpTime, 0.0f, 10000.0f, NULL, NULL, 0, false);

#if RAT || ROTU
    static const tweak_callback debugLightOn = { DebugLightOnCB };
    xAUTOTWEAK_BOOL(prefix, "DebugLight", &lightOn, &debugLightOn, this, 0, false);
#endif

    sprintf(prefix, "Player|%s|Combat", xSceneID2Name(xglobals->sceneCur, id));
    GetCombat()->SetupTweaks(prefix, this, GetBoneNames(), model->BoneCount);

#if RAT || ROTU
    sprintf(prefix, "Player|%s|Upgrades|", xSceneID2Name(xglobals->sceneCur, id));
    static const tweak_callback reloadUpgrades = { ReloadUpgradesCB };
    xAUTOTWEAK(prefix, "Punches", &powerUpTbl[0], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);
    xAUTOTWEAK(prefix, "Slam/Ice Glide", &powerUpTbl[1], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);
    xAUTOTWEAK(prefix, "Throw/Freeze Ray", &powerUpTbl[2], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);

    xAUTOTWEAK(prefix, "Health", &powerUpTbl[3], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);
    xAUTOTWEAK(prefix, "Nuke Capacity", &powerUpTbl[4], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);

    sprintf(prefix, "Player|%s|Inventory|", xSceneID2Name(xglobals->sceneCur, id));
    xAUTOTWEAK(prefix, "Experience Points", &expPoints, 0, 10000, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Nukes", &nukes, 0, 100, NULL, NULL, 0, false);
#endif
}
#endif

#if ROTU
bool zCommonPlayer::IsDoingNuke() const
{
    return actionManager.GetCurrentActionID() == ezCommonPlayerActions_Nuke;
}
#endif

void zCommonPlayer::Update_Motion(F32 dt)
{
    xEntMove(this, sc, dt);

#if INCREDIBLES
    xEntBoulder_ApplyForces(collis);
#else
    xEntBoulder_ApplyForces(this, collis);
#endif
}

#if RAT || ROTU
void zCommonPlayer::BoundUpdateBottomSphere(F32 radius)
{
    xVec3Copy(&bound.sph.center, &frame->mat.pos);

    bound.sph.r = radius;

    bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound.sph.r);
}

xVec3 zCommonPlayer::GetBoundOffset()
{
    xVec3 offset;
    xVec3Sub(offset, frame->mat.pos, get_bone_world_position(0));
    return offset;
}

void zCommonPlayer::BoundUpdateMidSphere(U32 chestBone, F32 radius)
{
#if RAT
    if (Get_UseMidSphere()) {
#endif
        xSphere* midSphere = &extraSpheres[numExtraSpheres];

        numExtraSpheres++;

        midSphere->center = get_bone_world_position(chestBone);
        midSphere->center += GetBoundOffset();
        midSphere->r = radius;

        if (midSphere->center.y - midSphere->r < bound.sph.center.y - bound.sph.r) {
            midSphere->center.y = midSphere->r + (bound.sph.center.y - bound.sph.r);
        }
#if RAT
    }
#endif
}

void zCommonPlayer::BoundUpdate(xVec3*)
{
    xBoundUpdate(&bound);
    QuickCullMergeExtraSpheres();
}
#endif

#if INCREDIBLES
bool zCommonPlayer::AdjustIncredimeter(F32 dt)
{
    const zAttackTableState* attack = GetCombat()->runningAttack;
    xAnimState* state = model->Anim->Single->State;
    bool continuous = true;
    if (attack && (state->Flags & AnimState_EndTransition)) {
        continuous = false;
    }

#if IN_JUL19
    if (!zCombo_GetPowerMult()) {
        powerToTake = 0.0f;
        incrediPower = 100;
        return false;
    }
#endif

    if (!zCombo_GetPowerMult()) {
        powerToTake = 0.0f;
        incrediPower = 100;
        return false;
    }

#if IN_JUL19
    if ((attack && (attack->drainRate > EPSILON || attack->drainRate < -EPSILON) && !(attack->flags & zASF_DRAIN_POWER)) ||
        gInfinitePower) {
        if (gInfinitePower) {
#else
    if ((attack && (attack->drainRate > EPSILON || attack->drainRate < -EPSILON) && !(attack->flags & zASF_DRAIN_POWER)) ||
        gCheats.incredipower) {
        if (gCheats.incredipower) {
#endif
            if (powerToTake < 0.0f) {
                powerToTake = 0.0f;
            }
            continuous = true;
            powerToTake += 15.0f * dt;
        } else {
            powerToTake -= attack->drainRate * dt;
        }

        if (-powerToTake > incrediPower) {
            incrediPower = 0;
            powerToTake = 0.0f;
            return true;
        }

        if (!continuous) {
            return false;
        }
    }

    if (powerToTake > 0.5f || powerToTake < -0.5f) {
        S32 toChange = (S16)std::floorf(0.5f + powerToTake);
        S32 newPower = incrediPower + toChange;
        if (continuous) {
            powerToTake -= toChange;
        } else {
            powerToTake = 0.0f;
        }

        if (newPower < 0) {
            incrediPower = 0;
            return true;
        }

        if (newPower > 100) {
            incrediPower = 100;
            return false;
        }

        incrediPower = newPower;
        return false;
    }

    if (!continuous) {
        powerToTake = 0.0f;
    }

    return false;
}

void zCommonPlayer::Update_Combo(F32 dt)
{
    if (globals.player.ControlOff) {
        comboWorkingInput = zATI_NONE;
#if IN_JUL19
        Set_comboDispatched(false);
        Set_comboFirst(true);
#else
        Clear_comboDispatched();
        Set_comboFirst();
#endif
        comboWaitAnimation = NULL;
        comboCurrentState = NULL;
        comboSectionStart = 0;
        comboSectionCount = 0;
        comboRunDelayTimer = 0.0f;
        comboCount = 0;
        attackAimTarget = NULL;
        extraAttackVel = 0.0f;
#if IN_JUL19
        Set_stopAiming(false);
#else
        Clear_stopAiming();
#endif
        return;
    }

    xAnimState* astate = model->Anim->Single->State;
    U32 sectionID = (astate->UserFlags >> 14) & 0x7;
    bool comboRunDelayFinished = false;
    if (sectionID == 2 && comboRunDelayTimer > 0.0f) {
        xprintf("comboRunDelayTimer = %f\n", comboRunDelayTimer);
        comboRunDelayTimer -= dt;
        if (comboRunDelayTimer <= 0.0f) {
            comboRunDelayTimer = 0.0f;
            comboRunDelayFinished = true;
#if IN_JUL19
        }
#else
        } else {
            sectionID = 1;
        }
#endif
    }

    if ((sectionID == 3 || sectionID == 6) && jumpAttackDelayTimer > 0.0f) {
        jumpAttackDelayTimer -= dt;
        if (jumpAttackDelayTimer <= 0.0f) {
            jumpAttackDelayTimer = 0.0f;
        }
    }

    if (comboCurrentState != astate || comboRunDelayFinished || (!comboSectionStart && !comboSectionCount)) {
        comboCurrentState = astate;
        attackAimTarget = NULL;
        extraAttackVel = 0.0f;
#if IN_JUL19
        Set_stopAiming(false);
#else
        Clear_stopAiming();
#endif

        if ((comboCurrentState->UserFlags & 0x20000) && comboCurrentState->CallbackData &&
            *(F32*)comboCurrentState->CallbackData > model->Anim->Single->Time) {
            sectionID = 0;
        }

        if (sectionID != 2) {
#if IN_JUL19
            if (sectionID != 0 && sectionID != 3 && sectionID != 6) {
#else
            if (sectionID != 3 && sectionID != 6) {
#endif
                comboRunDelayTimer = 0.25f;
            } else {
                comboRunDelayTimer = 0.0f;
            }
        }

        if (sectionID != 3 && sectionID != 6) {
            jumpAttackDelayTimer = 0.25f;
        }

        if (sectionID != 2 || comboRunDelayTimer <= 0.0f) {
            zAttackTableSection* section = comboSections[sectionID];
            if (!section) {
                comboSectionStart = comboSectionCount = 0;
            } else {
                comboSectionStart = section->start;
                comboSectionCount = section->count;
            }

#if IN_JUL19
            Set_comboFirst(true);
            Set_comboDispatched(false);
#else
            Set_comboFirst();
            Clear_comboDispatched();
#endif
            comboCount = 0;
            comboWaitAnimation = NULL;
        }
    }

    if (!comboWaitAnimation) {
        comboWorkingInput = zATI_NONE;
        if (AdjustIncredimeter(dt)) {
            TryDispatchAttack(zATI_NOPOWER);
        }

        if ((globals.pad0->pressed & k_XPAD_D) && AcceptInput(zATI_TAP1)) {
            comboWorkingInput = zATI_TAP1;
            TryDispatchAttack(comboWorkingInput);
        }
        if ((globals.pad0->pressed & k_XPAD_C) && AcceptInput(zATI_TAP2)) {
            comboWorkingInput = zATI_TAP2;
            TryDispatchAttack(comboWorkingInput);
        }
        if ((globals.pad0->pressed & k_XPAD_B) && AcceptInput(zATI_TAP3)) {
            comboWorkingInput = zATI_TAP3;
            TryDispatchAttack(comboWorkingInput);
        }
        if ((globals.pad0->pressed & k_XPAD_R1) && AcceptInput(zATI_TAP4)) {
            comboWorkingInput = zATI_TAP4;
            TryDispatchAttack(comboWorkingInput);
        }

        if (comboWorkingInput == zATI_NONE) {
#if IN_JUL19
            Set_comboFirst(false);
#else
            Clear_comboFirst();
#endif
        }

        if (!(globals.pad0->on & k_XPAD_D)) {
            TryDispatchAttack(zATI_REL1);
        }
        if (!(globals.pad0->on & k_XPAD_C)) {
            TryDispatchAttack(zATI_REL2);
        }
        if (!(globals.pad0->on & k_XPAD_B)) {
            TryDispatchAttack(zATI_REL3);
        }
        if (!(globals.pad0->on & k_XPAD_R1)) {
            TryDispatchAttack(zATI_REL4);
        }
    } else if (comboWaitTransition) {
        if (model->Anim->Single->Time >= comboWaitTransition->sourceTime) {
            RunAttack(comboWaitAnimation, comboWaitTransition);
            comboWaitAnimation = NULL;
        }
    } else if (jumpAttackDelayTimer <= 0.0f) {
        RunAttack(comboWaitAnimation, NULL);
        comboWaitAnimation = NULL;
    }

    if (hitTimer > 0.0f && currentHitType == eHitType_None) {
        hitTimer -= dt;
        if (hitTimer < 0.0f) {
            hitTimer = 0.0f;
            hitJuggleCount = 0;
        }
    }
}

void zCommonPlayer::Update_CriticalCollisionCheck(F32)
{
    if (!globals.player.bCheatMode) {
        xCollis bbc;
        bbc.flags = 0;

        xBox bbox = *xEnvGetBBox(globals.sceneCur->env);
        bbox.upper.y += globals.sceneCur->zen->easset->loldHeight;

        xSphereHitsBox(&bound.sph, &bbox, &bbc);
        if (!(bbc.flags & 0x11)) {
            zEntEvent(this, eEventOutOfBounds);
        }
    }

    if (!globals.player.bCheatMode && DoCriticalCollisionCheck()) {
        xRay3 ctr;
        ctr.origin = frame->oldmat.pos;
        ctr.origin.y += collisionMasterRadius;
        ctr.max_t = xVec3Normalize(&ctr.dir, &update_motion);
        ctr.min_t = 0.0f;
        ctr.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xCollis ctc;
        ctc.flags = 0;
        xRayHitsEnv(&ctr, globals.sceneCur->env, &ctc);
        if (!(ctc.flags & k_HIT_IT)) {
            xCollis* c = &collis->colls[6];
            xCollis* cend = &collis->colls[collis->idx];
            for (; c < cend; c++) {
                if (c->optr) {
                    xEnt* cent = (xEnt*)c->optr;
                    if (cent && (cent->id == HASH_SLIPDECK01 || cent->id == HASH_SLIPDECK02 ||
                                 cent->id == HASH_SLIPDECK03 || cent->id == HASH_SLIPDECK04)) {
                        xRayHitsModel(&ctr, cent->model, &ctc);
                        if (ctc.flags & k_HIT_IT) {
                            frame->mat.pos = frame->oldmat.pos;
                            return;
                        }
                    }
                }
            }
        }
    }
}

#if IN_JUL19
void zCommonPlayer::Update_Ledge(F32 dt)
{
    if (globals.player.bCheatMode) {
        return;
    }

    Update_LedgeTestEnemyAbove(dt);

    bool on_ledge_now = (xEntGetAnimFlags(this) & 0x400) != 0;
    if (ledge.inLedgeAnim != on_ledge_now) {
        if (on_ledge_now == true) {
            zCamGetDefault()->track_target();
        } else {
            zCamGetDefault()->track_ground();
        }

        ledge.inLedgeAnim = on_ledge_now;
    }

    if (ledge.delay > 0.0f) {
        Update_LedgeFlipUp(dt);
        return;
    }

    if (ledgeTimer > 0.0f) {
        ledgeTimer -= dt;
        return;
    }

    U32 animFlags = xEntGetAnimFlags(this);
    U32 animType = animFlags & 0xF;
    if (animType != 4 && animType != 7 && !(animFlags & 0x400)) {
        return;
    }

    if (animFlags & 0x2000) {
        return;
    }

    ledge.shimmyDir = 0;
    if (xEntGetAnimFlags(this) & 0x400) {
        if (globals.pad0->analog1.x < -64) {
            ledge.shimmyDir = 1;
        } else if (globals.pad0->analog1.x > 64) {
            ledge.shimmyDir = 2;
        }
    }

    ledge.allowedToMove = 0;
    ledge.landingValid = 0;
    if (xEntGetAnimFlags(this) & 0x400) {
        ledge.landingValid = LedgeTestLandingPosition(dt);
        if (!ledge.shimmyDir) {
            return;
        }
    }

    bool shimmying = ledge.shimmyDir != 0;
    xVec3 centerPos = frame->mat.pos - frame->mat.at * ledge.characterForward;
    if (shimmying) {
        centerPos -= frame->mat.up * ledge.characterHeight * 0.5f;
    }

    xVec3 horizontalDirection;
    xVec3 oldPos = frame->mat.pos;
    if (ledge.shimmyDir) {
        xVec3Copy(&horizontalDirection, &frame->mat.right);
        xVec3SMul(&horizontalDirection, &horizontalDirection,
                  dt * (ledge.shimmyDir == 1 ? ledge.shimmySpeed : -ledge.shimmySpeed));

        xVec3 up = frame->mat.up;
        xVec3SMul(&up, &up, 0.6f);
        xVec3Add(&up, &horizontalDirection, &up);
        xVec3Add(&centerPos, &centerPos, &up);
    }

    xNearFloorPoly nfpoly;
    nfpoly.box.upper.x = centerPos.x + 2.0f;
    nfpoly.box.upper.y = centerPos.y + 2.8f;
    nfpoly.box.upper.z = centerPos.z + 2.0f;
    nfpoly.box.lower.x = centerPos.x - 2.0f;
    nfpoly.box.lower.y = centerPos.y + 1.0f;
    nfpoly.box.lower.z = centerPos.z - 2.0f;
    nfpoly.floorDot = 0.866f;
    nfpoly.facingDot = -1.0f;
    nfpoly.facingVec = frame->mat.at;
    xVec3Lerp(&nfpoly.center, &nfpoly.box.upper, &nfpoly.box.lower, 0.5f);

    if (xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x26)) {
        if (!Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection)) {
            nfpoly.box.upper.x += 0.2f * frame->mat.at.x - 0.2f;
            nfpoly.box.upper.z += 0.2f * frame->mat.at.z - 0.2f;
            nfpoly.box.lower.x += 0.2f * frame->mat.at.x + 0.2f;
            nfpoly.box.lower.z += 0.2f * frame->mat.at.z + 0.2f;
            nfpoly.center.x += 0.2f * frame->mat.at.x;
            nfpoly.center.z += 0.2f * frame->mat.at.z;

            if (xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x26)) {
                Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection);
            }
        }
    }

    if (ledge_dirt_time > 0.0f) {
        if (ledge_dirt_time - dt <= 0.0f && ledge_dirt_wait < 0.0f) {
            ledge_dirt_wait = ledge_dirt_wait_time;
        }

        ledge_dirt_wait -= dt;
        if (ledge_dirt_wait < 0.0f) {
            xVec3 velocity = (frame->mat.pos - frame->oldmat.pos) / dt;
            xVec3 position = frame->mat.pos;
            position.y += ledge.characterHeight;
            position += frame->mat.at * ledge.characterForward;
            position += frame->mat.right * ledge_dirt_offset;
            zNPC::light_dust::emit(position, g_Y3, ledge_dirt_emit_remaining1, velocity, dt, &ledge_dirt_config);

            position -= frame->mat.right * ledge_dirt_offset * 2.0f;
            zNPC::light_dust::emit(position, g_Y3, ledge_dirt_emit_remaining2, velocity, dt, &ledge_dirt_config);
        }
    }

    ledge_dirt_time -= dt;
    if (!ledge.allowedToMove) {
        frame->mat.pos = oldPos;
    }
}

void zCommonPlayer::Update_LedgeFlipUp(F32 dt)
{
    F32 time = ledge.delay + dt;
    if (dt > ledge.flipUpTime - ledge.delay) {
        ledge.delay = 0.0f;
    } else {
        ledge.delay = time;
    }

    F32 t = MIN(time, ledge.flipUpTime) / ledge.flipUpTime;
    F32 forward = ledge.characterForward * t;
    ledge.flipUpForward = ledge.characterForward - forward;

    if (ledgeUpTranCount) {
        xStricmp(model->Anim->Single->State->Name, "LedgeUp01");

        xVec3 dir;
        xVec3Sub(dir, ledge.grab_position, ledge.startPos);
        F32 len = xsqrt(dir.x * dir.x + dir.z * dir.z);
        dir.x /= len;
        dir.z /= len;

        t *= ledgeUpTranCount - 1;
        F32 frac = std::floorf(t);
        S32 i = frac;
        frac = t - frac;
        if (i >= ledgeUpTranCount - 1) {
            frac = 1.0f;
            i--;
        }

        xVec3 tran;
        xVec3Lerp(&tran, &ledgeUpTran[i], &ledgeUpTran[i + 1], frac);
        tran.z += forward;
        tran -= ledgeIdleTran;

        xVec3 offset;
        xMat3x3RotateVec(offset, ledge.playerToLedge, tran);
        xVec3Add(frame->mat.pos, ledge.flipUpStart, offset);
    } else {
        xVec3Lerp(&frame->mat.pos, &ledge.startPos, &ledge.landPos, t);
        frame->mat.pos.y += isin(M_PI * t);
    }

    frame->vel.x = 0.0f;
    frame->vel.y = 0.0f;
    frame->vel.z = 0.0f;

    F32 turn = MIN(time / ledge.turnTime, 1.0f);
    frame->rot.angle = ledge.startYaw + turn * (ledge.endYaw - ledge.startYaw);
    xMat3x3Rot(&frame->mat, &frame->rot.axis, frame->rot.angle);
}

bool zCommonPlayer::Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3& horizontalDirection)
{
    xSurface* surface = nfpoly.optr ? nfpoly.mptr->Surf : zSurfaceGetSurface(nfpoly.oid);
    if (!surface || !(((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
        return false;
    }

    S32 firstPoint = nfpoly.nearedge % 3;
    S32 secondPoint = (firstPoint + 1) % 3;
    S32 thirdPoint = (secondPoint + 1) % 3;

    xVec3 closestEdge;
    xVec3Sub(&closestEdge, &nfpoly.vert[firstPoint], &nfpoly.vert[secondPoint]);
    xVec3Normalize(&closestEdge, &closestEdge);

    xVec3 up = { 0.0f, 1.0f, 0.0f };
    xVec3Cross(&ledge.playerToLedge, &closestEdge, &up);

    F32 neardx = nfpoly.nearpt.x - centerPos.x, neardz = nfpoly.nearpt.z - centerPos.z;
    F32 nearmag = xsqrt(xsqr(neardx) + xsqr(neardz));
    if (nearmag > 0.0000001f && (neardx * nfpoly.facingVec.x + neardz * nfpoly.facingVec.z) / nearmag > 0.2588f) {
        S32 start = 0, end = 3;
        if (ledge.shimmyDir == 1) {
            start = 1;
        } else if (ledge.shimmyDir == 2) {
            end = 2;
        }

        xVec3 right_offset = up.cross(ledge.playerToLedge);
        right_offset.safe_normalize(frame->mat.right);

        bool failed = false;
        for (S32 i = start; !failed && i < end; i++) {
            xRay3 groundray;
            xCollis groundcoll;
            groundray.origin.x = centerPos.x;
            groundray.origin.y = centerPos.y + ledge.characterHeight;
            groundray.origin.z = centerPos.z;
            groundray.origin += ledge.playerToLedge * ledge.characterForward;
            right_offset *= (i - 1) * bound.sph.r;
            groundray.origin += right_offset;
            groundray.dir.x = 0.0f;
            groundray.dir.y = -1.0f;
            groundray.dir.z = 0.0f;
            groundray.min_t = 0.0f;
            groundray.max_t = 0.1f + 2.6f;
            groundray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

            groundcoll.flags = 0;
            groundcoll.dist = HUGE;
            groundcoll.optr = NULL;
            groundcoll.mptr = NULL;

            xRayHitsSceneFlags(sc, &groundray, &groundcoll, 0x10, 0x26);

            if (groundcoll.dist < HUGE) {
                failed = true;
            }
        }

        if (failed) {
            return true;
        }

        xVec3 point = nfpoly.nearpt;
        right_offset = nfpoly.vert[secondPoint] - nfpoly.vert[firstPoint];
        right_offset.safe_normalize(frame->mat.right);
        right_offset *= 0.4f;

        xVec3 box_width = { 0.1f, 0.1f, 0.1f };
        nfpoly.box.upper = point + right_offset + box_width;
        nfpoly.box.lower = point + right_offset - box_width;
        nfpoly.floorDot = 0.866f;
        nfpoly.facingDot = -1.0f;
        nfpoly.facingVec = frame->mat.at;
        xVec3Lerp(&nfpoly.center, &nfpoly.box.upper, &nfpoly.box.lower, 0.5f);

        if (!xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x26)) {
            return true;
        }

        surface = nfpoly.optr ? nfpoly.mptr->Surf : zSurfaceGetSurface(nfpoly.oid);
        if (!surface || !(((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
            return true;
        }

        nfpoly.box.upper = point - right_offset + box_width;
        nfpoly.box.lower = point - right_offset - box_width;
        nfpoly.floorDot = 0.866f;
        nfpoly.facingDot = -1.0f;
        nfpoly.facingVec = frame->mat.at;
        xVec3Lerp(&nfpoly.center, &nfpoly.box.upper, &nfpoly.box.lower, 0.5f);

        if (!xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x26)) {
            return true;
        }

        surface = nfpoly.optr ? nfpoly.mptr->Surf : zSurfaceGetSurface(nfpoly.oid);
        if (!surface || !(((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE)) {
            return true;
        }

        xVec3AddScaled(ledge.landPos, nfpoly.nearpt, ledge.playerToLedge, ledgeUpForward);
        ledge.startPos = *xEntGetPos(this);
        ledge.grab_position = point;
        ledge.endYaw = xatan2(ledge.playerToLedge.x, ledge.playerToLedge.z);

        xVec3 toFirst, toSecond, toThird;
        xVec3Sub(&toFirst, &nfpoly.vert[firstPoint], &centerPos);
        xVec3Sub(&toSecond, &nfpoly.vert[secondPoint], &centerPos);
        xVec3Sub(&toThird, &nfpoly.vert[thirdPoint], &centerPos);

        S32 count = (xsignbit(xVec3Dot(&toFirst, &ledge.playerToLedge))) +
                    (xsignbit(xVec3Dot(&toSecond, &ledge.playerToLedge))) +
                    (xsignbit(xVec3Dot(&toThird, &ledge.playerToLedge)));

        if (count != 0 && count != 3) {
            return true;
        }

        if (count > 0) {
            xVec3Sub(&ledge.playerToLedge, &g_O3, &ledge.playerToLedge);
        }

        ledge.foundValidLedge = 1;
        ledge.allowedToMove = ledge.shimmyDir != 0;
        if (ledge.shimmyDir) {
            frame->mode |= k_XENT_SET_POS;
            frame->mat.pos += horizontalDirection;
            if (ledge_dirt_time <= 0.0f) {
                ledge_dirt_time = ledge_dirt_drop_time;
            }
        }

        return true;
    }

    return false;
}
#endif
#endif

#if IN_JUL19
void zCommonPlayer::Update_CommonTimers(F32 dt)
#else
void zCommonPlayer::Update_CommonTimers(F32)
#endif
{
#if IN_JUL19
    if (globals.player.ControlOffTimer > 0.0f) {
        globals.player.ControlOffTimer -= dt;
        if (globals.player.ControlOffTimer < 0.0f)
            globals.player.ControlOffTimer = 0.0f;
    }
#endif
}

void zCommonPlayer::EGenUpdate(F32)
{
    zScene* sc = globals.sceneCur;
    for (S32 i = 0; i < sc->baseCount[eBaseTypeEGenerator]; i++) {
        zEGenerator* eg = &((zEGenerator*)sc->baseList[eBaseTypeEGenerator])[i];
        if (eg->flags & 0x1) {
            xIsect isx;
            xLine3VecDist2(&eg->src_pos, &eg->dst_pos, &bound.sph.center, &isx);
            F32 ra = bound.sph.r;
            if (isx.dist < xsqr(ra) + 2.0f * ra * 0.1f + xsqr(0.1f)) {
                Damage(zCombatDamageInfo(eg, 1, zHS_EXPLOSION, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
            }
        }
    }
}

#if INCREDIBLES
void zCommonPlayer::BeginUpdate(F32 dt)
{
    Update_FlyCheatMode(dt);
    zPlayer::BeginUpdate(dt);

#if !IN_JUL19
    xEntDriveUpdate(GetDrive(), sc, dt);

    BoundUpdate((xVec3*)&model->Mat->pos);
#endif

    Update_Motion(dt);

    xVec3Sub(&update_motion, &frame->mat.pos, &frame->oldmat.pos);
    UpdatePlayerDrive(dt);
#if IN_JUL19
    xEntDriveUpdate(GetDrive(), sc, dt);
#endif

#if IN_JUL19
    if (!(globals.player.SlideTrackSliding & 0x2)) {
        Update_CriticalCollisionCheck(dt);
    }
#else
    Update_CriticalCollisionCheck(dt);
#endif
}
#else
void zCommonPlayer::BeginUpdate(F32 dt)
{
#if RAT
    contextManager.BeginUpdate(this, dt);
    zPlayer::BeginUpdate(dt);
#else
    actionManager.BeginUpdate(dt);
#endif
}
#endif

#if RAT || ROTU
void zCommonPlayer::DefaultBeginUpdate(F32 dt)
{
    Update_FlyCheatMode(dt);
#if RAT
    zPlayer::DefaultBeginUpdate(dt);
#else
    zPlayer::BeginUpdate(dt);
#endif

    xEntDriveUpdate(GetDrive(), sc, dt);

    BoundUpdate((xVec3*)&model->Mat->pos);

    Update_Motion(dt);

    xVec3Sub(&update_motion, &frame->mat.pos, &frame->oldmat.pos);
    UpdatePlayerDrive(dt);

    xASSERT_FMT_L(3019, collis->idx <= k_XENT_MAX_COLL, "The collision index is off, which could potentially cause a bad array access. Please fix this immediately!");
}
#endif

void zCommonPlayer::Update_Camera(F32)
{
#if INCREDIBLES
    F32 offset = 0.0f;
    if (Get_nearEnemy()) {
        offset = 1.5f;
    }
    zCamGetDefault()->set_rest_distance_offset(offset);

    zCamPlayer* cam = zCamGetDefault();
    if (Get_upCloseAndPersonal()) {
        if (idleAnimationTimer < 2.0f) {
            cam->set_rest_dist(cam->get_rest_dist_default(), true, 0.0f);
#if IN_JUL19
            Set_upCloseAndPersonal(false);
#else
            Clear_upCloseAndPersonal();
#endif
        }
    } else if (idleAnimationTimer >= 2.0f) {
        cam->set_rest_dist(3.5f, false, 5.0f);
#if IN_JUL19
        Set_upCloseAndPersonal(true);
#else
        Set_upCloseAndPersonal();
#endif
    }
#endif
}

#if INCREDIBLES
void zCommonPlayer::Update_TurretState(F32 dt)
{
    if (turret) {
        if (!zTurret_Update(turret, dt)) {
            return;
        }
    }
}

#if IN_JUL19
namespace {
void box_from_spheres(xBox& box, const xSphere** spheres, S32 spheres_size)
{
    const xSphere** end_spheres = spheres + spheres_size;

    box.lower.x = spheres[0]->center.x - spheres[0]->r;
    box.lower.y = spheres[0]->center.y - spheres[0]->r;
    box.lower.z = spheres[0]->center.z - spheres[0]->r;
    box.upper.x = spheres[0]->center.x + spheres[0]->r;
    box.upper.y = spheres[0]->center.y + spheres[0]->r;
    box.upper.z = spheres[0]->center.z + spheres[0]->r;

    for (++spheres; spheres != end_spheres; ++spheres) {
        if (box.lower.x > (*spheres)->center.x - (*spheres)->r)
            box.lower.x = (*spheres)->center.x - (*spheres)->r;
        else if (box.upper.x < (*spheres)->center.x + (*spheres)->r)
            box.upper.x = (*spheres)->center.x + (*spheres)->r;
        if (box.lower.y > (*spheres)->center.y - (*spheres)->r)
            box.lower.y = (*spheres)->center.y - (*spheres)->r;
        else if (box.upper.y < (*spheres)->center.y + (*spheres)->r)
            box.upper.y = (*spheres)->center.y + (*spheres)->r;
        if (box.lower.z > (*spheres)->center.z - (*spheres)->r)
            box.lower.z = (*spheres)->center.z - (*spheres)->r;
        else if (box.upper.z < (*spheres)->center.z + (*spheres)->r)
            box.upper.z = (*spheres)->center.z + (*spheres)->r;
    }
}
} // namespace
#endif
#endif

xVec3 zCommonPlayer::get_target()
{
#if INCREDIBLES
    if (turret) {
        return *xEntGetCenter(turret->gunEnt);
    }
#endif

    if (numExtraSpheres > 0) {
        xVec3 target = extraSpheres[0].center;
#if IN_JUL19
        if (xEntGetAnimFlags(this) & 0x400) {
            target += frame->mat.at * ledge.characterForward;
        }
#endif
        return target;
    }

    return *xEntGetCenter(this);
}

#if IN_JUL19
void zCommonPlayer::Update_MiscDamage(F32)
{
    xSphere* spheres[MAX_EXTRA_SPHERES + 1];
    S32 spheres_size = GetCollisionSpheres((const xSphere**)spheres);

    xBox box;
    box_from_spheres(box, (const xSphere**)spheres, spheres_size);

    zTransient::damage_result hits[32];
    S32 hits_found = zTransient::check_damage(hits, box, 32, k_XENT_COLLTYPE_PC, k_ZTRANSIENT_TYPE_ALL);

    zTransient::damage_result* hit = hits;
    zTransient::damage_result* end_hit = hit + hits_found;
    for (; hit != end_hit; ++hit) {
        const xSphere** o = (const xSphere**)spheres;
        const xSphere** endo = o + spheres_size;
        for (; o != endo; ++o) {
            if (xSphereHitsBound((*o)->center, (*o)->r, hit->bound))
                break;
        }
        if (o == endo) {
            continue;
        }

        const xVec3& hitcenter = *xBoundCenter(&hit->bound);
        xVec3 hitdir = { 0.0f, 0.0f, 0.0f };
        xVec3SubMacro(&hitdir, &(*o)->center, &hitcenter);
        hitdir.up_normalize();

        zCombatDamageInfo info;
        info.from = NULL;
        info.damage = hit->damage;
        info.source = hit->source;
        info.target = zHT_GENERAL;
        info.knockback.x = hitdir.x * hit->knockback;
        info.knockback.y = hitdir.y * hit->knockback;
        info.knockback.z = hitdir.z * hit->knockback;
        info.hitLocation.x = (*o)->center.x - hitdir.x * (*o)->r;
        info.hitLocation.y = (*o)->center.y - hitdir.y * (*o)->r;
        info.hitLocation.z = (*o)->center.z - hitdir.z * (*o)->r;
        Damage(info);
    }
}
#endif

#if INCREDIBLES
void zCommonPlayer::ApplyAnimPhysics(F32 dt)
#else
void zCommonPlayer::ApplyAnimPhysics(F32)
#endif
{
#if INCREDIBLES
    xVec3 newLeftFoot;
    xVec3 newRightFoot;
    xVec3 disp;
    GetBonePos(&newLeftFoot, leftFoot.bone, &leftFoot.offset, (xMat4x3*)model->Mat);
    GetBonePos(&newRightFoot, rightFoot.bone, &rightFoot.offset, (xMat4x3*)model->Mat);

    if (model->Anim->Single->Tran) {
        bool lockLeft = model->Anim->Single->Tran->Flags & 0x100;
        bool lockRight = model->Anim->Single->Tran->Flags & 0x200;
        if (lockLeft) {
            xVec3Sub(&disp, &leftFoot.lockPos, &newLeftFoot);
            xVec3AddTo(frame->setDpos(), disp);
        } else if (lockRight) {
            xVec3Sub(&disp, &rightFoot.lockPos, &newRightFoot);
            xVec3AddTo(frame->setDpos(), disp);
        } else {
            xVec3Copy(&leftFoot.lockPos, &newLeftFoot);
            xVec3Copy(&rightFoot.lockPos, &newRightFoot);
        }
    } else {
        xVec3Copy(&leftFoot.lockPos, &newLeftFoot);
        xVec3Copy(&rightFoot.lockPos, &newRightFoot);
    }
#endif

    if (model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY) {
#if IN_JUL19
        SetJump(NULL);
#elif !RAT
        if (GetJump()) {
            SetJump(NULL);
        }
#endif

        frame->vel.y = 0.0f;
    }

    if (model->Anim->Single->SingleFlags & AnimSingle_PhysDisp) {
        F32 yawDisp = model->Anim->Single->YawDisp;
        if (yawDisp != 0.0f) {
#if INCREDIBLES
            xMat3x3 rot;
            xMat3x3RotY(&rot, yawDisp);
            xMat3x3Mul(&frame->mat, &rot, &frame->mat);
#else
            frame->drot.angle = yawDisp;
            frame->mode |= k_XENT_SET_DROT;
#endif
        }

        xVec3 disp;
        xMat3x3RMulVec(&disp, &frame->mat, &model->Anim->Single->PhysDisp);
        xVec3AddTo(frame->setDpos(), disp);

        xVec3Init(&model->Anim->Single->PhysDisp, 0.0f, 0.0f, 0.0f);
        model->Anim->Single->YawDisp = 0.0f;
        model->Anim->Single->SingleFlags &= ~AnimSingle_PhysDisp;

#if !ROTU
        if (DRAW_ANIM_PHYSICS) {
            xAnimSingle* single = model->Anim->Single;
            xAnimState* state = single->State;
            F32 time = 0.0f;
            xVec3 initPos, currPos, lastPos;
            F32 yaw;
            xMat3x3 rot;

            if (state->Data->PhysicsData) {
                xAnimPhysicsEval(state->Data->PhysicsData, single->Time, &initPos, &yaw);

                if (yaw != 0.0f) {
                    xMat3x3RotY(&rot, -yaw);
                    xMat3x3Mul(&rot, &rot, &frame->mat);
                } else {
                    xMat3x3Copy(&rot, &frame->mat);
                }

                xMat3x3RMulVec(&initPos, &rot, &initPos);
                xVec3Inv(&initPos, &initPos);
                xVec3AddTo(initPos, frame->mat.pos);
                xVec3AddTo(initPos, frame->getDpos());
                lastPos = initPos;

                xDrawSetColor(g_RED);
                while (time < state->Data->Duration) {
                    time += 0.008f;
                    xAnimPhysicsEval(state->Data->PhysicsData, time, &currPos, &yaw);
                    xMat3x3RMulVec(&currPos, &rot, &currPos);
                    xVec3AddTo(&currPos, &initPos);
                    xDrawLine(&lastPos, &currPos);
                    xVec3Copy(&lastPos, &currPos);
                }

                xVec3* table = state->Data->PhysicsData->tranTable;
                S32 count = state->Data->PhysicsData->tranCount;
                xVec3* finalPos = &table[count - 1];
                xprintf("AnimPhysics -> (%4.2f, %4.2f, %4.2f)\n", finalPos->x, finalPos->y, finalPos->z);
            }
        }
#endif
    }

#if INCREDIBLES
    if (extraAttackVel > 0.00001f) {
        xVec3AddScaled(&frame->dpos, &frame->mat.at, extraAttackVel * dt);
    }
#endif
}

#if INCREDIBLES
void zCommonPlayer::RemoveEntryADEFs(zAttackTableEntry* entry, zAttackTableEntry* entryTable, xAnimState* fromState)
{
    if (!entry->count) {
        return;
    }

    U16 entryCount = entry->count;
    entry->count = 0;
    S32 startEntry = entry->start;
    S32 i = startEntry + entryCount - 1;
    U16 priority = 2000;
    while (i >= startEntry) {
        zAttackTableEntry* currEntry = &entryTable[i];
        xAnimState* toState = currEntry->animationState;
        if (currEntry->input != zATI_ADEF) {
            RemoveEntryADEFs(currEntry, entryTable, toState);
            i--;
            continue;
        }

        entryCount = i - startEntry;

        U32 tFlags = AnimTransition_HoldSpeed | AnimTransition_Default;
        U32 userFlags = (startEntry << 16) | i;
        F32 destTime = 0.0f;
        F32 blendTime;

        zAttackTableTransition* transition = NULL;
        for (S32 j = 0; j < currEntry->animationCount; j++) {
            zAttackTableTransition* tranCurr = &comboTransitions[currEntry->animationStart + j];
            if (tranCurr->sourceState == fromState->ID) {
                transition = tranCurr;
                break;
            }
        }

        if (transition) {
            blendTime = transition->blendTime;
            destTime = transition->destinationTime;
        } else {
            blendTime = 0.05f;
        }

        if (transition) {
            if (transition->flags & 0x2) {
                tFlags |= 0x100;
            } else if (transition->flags & 0x4) {
                tFlags |= 0x200;
            }

            if (transition->flags & 0x8) {
                tFlags |= AnimTransition_TimeKeep;
            } else if (transition->flags & 0x10) {
                tFlags |= AnimTransition_TimeScale;
            } else if (transition->flags & 0x20) {
                tFlags |= AnimTransition_TimeReverse;
            }
        }

        xAnimTableNewTransition(model->Anim->Table, fromState->Name, toState->Name, anAttackTableCheck,
                                anAttackTableCB, tFlags, userFlags, 0.0f, destTime, priority, 0, blendTime);
        RemoveEntryADEFs(currEntry, entryTable, toState);
        priority++;
        i--;
    }

    entry->count = entryCount;
}

void zCommonPlayer::RemoveSectionADEFs(zAttackTableSection* section, zAttackTableEntry* entryTable)
{
    S32 end = section->start + section->count;
    for (S32 i = section->start; i < end; i++) {
        RemoveEntryADEFs(&entryTable[i], entryTable, entryTable[i].animationState);
    }
}

void zCommonPlayer::Init_AttackTable()
{
    U16 entryCount = 0;
    U16 sectionCount = 0;
    zAttackTableSection* sections = NULL;

#if IN_JUL19
    ledge_dirt_drop_time = 0.1f;
    ledge_dirt_offset = 0.5f;
    ledge_dirt_wait_time = 0.5f;
#endif
    comboEntries = NULL;
    comboTransitions = NULL;
    attackTableStates = NULL;
    attackTableStateCount = 0;

    zAttackTableAsset* attackAsset = (zAttackTableAsset*)xSTFindAsset(0x34112821); // xStrHash("player_attack_table")
    if (attackAsset) {
        sectionCount = attackAsset->sectionCount;
        sections = (zAttackTableSection*)(attackAsset + 1);
        entryCount = attackAsset->entryCount;
        attackTableStateCount = attackAsset->stateCount;
        comboEntries = (zAttackTableEntry*)(sections + sectionCount);
        comboTransitions = (zAttackTableTransition*)(comboEntries + entryCount);
        attackTableStates = (zAttackTableState*)(comboTransitions + attackAsset->transitionCount);
    } else {
        printf("WARNING: COMMON PLAYER HAS NO ATTACK TABLE. THIS WILL BE AN ASSERTION SOON\n");
    }

    for (S32 i = 0; i < entryCount; i++) {
        comboEntries[i].animationState = xAnimTableGetStateID(model->Anim->Table, comboEntries[i].animationStateID);
    }

    for (S32 i = 0; i < attackTableStateCount; i++) {
        zAttackTableState* attackState = &attackTableStates[i];
        xAnimState* animState = xAnimTableGetStateID(model->Anim->Table, attackState->state);
        if (attackState->climaxOffset.x == 0.0f && attackState->climaxOffset.y == 0.0f &&
            attackState->climaxOffset.z == 0.0f && attackState->climaxTime > 0.0f && animState) {
            xVec3 tempPositions[64];
            xQuat tempQuats[64];
            xMat4x3 tempMats[64];
            xAnimFileEval(animState->Data, attackState->climaxTime, NULL, 0, tempPositions, tempQuats);
            iModelAnimMatrices(model->Data, tempQuats, tempPositions, (RwMatrix*)tempMats);

            U32 bone = attackState->hitBone[0].bone;
            xMat3x3RMulVec(&attackState->climaxOffset, &tempMats[bone], &attackState->hitBone[0].boneOffset);
            xVec3AddTo(&attackState->climaxOffset, &tempMats[bone].pos);
            attackState->flags |= 0x8;
        } else if (attackState->climaxOffset.x != 0.0f || attackState->climaxOffset.y != 0.0f ||
                   attackState->climaxOffset.z != 0.0f) {
            attackState->flags |= 0x8;
        }
    }

    comboSections[0] = NULL;
    for (S32 i = 1; i < 8; i++) {
        comboSections[i] = NULL;
        const char* sectionName = GetComboSection(i);
        if (sectionName) {
            U32 sectionID = xStrHash(sectionName);
            bool found = false;
            for (S32 j = 0; j < sectionCount; j++) {
                if (sectionID == sections[j].section) {
                    comboSections[i] = &sections[j];
                    found = true;
                    break;
                }
            }

            if (!found) {
                printf("WARNING: combo section %s not found in file\n", sectionName);
            }
        }
    }

    for (S32 i = 0; i < sectionCount; i++) {
        RemoveSectionADEFs(&sections[i], comboEntries);
    }
}

void zCommonPlayer::Init_Combat()
{
    user_data = xMEMALLOC(sizeof(zCombat), 0, eMemMgrTag_Player, 0);
    zCombat* combat = GetCombat();

    combat->Init(GetHierarchyBoundInitData(), GetHierarchyMasterRadius(), attackTableStates, attackTableStateCount,
                 defaultMaxHitpoints, "Player", GetBoneNames(), -1, 1.0f);

    combat->envCollisionCB = envCollisionCB;
}
#endif

#if RAT || ROTU
void zCommonPlayer::InitCombat(zCombatAttack* attackTableStates, U16 attackTableStateCount)
{
    if (attackTableStates) {
        zAnimCacheCreateData(attackTableStates, attackTableStateCount, model->Anim);
    }

    user_data = xMEMALLOC_L(sizeof(zCombat), 0, eMemMgrTag_Player, 0, 3225);
    zCombat* combat = GetCombat();

#if RAT
    combat->Setup(GetHierarchyBoundInitData(), 0);
#endif
    combat->Init(GetHierarchyBoundInitData(), GetHierarchyMasterRadius(), attackTableStates,
                 attackTableStateCount,
#if RAT
                 HIT_POINT_LEVEL[powerUpTbl[3]], 1.0f, "Player", GetBoneNames(), -1);
#else
                 HIT_POINT_LEVEL[powerUpTbl[3]], "Player", GetBoneNames(), -1, 1.0f);
#endif

    combat->envCollisionCB = envCollisionCB;
}
#endif

#if DEBUG || RELEASE
void zCommonPlayer::DrawBounds() const
{
    if (Get_collisionOn())
        xDrawSetColor(0, 0, 255);
    else
        xDrawSetColor(0, 255, 0);

#if RAT
    if (Get_useBaseSphere()) {
        xDrawSphere(&bound.sph);
    }
#endif

    xDrawSetColor(g_MAGENTA);
    for (S32 i = 0; i < numExtraSpheres; i++)
        xDrawSphere(&extraSpheres[i]);
}
#endif

#if IN_JUL19
void zCommonPlayer::Init_Ledge()
{
    xAnimState* idle = xAnimTableGetState(model->Anim->Table, "Idle01");
    xAnimState* state = xAnimTableGetState(model->Anim->Table, "LedgeUp01");

    xVec3 tran[64];
    xQuat quat[64];
    iAnimEval(idle->Data->RawData[0], 0.0f, 0, tran, quat);
    ledgeIdleTran = tran[1];

    if (state && !(state->UserFlags & 0x40000000)) {
        if (!((iAnimSKBHeader*)state->Data->RawData[0])->ExtractedData) {
            ledgeUpTranCount = _iAnimSKBExtractTranslate((iAnimSKBHeader*)state->Data->RawData[0], 1, ledgeUpTran, 120);
            ledgeUpForward = ledgeUpTran[ledgeUpTranCount - 1].z;
            _iAnimSKBAdjustTranslate((iAnimSKBHeader*)state->Data->RawData[0], 1, (F32*)&tran[1], (F32*)&tran[1]);
            ((iAnimSKBHeader*)state->Data->RawData[0])->ExtractedData = &ledgeIdleTran;
        }
        state->Data->FileFlags &= ~0x777;
        xAnimFileSetTime(state->Data, state->Data->Duration, state->Data->TimeOffset);
        ledge.flipUpTime = state->Data->Duration / state->Speed;
    } else {
        ledge.flipUpTime = 0.5f;
        ledgeUpTranCount = 0;
        ledgeUpForward = 0.1f;
    }

    ledgeTimer = 0.0f;
    ledge.turnTime = 0.2f;
    ledge.delay = 0.0f;
    ledge.foundValidLedge = false;
    xVec3Init(ledge.startPos, 0.0f, 0.0f, 0.0f);
    xVec3Init(ledge.landPos, 0.0f, 0.0f, 0.0f);
    ledge.shimmyDir = 0;
    ledge.allowedToMove = false;
    ledge.inLedgeAnim = false;
}
#endif

#if !RAT
const char* zCommonPlayer::GetComboSection(S32 section) const
{
    const char* sections[5] = { NULL, "Basic", "Run", "Jump", NULL };
    if (section < 5) {
        return sections[section];
    }

    return NULL;
}
#endif

#if INCREDIBLES
bool zCommonPlayer::TryDispatchAttack(zAttackTableInput input)
{
    U16 flags = GetAttackFlags();
    xAnimSingle* single = model->Anim->Single;
    U32 sectionID = (single->State->UserFlags >> 14) & 0x7;

    for (S32 i = 0; i < comboSectionCount; i++) {
        zAttackTableEntry* entry = comboEntries + comboSectionStart + i;
        if (entry->input == input && incrediPower >= entry->power && single->Time >= entry->startTime &&
            (entry->onFlags & flags) == entry->onFlags && (entry->offFlags & ~flags) == entry->offFlags) {
            comboWaitTransition = NULL;
            for (S32 i = 0; i < entry->animationCount; i++) {
                zAttackTableTransition* transition = &comboTransitions[entry->animationStart + i];
                if (transition->sourceState == model->Anim->Single->State->ID) {
                    comboWaitTransition = transition;
                    break;
                }
            }

            if (sectionID == 3 || sectionID == 6) {
                jump* jumpToStop = GetJump();
                if (jumpToStop) {
                    jumpToStop->StopInfluence();
                }
            }

            if (comboWaitTransition) {
                if (single->Time < comboWaitTransition->sourceTime || single->Time < comboWaitTransition->throughTime) {
                    comboWaitAnimation = entry;
                    return true;
                }

                if (input >= zATI_TAP1 && input <= zATI_TAP4) {
                    continue;
                }
            } else if (jumpAttackDelayTimer > 0.0f && (sectionID == 3 || sectionID == 6)) {
                comboWaitAnimation = entry;
                return true;
            }

            comboWaitAnimation = NULL;
            RunAttack(entry, comboWaitTransition);
            return true;
        }
    }

    return false;
}

void zCommonPlayer::RunAttack(zAttackTableEntry* entry, const zAttackTableTransition* transitionInfo)
{
#if IN_JUL19
    if (!gInfinitePower) {
        incrediPower -= entry->power;
    }

    if (entry->power) {
        Set_usingPower(true);
    } else {
        Set_usingPower(false);
    }
#endif

    xAnimTransition* transition = xAnimTempTransitionAlloc();
    transition->Dest = entry->animationState;

    if (transitionInfo && transitionInfo->blendTime != 0.0f) {
        transition->BlendRecip = 1.0f / transitionInfo->blendTime;
    } else if (!transitionInfo) {
        transition->BlendRecip = 20.0f;
    }

    if (transitionInfo) {
        transition->DestTime = transitionInfo->destinationTime;
    }

    transition->Flags |= AnimTransition_HoldSpeed;

    if (transitionInfo) {
        if (transitionInfo->flags & 0x2) {
            transition->Flags |= 0x100;
        } else if (transitionInfo->flags & 0x4) {
            transition->Flags |= 0x200;
        }

        if (transitionInfo->flags & 0x8) {
            transition->Flags |= AnimTransition_TimeKeep;
        } else if (transitionInfo->flags & 0x10) {
            transition->Flags |= AnimTransition_TimeScale;
        } else if (transitionInfo->flags & 0x20) {
            transition->Flags |= AnimTransition_TimeReverse;
        }
    }

    if (transitionInfo) {
        if (transitionInfo->flags & 0x2) {
            transition->Flags |= 0x100;
        } else if (transitionInfo->flags & 0x4) {
            transition->Flags |= 0x200;
        }

        if (transitionInfo->flags & 0x8) {
            transition->Flags |= AnimTransition_TimeKeep;
        } else if (transitionInfo->flags & 0x10) {
            transition->Flags |= AnimTransition_TimeScale;
        } else if (transitionInfo->flags & 0x20) {
            transition->Flags |= AnimTransition_TimeReverse;
        }
    }

    xAnimPlayStartTransition(model->Anim, transition);
    RunAttackFinish(entry);
}

void zCommonPlayer::RunAttackFinish(zAttackTableEntry* entry)
{
#if !IN_JUL19
    if (!gCheats.incredipower) {
        incrediPower -= entry->power;
    }

    if (entry->power) {
        Set_usingPower();
    } else {
        Clear_usingPower();
    }

    stats::add("Calories", 3.0f + entry->power);
#endif

    comboSectionStart = entry->start;
    comboSectionCount = entry->count;
    comboCurrentState = entry->animationState;

    PadAnalog* pad = &globals.pad0->analog1;
    if (!(entry->animationState->UserFlags & 0x2000) && !Get_comboFirst()) {
        if (pad->x < -globals.player.g.AnalogMin || pad->x > globals.player.g.AnalogMin ||
            pad->y < -globals.player.g.AnalogMin || pad->y > globals.player.g.AnalogMin) {
            F32 angle = xatan2(-globals.pad0->analog1.x, -globals.pad0->analog1.y);
            SetTurnToFace(xClampAngle0_2PI(xatan2(zCamGetMatrix().right.x, -zCamGetMatrix().right.z) - angle), 15.0f,
                          false);
        }
    }

    comboCount++;
    attackAimTarget = NULL;
    extraAttackVel = 0.0f;
#if IN_JUL19
    Set_stopAiming(false);
#else
    Clear_stopAiming();
#endif
}

#if !DEBUG && !RELEASE
DECOMP_FORCEACTIVE("%s|%d", "|Power Required", "|Minimum Time Offset", "|Input", "|On Flags", "|Off Flags",
                   (void(*)(const char*, const U8*, U8, U8, const tweak_callback*, void*, U32))xDebugAddTweak)
#endif

U16 zCommonPlayer::GetAttackFlags() const
{
    return GetCombat()->hitObjectCount ? 1 : 0;
}

#if IN_JUL19
bool zCommonPlayer::LedgeMove(F32 dt)
{
    xEntTurnToFace(this, &ledge.playerToLedge, 10.0f, dt);
    frame->setDpos().assign(0.0f);
    frame->dvel.assign(0.0f);
    frame->vel.assign(0.0f);

    if (ledge.delay > 0.0f) {
        return false;
    }

    xVec3 dest = ledge.grab_position;
    dest.y -= ledge.characterHeight;
    xVec3 diff = ledge.playerToLedge * ledge.characterForward;
    dest -= diff;

    xVec3 working = dest - frame->mat.pos;
    F32 len = xsqrt(working.length2());
    F32 maxSpeed = 15.0f * dt;
    if (len > maxSpeed) {
        working *= maxSpeed / len;
        frame->mat.pos += working;
    } else {
        frame->mat.pos = dest;
    }
    frame->mode |= k_XENT_SET_POS;
    return len > 0.00001f;
}

void zCommonPlayer::LedgeTestEnemyAboveNone()
{
    if (ledge_grab_entity) {
        ledge_grab_entity = NULL;
        zReticle_ActiveOff();
    }
}

void zCommonPlayer::LedgeTestEnemyAbove(xEnt* enemy)
{
    if (ledge_grab_entity) {
        if (enemy == ledge_grab_entity) {
            xVec3 pos = enemy->frame->mat.pos;
            pos.y += 1.0f;
            zReticle_MoveActive(&pos);
            return;
        }
        LedgeTestEnemyAboveNone();
    }

    ledge_grab_entity = enemy;
    xVec3 pos = ledge_grab_entity->frame->mat.pos;
    pos.y += 1.0f;
    zReticle_NewActive(&pos, 1.0f);
}

void zCommonPlayer::Update_LedgeTestEnemyAbove(F32)
{
    if (!(xEntGetAnimFlags(this) & 0x400)) {
        LedgeTestEnemyAboveNone();
        return;
    }

    xVec3 start;
    LedgeThrowHandPos(start);
    start.y += 1.0f;
    xVec3 end;
    xVec3AddScaled(end, start, frame->mat.at, 1.0f);

    xSweptSphere sws;
    xSweptSpherePrepare(&sws, &start, &end, 0.5f, false);
    if (!xSweptSphereToNPC(&sws, globals.sceneCur, this, 0xFF)) {
        LedgeTestEnemyAboveNone();
        return;
    }

    LedgeTestEnemyAbove((xEnt*)sws.optr);
}

bool zCommonPlayer::LedgeTestLandingPosition(F32)
{
    F32 radius = 1.2f * collisionMasterRadius;

    xSphere sph;
    sph.center = ledge.landPos;
    sph.r = radius;
    sph.center.y += 0.25f + radius;

    return !SphereCollideCheck(&sph);
}
#endif
#endif

void zCommonPlayer::Update_Velocity(F32 dt)
{
#if IN_JUL19
    if (globals.player.SlideTrackSliding) {
        return;
    }
#endif

    xVec3* v = &frame->vel;
#if INCREDIBLES
    if (globals.player.bCheatMode == 1) {
#else
    if (cheatMode == 1) {
#endif
        xVec3Init(v, 0.0f, 0.0f, 0.0f);
        return;
    }

#if !IN_JUL19
    bool knocked = currentHitType == eHitType_FrontAir || currentHitType == eHitType_BackAir;
#endif

#if INCREDIBLES
    if (!(globals.player.SlideTimer > 0.0f || surfSlickRatio || globals.player.SlipFadeTimer > 0.0f)) {
#else
    if (!(slideTimer > 0.0f || surfSlickRatio || slipFadeTimer > 0.0f)) {
#endif
#if IN_JUL19
        if (Get_floor_collision()) {
#else
        if (!knocked && Get_floor_collision()) {
#endif
            v->x = 0.0f;
            v->y = 0.0f;
            v->z = 0.0f;
        }
        return;
    }

#if INCREDIBLES
    if (globals.player.Slide == 0 && globals.player.SlideTimer > 0.0f) {
#else
    if (slide == 0 && slideTimer > 0.0f) {
#endif
        F32 mft = MAX(SLIDE_AIR_FADE_TIME, SLIDE_GROUND_FADE_TIME);
#if INCREDIBLES
        F32 rft = mft - globals.player.SlideTimer;
#else
        F32 rft = mft - slideTimer;
#endif

        xASSERT_L(3331, rft > 0);

#if RAT
        if (!IsJumping()) {
#else
        if (!GetJump()) {
#endif
            v->y = 0.0f;

            if (rft < SLIDE_GROUND_FADE_TIME) {
                F32 gft = SLIDE_GROUND_FADE_TIME - rft;
                F32 s = gft / (gft + dt);
                v->x *= s;
                v->z *= s;
            } else {
                v->x = 0.0f;
                v->z = 0.0f;
                return;
            }
        } else {
            if (rft < SLIDE_AIR_FADE_TIME) {
                F32 aft = SLIDE_AIR_FADE_TIME - rft;
                F32 s = aft / (aft + dt);
                v->x *= s;
                v->z *= s;
            } else {
                v->x = 0.0f;
                v->z = 0.0f;
                return;
            }
        }
    }

    F32 velen2 = xVec3Length2(v);
    if (xabs(velen2) < 0.0001f) {
        v->x = 0.0f;
        v->y = 0.0f;
        v->z = 0.0f;
        return;
    }

    xCollis* colls = collis->colls;
    xCollis* coll = colls;
    S32 i = 0;

    if (surfSlickRatio) {
        if (colls->optr) {
            F32 dh = frame->mat.pos.y - frame->oldmat.pos.y;
            if (dh > 0.0f) {
                v->x *= 0.97f;
                v->z *= 0.97f;
            }
        } else {
            v->y = 0.0f;
        }

        coll = &colls[2];
        i = 2;
    }
#if INCREDIBLES
    else if (!(globals.player.SlideTimer > 0.0f)) {
        F32 sft = globals.player.SlipFadeTimer;
#else
    else if (!(slideTimer > 0.0f)) {
        F32 sft = slipFadeTimer;
#endif
        if (sft > 0.0f) {
            F32 s = sft / (sft + dt);
            v->x *= s;
            v->z *= s;
        } else {
            v->x = 0.0f;
            v->z = 0.0f;
            return;
        }
    }

    for (; i < 6; i++, coll++) {
        if ((coll->flags & k_HIT_IT) && coll->dist < bound.sph.r) {
            if (coll->optr && ((xBase*)coll->optr)->baseType == eBaseTypeVillain) {
                continue;
            }

            F32 h_dot_v = xVec3Dot(v, &coll->hdng);
            if (h_dot_v < 0.0f) {
                continue;
            }

            F32 v_dot_n = xVec3Dot(v, &coll->norm);
            if (v_dot_n > 0.0f) {
                DBprintf(DBML_VDBG, "zPlayer::VelUpdate: unexpected inverted normal ... bailing.\n");
                continue;
            }

            if (-v_dot_n >= MAX_VEL_DOT_NORM * velen2) {
                v->x = 0.0f;
                v->y = 0.0f;
                v->z = 0.0f;
                return;
            }

            F32 s = 0.5f * -v_dot_n;
            xVALIDATE_L(3488, s >= 0);
            xVALIDATE_L(3489, s <= velen2);

            xVec3 boost;
            xVec3SMul(&boost, &coll->norm, s);

            xVec3AddTo(v, &boost);
            velen2 = xVec3Length2(v);
        }
    }
}

bool zCommonPlayer::StayOnGround()
{
#if RAT
    return (!IsJumping() && !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)) &&
#else
    return (!GetJump() && !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)) &&
#endif
           (currentHitType != eHitType_FrontAir && currentHitType != eHitType_BackAir);
}

void zCommonPlayer::RegisterCollision(const SphereCollisionResults& sceneCollide)
{
#if INCREDIBLES
    if (sceneCollide.collisionFlags & 0x4) {
        xEnt* ent = (xEnt*)sceneCollide.optr;
        if (ent->baseType == eBaseTypeBoulder) {
            xEntBoulder* boul = (xEntBoulder*)ent;

            xVec3 force;
            xVec3SMul(&force, &sceneCollide.normal, -5.0f);

            xEntDrive* drive = ZPLAYER->GetDrive();
            if ((boul == drive->oldDriver || boul == drive->driver) && sceneCollide.normal.y > 0.5f) {
                force.x = -force.x;
                force.z = -force.z;
            }

            xEntBoulder_AddForce(boul, &force);

            if (boul->basset->flags & 0x2) {
                ZPLAYER->Damage(
                    zCombatDamageInfo(boul, 1, zHS_PROJECTILE, zHT_GENERAL, force, xVec3::m_Null, xVec3::m_Null));
            }
        }
    }
#else
    xSurface* surface = zSurfaceGetSurface(sceneCollide.oid, sceneCollide.optr, sceneCollide.mptr);
    if (SurfDamageCheckSurface(this, surface, surfaceDamage, surfaceSource)) {
        surfaceKnockback = sceneCollide.normal;
    }
    else if (sceneCollide.optr && ((xBase*)sceneCollide.optr)->baseType == eBaseTypeRubbleChunk) {
        if (((zRubble*)sceneCollide.optr)->HitPlayer()) {
            Damage(zCombatDamageInfo(this, 1, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, sceneCollide.contact, xVec3::m_Null, 0x10));
        }
    }
#endif
}

#if ROTU
bool gAdvanceBossStage;
#endif

#if INCREDIBLES
void zCommonPlayer::Update_FlyCheatMode(F32)
{
    if (((globals.pad0->on & k_XPAD_L2) && (globals.pad0->pressed & k_XPAD_R2)) ||
        ((globals.pad0->on & k_XPAD_R2) && (globals.pad0->pressed & k_XPAD_L2))) {
        if (globals.bAllowMasterCheats) {
            xAnimTransition* transition = xAnimTempTransitionAlloc();
            transition->BlendRecip = 0.0f;
            if (globals.player.bCheatMode) {
                collis->chk = k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV;
                globals.player.bCheatMode = 0;
                transition->Dest = xAnimTableGetState(model->Anim->Table, "Idle01");
            } else {
                hitTimer = 0.0f;
                hitJuggleCount = 0;
                currentHitType = eHitType_None;

                xVec3Copy(&frame->vel, &g_O3);

                collis->chk = k_XENT_COLLTYPE_NONE;
                globals.player.bCheatMode = 1;

                if (currAction) {
                    zEntEvent(currAction, eEventStop);
                    currAction = NULL;
                }

                SetJump(NULL);
                transition->Dest = xAnimTableGetState(model->Anim->Table, "Cheat01");
            }

            xAnimPlayStartTransition(model->Anim, transition);
        }
    }
}
#else
void zCommonPlayer::Update_FlyCheatMode(F32)
{
    if (!pad) {
        return;
    }

#if ROTU
    if (enableSuperSoaker) {
        return;
    }
#endif

    if (!globals.bAllowMasterCheats) {
        return;
    }

    if ((globals.enableFriendlyFly && pad->Pressed(k_XPAD_L2)) ||
        (!globals.enableFriendlyFly && pad->On(k_XPAD_L1) && pad->On(k_XPAD_R1) && pad->Pressed(k_XPAD_DOWN))) {
        if (cheatMode) {
            collis->chk = k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV;
            cheatMode = 0;
        } else {
            hitTimer = 0.0f;
            hitJuggleCount = 0;
            currentHitType = eHitType_None;

            xVec3Copy(&frame->vel, &g_O3);

            collis->chk = k_XENT_COLLTYPE_NONE;
            cheatMode = 1;

#if RAT
            if (currAction) {
                zEntEvent(currAction, eEventStop);
                currAction = NULL;
            }
#else
            ClearCurrentAction();
            SetJump(NULL);
#endif
        }
    }
#if ROTU
    if (pad->On(k_XPAD_R1) && pad->Pressed(k_XPAD_LEFT)) {
        gAdvanceBossStage = true;
    }
#endif
}
#endif

F32 zCommonPlayer::GetFacingAngle() const
{
    if (!facingAngleValid) {
        facingAngle = xatan2(frame->mat.at.x, frame->mat.at.z);
        facingAngleValid = true;
    }

    return facingAngle;
}

F32 zCommonPlayer::GetAngleCameraSpace(F32 angle)
{
    xMat4x3* m = &playerAbsMat;
    F32 camAngle = xatan2(m->right.z, m->right.x);
    angle -= camAngle;
    return xClampAngle0_2PI(angle);
}

void zCommonPlayer::AbsControl(F32 x, F32 z, F32 dt)
{
#if !IN_JUL19
    if (Get_ForceDeltaPos()) {
        Clear_ForceDeltaPos();
        return;
    }
#endif

    F32 autodist2d = 0.0f, scalemag = 0.0f, dir_dp = 0.0f;
    facingAngleValid = false;

    maxVelmag = 0.0f;

#if INCREDIBLES
    if (gTrcPad[0].state != TRC_PadInserted) {
        x = 0.0f;
        z = 0.0f;
    }

    if (globals.player.ControlOff) {
        x = 0.0f;
        z = 0.0f;
    }
#endif

    surfMaxSpeed = 0.0f;

    U32 animUserFlag = model->Anim->Single->State ? model->Anim->Single->State->UserFlags : 0;

    U32 blendUserFlag = (model->Anim->Single->Blend && model->Anim->Single->Blend->State) ?
                            (model->Anim->Single->Blend->State->UserFlags | 0x80000000) : 0;

    F32 turnfactor = normalTurnFactor;

    if ((x < -0.15f || x > 0.15f) && allowTurnToFaceAbort) {
        shouldTurnToFace = false;
    }

#if INCREDIBLES
    if (lockTurnTimer > 0.0f) {
        lockTurnTimer -= dt;
        if (lockTurnTimer < 0.0f) {
            lockTurnTimer = 0.0f;
        }
    }
#endif

    bool allowFastTurn = false;
#if INCREDIBLES
    if ((animUserFlag & 0xF) == 6) {
        turnfactor = 3.0f;
    }
    else if ((animUserFlag & 0xF) == 8 || (animUserFlag & 0xF) == 9) {
        turnfactor = lockTurnTimer / 0.5f * (15.0f - attackTurnFactor) + attackTurnFactor;
#else
    if ((animUserFlag & 0xF) == 8) {
        turnfactor = attackTurnFactor;
#endif
    }
    else if ((animUserFlag & 0xF) == 4) {
        turnfactor = airTurnFactor;
    }
    else if ((animUserFlag & 0xF) == 5) {
#if RAT
        turnfactor = FAST_RUN_TURN_FACTOR;
#else
        turnfactor = swimTurnFactor;
#endif
    }
#if RAT || ROTU
    else if ((animUserFlag & 0xF) == 7) {
        turnfactor = 8.0f;
    }
#endif
    else {
        allowFastTurn = true;
    }

    xVec3Init(frame->setDpos(), 0.0f, 0.0f, 0.0f);

    F32 angle, mag, absmag;
    bool move = false;

#if INCREDIBLES
    if (!globals.player.ControlOff) {
#else
    if (IsControlOn()) {
#endif
        autoMoveMode = eAutoMoveOff;
    }

#if !IN_JUL19
    if (autoMoveMode != eAutoMoveOff && currAction && walkToActionTimer > 0.0f) {
        walkToActionTimer -= dt;
#if ROTU
        if (walkToActionTimer <= 0.0f ||
            (!playerInput.on.interact && currAction->GetType() != eInteractionTypeSwitchLever)) {
            ClearCurrentAction();
#else
        if (walkToActionTimer <= 0.0f) {
            zEntEvent(currAction, eEventStop);
            currAction = NULL;
            walkToActionTimer = -1.0f;
#endif
        }
    }
#endif

    if (autoMoveMode != eAutoMoveOff) {
        move = AutoDampenControls(&angle, &mag, dt);
    } else {
#if INCREDIBLES
        move = DampenControls(&angle, &mag, x, z, dt);
#else
        angle = xatan2(x, z);
        mag = MAX(xabs(x), xabs(z));
        move = mag > 0.0f;
#endif
    }

#if RAT
    if (mag && WALK_USE_MINSPEED) {
        mag = MAX(mag, MIN_WALK_ANALOGMAG);
    }
#elif INCREDIBLES
    if (mag < 0.1f) {
        stats::add("Idle Time", dt);
    }
#endif

    stickMagnitude = mag;
    stickAngle = angle;
    absmag = mag;
    mag = ProcessMovementSupression(mag);
    xMat4x3Copy(&playerAbsMat, &zCamGetMatrix());

    if (autoMoveMode == eAutoMoveOff) {
#if INCREDIBLES
        xMat4x3* m = &playerAbsMat;
        F32 camAngle = xatan2(m->right.z, m->right.x);
        angle -= camAngle;
        angle = xClampAngle0_2PI(angle);
#else
        angle = GetAngleCameraSpace(angle);
#endif
    }

#if INCREDIBLES
    if ((animUserFlag & 0xF) == 10 && model->Anim->Single->Time < skidStopDecelTime + skidStopLerpTime) {
#else
    if ((animUserFlag & 0xF) == 9 && model->Anim->Single->Time < skidStopDecelTime + skidStopLerpTime) {
#endif
        lastAngle = angle = xatan2(frame->mat.at.x, frame->mat.at.z);
    }

#if IN_JUL19
    Set_stopping(false);
#else
    Clear_stopping();
#endif
#if INCREDIBLES
    if (!globals.player.bCheatMode && autoMoveMode != eAutoMoveInterp) {
#else
    if (!cheatMode && autoMoveMode != eAutoMoveInterp) {
#endif
        if (lastMag != mag) {
            if (lastMag > mag) {
                F32 maxDecel, decellerp;

#if IN_JUL19
                Set_stopping(mag <= 0.001f);
#else
                if (mag <= 0.001f) {
                    Set_stopping();
                } else {
                    Clear_stopping();
                }
#endif

#if INCREDIBLES
                if ((animUserFlag & 0xF) == 10) {
#else
                if ((animUserFlag & 0xF) == 9) {
#endif
                    F32 animTime = model->Anim->Single->Time;
                    if (animTime < skidStopDecelTime) {
                        decellerp = 0.0f;
                    }
                    else if (animTime < skidStopDecelTime + skidStopLerpTime && skidStopLerpTime > 0.000001f) {
                        decellerp = (animTime - skidStopDecelTime) / skidStopLerpTime;
                    } else {
                        decellerp = 1.0f;
                    }
                    maxDecel = dt * ((1.0f - decellerp) * skidStopDeceleration + decellerp * moveDeceleration);
                } else {
                    maxDecel = moveDeceleration * dt;
                }
                F32 diff = lastMag - mag;
                if (diff > maxDecel && !IsNearLedge()) {
                    mag = lastMag - maxDecel;
                    move = true;
                }

                if (Get_stopping())
                    angle = lastAngle;
            } else {
                F32 MAX_ACCEL = moveAcceleration * dt;
                F32 diff = mag - lastMag;
                if (diff > MAX_ACCEL) {
                    mag = lastMag + MAX_ACCEL;
                }
            }
        }
    }

#if INCREDIBLES
    if (0.0f == mag && 0.0f != lastMag && IsNearLedge()) {
        pOneLinerSys->Inform(eOL_NEAR_LEDGE, (void*)NULL, -1.0f);
    }
#endif

    lastMag = mag;
    lastAngle = angle;

    F32 diffAngle = 0.0f;
    S32 lastSpeed = speed;
    bool largeTurn = false;
    dir_dp = 0.0f;
    speed = 0;
#if IN_JUL19
    Set_turning(false);
#else
    Clear_turning();
#endif

    if (absmag < 0.2f) {
        stickFlickMinTimer = 0.0f;
        stickFlickMaxTimer += dt;
    }
    else if (absmag > 0.8f) {
        if (0.0f != stickFlickMaxTimer) {
            stickFlickAngle = angle;
            stickFlickUnit[0] = isin(stickFlickAngle);
            stickFlickUnit[1] = icos(stickFlickAngle);
        }
        stickFlickMinTimer += dt;
        stickFlickMaxTimer = 0.0f;
    } else {
        stickFlickMinTimer += dt;
        stickFlickMaxTimer += dt;
    }

#if ROTU
    if (!Get_humanPlayer()) {
        if (zPlayerIsOnScreen(frame->mat.pos)) {
            memcpy(moveSpeedNormal, helperAIMoveSpeedJump, sizeof(moveSpeedNormal));
        } else {
            memcpy(moveSpeedNormal, helperAIMoveSpeedSwim, sizeof(moveSpeedNormal));
        }
    } else {
        memcpy(moveSpeedNormal, helperAIMoveSpeedNormal, sizeof(moveSpeedNormal));
    }
#endif

    maxVelmag = moveSpeedNormal[1];
    scalemag = mag * moveSpeedNormal[1] / moveSpeedNormal[4];

    zCombat* combat = GetCombat();
#if INCREDIBLES
    const zAttackTableState* attack = combat->runningAttack;
    bool turnForAiming = false;
    bool disableTurning = (animUserFlag & 0x540) != 0;
    xVec3 climaxPos;

    if (attack) {
        if (combat->runningAttackTimer > attack->turnLockStart && combat->runningAttackTimer < attack->turnLockStop) {
            lockTurnTimer = 0.5f;
            disableTurning = true;
            if (attack->flags & 0x8) {
                if (attack->attackEnd < 0.0f || combat->runningAttackTimer < attack->attackEnd) {
                    turnForAiming = true;
                    move = true;
                }
            }
        }

        if (attack->flags & 0x8) {
            xMat3x3RMulVec(&climaxPos, &frame->mat, &attack->climaxOffset);
            xVec3AddTo(&climaxPos, &frame->mat.pos);
        }
    }
#else
    const zCombatAttack* attack = combat->runningAttack;
#if RAT
    bool disableTurning = (animUserFlag & 0xA0) != 0;
#else
    bool disableTurning = (animUserFlag & 0x160) != 0;
#endif
#endif

#if RAT
    if ((model->Anim->Single->State->UserFlags & 0x800) && useThrowTarget) {
#elif ROTU
    if ((model->Anim->Single->State->UserFlags & 0x8000) && useThrowTarget) {
#else
    if ((model->Anim->Single->State->UserFlags & 0x80000) && useThrowTarget) {
#endif
        xVec3 toTarget;
        xVec3Sub(&toTarget, &throwTarget, (xVec3*)&model->Mat->pos);
        F32 yaw = xatan2(model->Mat->at.x, model->Mat->at.z);
        F32 targYaw = xatan2(toTarget.x, toTarget.z);
        yaw = targYaw - yaw;
        if (yaw < -M_PI)
            yaw += 2.0f * M_PI;
        else if (yaw > M_PI)
            yaw -= 2.0f * M_PI;
        if (yaw > 0.0f) {
            frame->drot.angle = THROW_TURN_SPEED * dt;
            if (frame->drot.angle > yaw)
                frame->drot.angle = yaw;
        } else {
            frame->drot.angle = -THROW_TURN_SPEED * dt;
            if (frame->drot.angle < yaw)
                frame->drot.angle = yaw;
        }
        frame->mode |= k_XENT_SET_DROT;
    }

#if INCREDIBLES
    if (currentHitType != eHitType_None) {
#else
    if (currentHitType == eHitType_BackGround || currentHitType == eHitType_FrontGround ||
        currentHitType == eHitType_BackAir || currentHitType == eHitType_FrontAir) {
#endif
        F32 yaw = xatan2(frame->mat.at.x, frame->mat.at.z);
        F32 targYaw;
        if (currentHitType & 0x1) {
            targYaw = xatan2(-damageVec.x, -damageVec.z);
        } else {
            targYaw = xatan2(damageVec.x, damageVec.z);
        }
        yaw = targYaw - yaw;
        if (yaw < -M_PI)
            yaw += 2.0f * M_PI;
        else if (yaw > M_PI)
            yaw -= 2.0f * M_PI;
        frame->drot.angle = yaw;
        frame->mode |= k_XENT_SET_DROT;
    }

    if (move) {
#if INCREDIBLES
        if (attack && (attack->flags & 0x8)) {
            xMat3x3RMulVec(&climaxPos, &frame->mat, &attack->climaxOffset);
            xVec3AddTo(&climaxPos, &frame->mat.pos);
        }
#endif

        if (autoMoveMode == eAutoMoveInterp) {
            bool doneMoving = true;
            diffAngle = xClampAnglePI_PI(angle - frame->rot.angle);
            frame->mode |= k_XENT_SET_DROT;
            if (diffAngle > 0.0f) {
                frame->drot.angle = turnfactor * dt;
                if (frame->drot.angle > diffAngle) {
                    frame->drot.angle = diffAngle;
                } else {
                    doneMoving = false;
                }
            } else {
                frame->drot.angle = -turnfactor * dt;
                if (frame->drot.angle < diffAngle) {
                    frame->drot.angle = diffAngle;
                } else {
                    doneMoving = false;
                }
            }

            xVec3 diffPos;
            xVec3Sub(&diffPos, &autoMovePointer->loc, &frame->mat.pos);
            diffPos.y = 0.0f;
            F32 dist = xVec3Length(&diffPos);
            frame->mode |= k_XENT_SET_DPOS;
            if (dist < 5.0f * dt) {
                frame->setDpos() = diffPos;
            } else {
                doneMoving = false;
                xVec3SMulBy(&diffPos, 5.0f * dt / dist);
                frame->setDpos() = diffPos;
            }

            if (doneMoving) {
                HandleArrive(autoMoveSender);
            }

            return;
        }
        if (!disableTurning) {
            diffAngle = xClampAnglePI_PI(angle - frame->rot.angle);

            if (diffAngle < -MIN_MOVEMENT_ANGLE || diffAngle > MIN_MOVEMENT_ANGLE) {
                turnInPlaceTimer += dt;
                if (turnInPlaceTimer < MAX_TURN_INPLACE_TIME) {
                    largeTurn = true;
                }
            }
            if (diffAngle <= -MIN_ANIMATE_MOVEMENT_ANGLE || diffAngle >= MIN_ANIMATE_MOVEMENT_ANGLE) {
#if IN_JUL19
                Set_turning(true);
#else
                Set_turning();
#endif
            }

            dir_dp = icos(diffAngle);

#if INCREDIBLES
            if (animUserFlag & 0x1000) {
                frame->drot.angle = dt * (diffAngle * turnfactor) * xsqrt(absmag);
            } else {
                frame->drot.angle = absmag * (dt * (diffAngle * turnfactor));
            }
#else
            frame->drot.angle = absmag * (dt * (diffAngle * turnfactor));
#endif

            if (lastSpeed == 0 && largeTurn && allowFastTurn) {
                frame->drot.angle *= stoppedTurnSpeedUp;
            }
            frame->mode |= k_XENT_SET_DROT;

            if (Get_turning()) {
                extraIdleTimer = 0.0f;
            }
        }
#if INCREDIBLES
        else if (turnForAiming) {
            if (!attackAimTarget && !Get_stopAiming()) {
                FindAttackAimTarget();
            }

            if (attackAimTarget && combat->lastNPCDamaged == attackAimTarget) {
                attackAimTarget = NULL;
#if IN_JUL19
                Set_stopAiming(true);
#else
                Set_stopAiming();
#endif
            }

            if (attackAimTarget) {
                xVec3 toClimax;
                xVec3 toTarget;
                xVec3Sub(&toClimax, &climaxPos, (xVec3*)&model->Mat->pos);
                xVec3Sub(&toTarget, (xVec3*)&attackAimTarget->model->Mat->pos, (xVec3*)&model->Mat->pos);
                F32 yaw = xatan2(toClimax.x, toClimax.z);
                F32 targYaw = xatan2(toTarget.x, toTarget.z);

                yaw = targYaw - yaw;
                if (yaw < -M_PI)
                    yaw += 2.0f * M_PI;
                else if (yaw > M_PI)
                    yaw -= 2.0f * M_PI;

                if (yaw > 0.0f) {
                    frame->drot.angle = THROW_TURN_SPEED * dt;
                    if (frame->drot.angle > yaw)
                        frame->drot.angle = yaw;
                } else {
                    frame->drot.angle = -THROW_TURN_SPEED * dt;
                    if (frame->drot.angle < yaw)
                        frame->drot.angle = yaw;
                }

                frame->mode |= k_XENT_SET_DROT;
            }
        }
#endif

#if ROTU
        if (animUserFlag & 0x40) {
            dir_dp = 1.0f;
        }
#elif INCREDIBLES
        if (animUserFlag & 0x100) {
            dir_dp = 1.0f;
        }
#endif

#if INCREDIBLES
        static F32 noMove[6] = { 0.0f, 0.0f, 0.0f, 0.1f, 0.5f, 1.0f };
#else
        const MoveParamSingleSpeed* singleSpeedParams = NULL;
#endif
        F32* moveSpeed = moveSpeedNormal;
        U32 AnimFlags = model->Anim->Single->State->UserFlags;
        switch (AnimFlags & 0xF) {
#if INCREDIBLES
        case 8:
            moveSpeed = noMove;
            break;
#else
        case 7:
            break;
#endif
        case 4:
#if INCREDIBLES
        case 9:
#else
        case 8:
#endif
            moveSpeed = moveSpeedJump;
            break;
#if !RAT
        case 5:
            moveSpeed = moveSpeedSwim;
            break;
#if INCREDIBLES
        case 7:
            moveSpeed = moveSpeedCrouchJump;
            break;
        case 6:
            moveSpeed = moveSpeedCrouch;
            break;
#endif
        case 1:
            moveSpeed = moveSpeedSneak;
            break;
#endif
#if RAT || ROTU
        case 12:
        {
#if RAT
            zRemyPlayerCarry* carry = (zRemyPlayerCarry*)actionManager.GetAction(ezRemyPlayerActions_Carry);
            xASSERT_FMT_L(4015, carry && actionManager.GetCurrentActionID() == ezRemyPlayerActions_Carry, "In order to use this flag the player should have the carry action and should be carrying something");
#else
            zMrIPlayerCarry* carry = (zMrIPlayerCarry*)actionManager.GetAction(ezMrIPlayerActions_Carry);
#endif
            if (carry->GetAnimCode() == HASH_Large) {
                singleSpeedParams = &CARRY_RUN_MOVE_PARAMS;
            }
            break;
        }
#endif
        }

#if INCREDIBLES
        if (mag > moveSpeed[3] && (!largeTurn || lastSpeed != 0)) {
#else
        if (singleSpeedParams) {
            if (mag > singleSpeedParams->stickMagMin && (!largeTurn || lastSpeed != 0)) {
                maxVelmag = singleSpeedParams->moveSpeedMax;
                scalemag = mag * singleSpeedParams->moveSpeedMax / singleSpeedParams->stickMagMax;
#if ROTU
                if (scalemag > 1.0f) {
                    scalemag = 1.0f;
                }
#endif
                speed = 1;
            }
        } else if (mag > moveSpeed[3] && (!largeTurn || lastSpeed != 0)) {
#endif
            F32 desiredWalkLerp;

            if (mag <= moveSpeed[4]) {
                extraIdleTimer = 0.0f;
                speed = 1;
                xASSERT_L(4054, moveSpeed[4]);
                xASSERT_L(4055, (moveSpeed[ 4 ] - moveSpeed[3]));

                maxVelmag = moveSpeed[1];
                scalemag = mag * moveSpeed[1] / moveSpeed[4];
                desiredWalkLerp = 0.5f * (mag - moveSpeed[3]) / (moveSpeed[4] - moveSpeed[3]);
            } else {
                extraIdleTimer = 0.0f;
                speed = 2;
                maxVelmag = moveSpeed[2];
                xASSERT_L(4067, (1.0f - moveSpeed[4]));
                xASSERT_L(4068, (moveSpeed[5] - moveSpeed[4]));

                if ((1.0f - moveSpeed[4]) && (moveSpeed[5] - moveSpeed[4])) {
                    scalemag = (mag - moveSpeed[4]) / (moveSpeed[5] - moveSpeed[4]);
                    if (scalemag > 1.0f)
                        scalemag = 1.0f;
                    scalemag = scalemag * (moveSpeed[2] - moveSpeed[1]) + moveSpeed[1];
                    desiredWalkLerp = 0.5f + 0.5f * (mag - moveSpeed[4]) / (1.0f - moveSpeed[4]);
                } else {
                    desiredWalkLerp = 0.5f * (mag - moveSpeed[4]) + 0.5f;
                    scalemag = 1.0f;
                }
            }

            F32 diffWalkLerp = 20.0f * dt * (desiredWalkLerp - walkLerp);
            if (diffWalkLerp < 0.0f) {
                diffWalkLerp = MIN(diffWalkLerp, -0.05f);
                walkLerp += diffWalkLerp;
                if (walkLerp < desiredWalkLerp) {
                    walkLerp = desiredWalkLerp;
                }
            } else {
                diffWalkLerp = MAX(diffWalkLerp, 0.05f);
                walkLerp += diffWalkLerp;
                if (walkLerp > desiredWalkLerp) {
                    walkLerp = desiredWalkLerp;
                }
            }
        }
    }
#if RAT || ROTU
    else {
        walkLerp = 0.0f;
    }
#endif

    if (!largeTurn) {
        turnInPlaceTimer = 0.0f;
    }

    if (speed >= 2)
        runTimer += dt;
    else if (!Get_stopping())
        runTimer = 0.0f;
#if INCREDIBLES
    if (animUserFlag & 0x1000) {
#else
    if ((animUserFlag & 0xF) == 6) {
#endif
        runTimer = 0.0f;
    }
    if (Get_stopping()) {
        speed = 0;
        dir_dp = 1.0f;
    }

    frame->mode &= ~k_XENT_SET_DPOS;

#if INCREDIBLES
    if (SwingUpdate(mag, angle, dt)) {
        Set_gravityDisabled();
        return;
    }
#endif

    Clear_gravityDisabled();

#if RAT
    if (((animUserFlag & 0xF) || (blendUserFlag & 0xF)) && !(animUserFlag & 0x2000)) {
#elif ROTU
    if (((animUserFlag & 0xF) || (blendUserFlag & 0xF)) && !(animUserFlag & 0x20000)) {
#else
    if ((animUserFlag & 0xF) || (blendUserFlag & 0xF)) {
#endif
        U32 moveFlag = animUserFlag & 0xF;
        if (!moveFlag) {
            moveFlag = blendUserFlag & 0xF;
        }

        switch (moveFlag) {
        case 6:
            mag = 0.0f;
            break;
#if RAT
        case 14:
            if (dir_dp <= 0.0f) goto lean;
            mag = GLIDE_DAMP_FACTOR * (scalemag * dir_dp);
            break;
#endif
        case 1:
        case 2:
#if !RAT
        case 5:
#endif
#if INCREDIBLES
        case 8:
#else
        case 7:
        case 9:
#endif
        case 10:
#if INCREDIBLES
        case 11:
#else
        case 13:
#endif
            if (dir_dp <= 0.0f) goto lean;
            mag = scalemag * dir_dp;
            break;
        case 3:
#if RAT
        case 5:
#endif
#if RAT || ROTU
        case 11:
#endif
        case 12:
            if (mag) {
                if (xabs(diffAngle) >= DEG2RAD(30.0f)) {
                    if (diffAngle > 0.0f)
                        angle = DEG2RAD(30.0f) + frame->rot.angle;
                    else
                        angle = frame->rot.angle - DEG2RAD(30.0f);
                }
            } else {
                angle = frame->rot.angle;
            }

            if (!mag)
                goto lean;
            mag = scalemag;
            break;
        case 4:
#if INCREDIBLES
        case 9:
            if (dir_dp <= 0.0f && !globals.player.bCheatMode) goto lean;
#else
        case 8:
            if (dir_dp <= 0.0f && !cheatMode) goto lean;
#endif
            mag = scalemag * dir_dp;
            break;
        }

        switch (animUserFlag & 0xF) {
        case 1:
        case 2:
            CalcAnimSpeed(mag, animWalk);
            break;
        case 3:
#if RAT || ROTU
        case 12:
#endif
            CalcAnimSpeed(mag, animRun);
            break;
        case 6:
#if INCREDIBLES
        case 7:
#endif
            break;
        case 5:
#if RAT
            model->Anim->Single->CurrentSpeed = 1.0f;
#else
            CalcAnimSpeed(mag, animSwim);
#endif
            break;
        }

#if INCREDIBLES
        if (surfSlickRatio && !globals.player.ControlOff) {
#else
        if (surfSlickRatio && IsControlOn()) {
#endif
            if (mag) {
                F32 accelMag;
                F32 peakLerp;
                F32 slickLerp = 1.3333334f * surfSlipTimer;
                slickLerp = (1.0f - slickLerp) * surfSlickRatio + 20.0f * slickLerp * surfSlickRatio;
#if INCREDIBLES
                if (moveFlag == 2 || moveFlag == 11 || moveFlag == 1) {
#else
                if (moveFlag == 2 || moveFlag == 10 || moveFlag == 1) {
#endif
                    accelMag = surfAccelWalk * slickLerp;
                    surfMaxSpeed = maxVelmag * surfPeakRatio;
                } else {
                    accelMag = surfAccelRun * slickLerp;
                    surfMaxSpeed = maxVelmag * surfPeakRatio;
                }
                F32 sinAngle = isin(angle);
                frame->vel.x += dt * (sinAngle * accelMag);
                F32 cosAngle = icos(angle);
                frame->vel.z += dt * (cosAngle * accelMag);

                peakLerp = 2.5f * surfSlipTimer;
                if (peakLerp >= 1.0f) surfMaxSpeed = mag;
                else surfMaxSpeed = (1.0f - peakLerp) * surfMaxSpeed + peakLerp * mag;
            }
        } else {
            mag *= dt;

#if INCREDIBLES
            if (globals.player.bCheatMode) {
#else
            if (cheatMode) {
#endif
                mag *= 3.0f;
#if INCREDIBLES
                if (globals.pad0->on & (k_XPAD_L1 | k_XPAD_L2 | k_XPAD_R1 | k_XPAD_R2)) {
#else
                if (pad && pad->On(k_XPAD_L1 | k_XPAD_L2 | k_XPAD_R1 | k_XPAD_R2)) {
#endif
                    mag *= 4.0f;
                }
            }

#if RAT
            if (!(model->Anim->Single->SingleFlags & AnimSingle_PhysDisp)) {
#endif
                F32 sinAngle = isin(angle);
                frame->setDpos().x = sinAngle * mag;
                F32 cosAngle = icos(angle);
                frame->setDpos().z = cosAngle * mag;

                frame->mode |= k_XENT_SET_DPOS;
#if RAT
            }
#endif

            if (autoMoveMode == eAutoMoveMoving) {
                F32 tryDist2 = xsqr(frame->getDpos().x) + xsqr(frame->getDpos().z);
                xVec3 actualDisp;
                xVec3Sub(&actualDisp, &autoMovePointer->loc, (xVec3*)&model->Mat->pos);
                actualDisp.y = 0.0f;
                F32 actualDist2 = xVec3Length2(&actualDisp);
                if (actualDist2 < tryDist2) {
                    frame->setDpos().x = actualDisp.x;
                    frame->setDpos().z = actualDisp.z;
                    autoMoveSpeed = 0.0f;
                    autoMoveMode = eAutoMoveInterp;
                }
                else if (actualDist2 < xsqr(autoMoveDist)) {
                    autoMoveSpeed = 0.0f;
                    autoMoveMode = eAutoMoveInterp;
                }
            }
        }
    }

lean:
    LeanUpdate(diffAngle * absmag, dt);

#if INCREDIBLES
    if (animUserFlag & 0x20) {
#else
    if (animUserFlag & 0x10) {
#endif
        if (model->Anim->Single->State->Data->NumAnims[1] == 2)
            model->Anim->Single->BilinearLerp[1] = walkLerp;
        if (animUserFlag & 0x2000000)
            model->Anim->Single->BilinearLerp[0] = x < 0.0f ? 0.0f : 2.0f;
        else
            model->Anim->Single->BilinearLerp[0] = leanLerp;
    }

#if INCREDIBLES
    if (blendUserFlag & 0x20) {
#else
    if (blendUserFlag & 0x10) {
#endif
        if (model->Anim->Single->Blend->State->Data->NumAnims[1] == 2)
            model->Anim->Single->Blend->BilinearLerp[1] = walkLerp;
        if (blendUserFlag & 0x2000000)
            model->Anim->Single->Blend->BilinearLerp[0] = x < 0.0f ? 0.0f : 2.0f;
        else
            model->Anim->Single->Blend->BilinearLerp[0] = leanLerp;
    }
}

#if ROTU
void zCommonPlayer::ResetHelperAISpeeds()
{
    memcpy(helperAIMoveSpeedJump, helperAIMoveSpeedNormal, sizeof(helperAIMoveSpeedJump));
}

void zCommonPlayer::TweakHelperAISpeeds()
{
    helperAIMoveSpeedJump[0] = helperAIMoveSpeedNormal[0];
    helperAIMoveSpeedJump[1] = 1.3f * helperAIMoveSpeedNormal[1];
    helperAIMoveSpeedJump[2] = 1.45f * helperAIMoveSpeedNormal[2];
    helperAIMoveSpeedJump[3] = helperAIMoveSpeedNormal[3];
    helperAIMoveSpeedJump[4] = helperAIMoveSpeedNormal[4];
    helperAIMoveSpeedJump[5] = helperAIMoveSpeedNormal[5];
}
#endif

#if INCREDIBLES
S32 zCommonPlayer::SwingUpdate(F32, F32, F32)
{
    return 0;
}
#endif

F32 zCommonPlayer::LerpTableEval(F32 phase, const F32* lerpTable, S32 numLerp)
{
    xASSERT_FMT(!(numLerp & 1), "numLerp should be even");
    xASSERT_FMT(numLerp >= 4, "numLerp should be at least 4");

    S32 i = 0;
    while (i + 4 < numLerp && lerpTable[i + 2] < phase) {
        i += 2;
    }

    F32 ti = lerpTable[i];
    F32 tf = lerpTable[i + 2];
    F32 vi = lerpTable[i + 1];
    F32 vf = lerpTable[i + 3];
    F32 factor = (phase - ti) / (tf - ti);
    F32 result = factor * (vf - vi) + vi;
    return result;
}

void zCommonPlayer::HandleArrive(xBase* sender)
{
    autoMoveSpeed = 0.0f;
    autoMoveMode = eAutoMoveOff;
    if (!currAction) {
        zEntEvent(sender, this, eEventArrive);
    }
}

#if INCREDIBLES
xEnt* zCommonPlayer::get_floor_entity()
{
    return floor_entity;
}
#endif

bool zCommonPlayer::AutoDampenControls(F32* angle, F32* mag, F32)
{
    F32 radYaw = DEG2RAD(autoMovePointer->yaw);
    if (autoMoveMode == eAutoMoveInterp) {
        *mag = 0.0f;
        *angle = radYaw;
        return true;
    }

    xVec3 disp;
    xVec3Sub(&disp, &autoMovePointer->loc, (xVec3*)&model->Mat->pos);
    disp.y = 0.0f;
    F32 dist = xVec3Length(&disp);
    if (dist < EPSILON) {
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveInterp;
        *mag = 0.0f;
        *angle = radYaw;
        return true;
    }
    F32 maxParam = dist;
    if (maxParam > sAutoMoveMaxParam) {
        maxParam = sAutoMoveMaxParam;
    }
    xVec3 finalAim;
    finalAim.x = isin(radYaw);
    finalAim.y = 0.0f;
    finalAim.z = icos(radYaw);

    F32 dot = xVec3Dot(&finalAim, &disp);
    if (dot < EPSILON) {
        xVEC3ADDSCALED(&disp, &finalAim, -dot);
        disp.y = 0.0f;
        F32 len = xVec3Length(&disp);
        if (len < EPSILON) {
            if (dot > -EPSILON) {
                autoMoveSpeed = 0.0f;
                autoMoveMode = eAutoMoveInterp;
                *mag = 0.0f;
                *angle = radYaw;
                return true;
            }
            disp.x = -finalAim.z;
            disp.z = finalAim.x;
        } else {
            xVec3SMulBy(&disp, 1.0f / len);
        }
        xVec3Copy(&finalAim, &disp);
    }

    xFuncPiece pathX, pathZ;
    pathX.next = NULL;
    pathZ.next = NULL;
    xFuncPiece_EndPointsAllInitial(&pathX, 0.0f, maxParam, autoMovePointer->loc.x,
                                   model->Mat->pos.x, -finalAim.x, 0.0f);
    xFuncPiece_EndPointsAllInitial(&pathZ, 0.0f, maxParam, autoMovePointer->loc.z,
                                   model->Mat->pos.z, -finalAim.z, 0.0f);

    xFuncPiece_Derivative(&pathX, &pathX);
    xFuncPiece_Derivative(&pathZ, &pathZ);

    F32 x = -xFuncPiece_Eval(&pathX, maxParam);
    F32 z = -xFuncPiece_Eval(&pathZ, maxParam);
    *angle = xatan2(x, z);

    if (autoMoveSpeed < 2.0f) {
        F32 interp = autoMoveSpeed - 1.0f;
        *mag = interp * (moveSpeedNormal[4] - moveSpeedNormal[3]) + moveSpeedNormal[3];
    } else {
        F32 interp = autoMoveSpeed - 2.0f;
        *mag = interp * (moveSpeedNormal[5] - moveSpeedNormal[4]) + moveSpeedNormal[4];
    }

    return true;
}

#if INCREDIBLES
bool zCommonPlayer::DampenControls(F32* angle, F32* mag, F32 x, F32 y, F32)
{
    *angle = xatan2(x, y);

#if IN_JUL19
    if (globals.pad0->on & k_XPAD_R2) {
        x = y = 0.0f;
    } else {
#endif
    if (x > -globals.player.g.AnalogMin && x < globals.player.g.AnalogMin) {
        x = 0.0f;
    }

    if (y > -globals.player.g.AnalogMin && y < globals.player.g.AnalogMin) {
        y = 0.0f;
    }
#if IN_JUL19
    }
#endif

    if (!x && !y) {
        *angle = 0.0f;
        *mag = 0.0f;
        return false;
    }

    if (xabs(x) > xabs(y)) {
        *mag = xabs(x);
    } else {
        *mag = xabs(y);
    }
    *mag = (*mag - globals.player.g.AnalogMin) / (globals.player.g.AnalogMax - globals.player.g.AnalogMin);
    if (*mag < 0.0f) {
        *mag = 0.0f;
        *angle = 0.0f;
        return false;
    }

    if (*mag > 1.0f) {
        *mag = 1.0f;
    }

    return true;
}
#endif

void zCommonPlayer::InitMoveSupression(U32 num_segments)
{
    xASSERT(num_segments <= MAX_SUPRESS_CURVE_SEGS);
    if (num_segments > MAX_SUPRESS_CURVE_SEGS) {
        num_segments = MAX_SUPRESS_CURVE_SEGS;
    }

    move_supress.num_segments = num_segments;
    for (U32 i = 0; i < num_segments; i++) {
        move_supress.pointsInitialized[i] = false;
    }

    move_supress.cur_time = 0.0f;
}

void zCommonPlayer::InitMoveSupression(U32 point_num, F32 time, F32 value)
{
    if (point_num > move_supress.num_segments) {
        xFAIL();
        return;
    }

    if (point_num != 0 && time < move_supress.points[point_num - 1].time) {
        time = move_supress.points[point_num - 1].time;
    }

    if (value < 0.0f) {
        value = 0.0f;
    } else if (value > 1.0f) {
        value = 1.0f;
    }

    move_supress.points[point_num].time = time;
    move_supress.points[point_num].value = value;
    move_supress.pointsInitialized[point_num] = true;
}

void zCommonPlayer::Update_MoveSupression(F32 dt)
{
    if (move_supress.num_segments < 1) {
        return;
    }

    move_supress.cur_time += dt;

    U32 seg_first_point = 0;
    while (seg_first_point < move_supress.num_segments &&
           move_supress.cur_time >= move_supress.points[seg_first_point + 1].time) {
        seg_first_point++;
    }

    if (seg_first_point >= move_supress.num_segments) {
        move_supress.num_segments = 0;
        return;
    }

    F32 percent = (move_supress.cur_time - move_supress.points[seg_first_point].time) /
                  (move_supress.points[seg_first_point + 1].time - move_supress.points[seg_first_point].time);
    move_supress.cur_supression =
        move_supress.points[seg_first_point].value +
        percent * (move_supress.points[seg_first_point + 1].value - move_supress.points[seg_first_point].value);
}

F32 zCommonPlayer::ProcessMovementSupression(F32 unsupressed_magnitude)
{
    if (move_supress.num_segments < 1) {
        return unsupressed_magnitude;
    }

    if (!move_supress.verified_init) {
        for (U32 i = 0; i <= move_supress.num_segments; i++) {
            if (!move_supress.pointsInitialized[i]) {
                xVALIDATE_FAIL_L(4661);
                return unsupressed_magnitude;
            }
        }

        move_supress.verified_init = true;
    }

    return unsupressed_magnitude * move_supress.cur_supression;
}

void zCommonPlayer::LeanUpdate(F32 diffAngle, F32 dt)
{
    F32 desiredLean, diffLerp, diffAbs = xabs(diffAngle);

    if (diffAbs < LEAN_MIN_ANGLE)
        desiredLean = 0.0f;
    else if (diffAbs > LEAN_MAX_ANGLE)
        desiredLean = 1.0f;
    else
        desiredLean = (diffAbs - LEAN_MIN_ANGLE) * (1.0f / (LEAN_MAX_ANGLE - LEAN_MIN_ANGLE));

    if (diffAngle > 0.0f) {
        desiredLean = -desiredLean;
    }

#if INCREDIBLES
    if ((model->Anim->Single->State->UserFlags & 0xF) == 2 || (model->Anim->Single->State->UserFlags & 0xF) == 11 ||
        (model->Anim->Single->State->UserFlags & 0xF) == 3 || (model->Anim->Single->State->UserFlags & 0xF) == 12) {
#else
    if ((model->Anim->Single->State->UserFlags & 0xF) == 2 || (model->Anim->Single->State->UserFlags & 0xF) == 10 ||
        (model->Anim->Single->State->UserFlags & 0xF) == 3 || (model->Anim->Single->State->UserFlags & 0xF) == 12 ||
        (model->Anim->Single->State->UserFlags & 0xF) == 11) {
#endif
        desiredLean *= LEAN_MOVE_MAXDEFLECT;
    }

    desiredLean += 1.0f;

    diffLerp = dt * (LEAN_SMOOTH_CONSTANT * (desiredLean - leanLerp));
    if (diffLerp > 0.0f) {
        if (diffLerp < LEAN_SMOOTH_MINRATE * dt) {
            diffLerp = LEAN_SMOOTH_MINRATE * dt;
        }
        leanLerp += diffLerp;
        if (leanLerp > desiredLean) {
            leanLerp = desiredLean;
        }
    }
    else if (diffLerp < 0.0f) {
        if (diffLerp > -LEAN_SMOOTH_MINRATE * dt) {
            diffLerp = -LEAN_SMOOTH_MINRATE * dt;
        }
        leanLerp += diffLerp;
        if (leanLerp < desiredLean) {
            leanLerp = desiredLean;
        }
    }
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("SHAGGY8: Unsupported magnet type...\n")
#endif

bool zCommonPlayer::DoCriticalCollisionCheck() const
{
    return true;
}

#if RAT || ROTU
void zCommonPlayer::Init_Ledge()
{
    xAnimState* flip_up = xAnimTableGetState(model->Anim->Table, "LedgeUp01");
    if (flip_up && flip_up->Data && flip_up->Data->PhysicsData) {
        xAnimPhysicsData* phys = flip_up->Data->PhysicsData;
        xVec3Copy(&ledge.flipUpTrans, &phys->tranTable[phys->tranCount - 1]);
    } else {
        xVec3Copy(&ledge.flipUpTrans, &g_O3);
    }

    ledge.delay = 0.0f;

    ledge.state = LedgeState_None;

    ledge.flags.inLedgeAnim = false;
}

bool zCommonPlayer::LedgeMove(F32 dt)
{
    if (ledge.state == LedgeState_JumpInterp) {
        U32 animFlags = xEntGetAnimFlags(this);
        if ((animFlags & 0xF) != 4) {
            ledge.state = LedgeState_None;
            return true;
        }
    }

    xEntTurnToFace(this, &ledge.playerToLedge, LEDGE_TURN_SPEED, dt);

    xVec3 dest = ledge.grab_position;
    dest.y -= LEDGE_GRAB_OFFSET_UP;

    xVec3 working;
    working.Scale(ledge.playerToLedge, LEDGE_GRAB_OFFSET_AT);
    dest -= working;
    xVec3 diff;
    diff.Sub(dest, frame->mat.pos);

    if (ledge.state == LedgeState_JumpInterp) {
        if (update_motion.y < 0.0f && frame->mat.pos.y <= dest.y + LEDGE_GRAB_HEIGHT) {
            ledge.state = LedgeState_Grab;
        }
    }

    if (ledge.state == LedgeState_JumpInterp) {
        frame->dpos.x = 0.0f;
        frame->dpos.z = 0.0f;
        frame->dvel.x = 0.0f;
        frame->dvel.z = 0.0f;
        frame->vel.x = 0.0f;
        frame->vel.z = 0.0f;
        diff.y = 0.0f;
    } else {
        frame->setDpos().assign(0.0f);
        frame->dvel.assign(0.0f);
        frame->vel.assign(0.0f);
    }

    F32 length2 = diff.length2();
    F32 length = xsqrt(length2);
    F32 maxSpeed = LEDGE_MOVE_SPEED * dt;

    if (length > maxSpeed) {
        diff *= maxSpeed / length;
        frame->mat.pos += diff;
    } else {
        frame->mat.pos.x = dest.x;
        frame->mat.pos.z = dest.z;
        if (ledge.state != LedgeState_JumpInterp) {
            frame->mat.pos.y = dest.y;
        }
    }
    frame->mode |= k_XENT_SET_POS;
    return length > EPSILON;
}

void zCommonPlayer::Update_Ledge(F32 dt)
{
    ledge.flags.foundValidLedge = false;

#if RAT
    bool on_ledge_now = (xEntGetAnimFlags(this) & 0x80) != 0;
#else
    bool on_ledge_now = (xEntGetAnimFlags(this) & 0x100) != 0;
#endif

    if (ledge.flags.inLedgeAnim != on_ledge_now) {
#if RAT
        if (on_ledge_now) {
            zCamGetDefault()->track_target();
        } else {
            zCamGetDefault()->track_ground();
        }
#endif

        ledge.flags.inLedgeAnim = on_ledge_now;
    }

    if (cheatMode) {
        ledge.state = LedgeState_None;
        return;
    }

    if (ledge.state == LedgeState_None) {
        if (ledge.delay > 0.0f) {
            ledge.delay -= dt;
            if (ledge.delay <= 0.0f) {
                ledge.delay = 0.0f;
            } else {
                return;
            }
        }

        U32 animFlags = xEntGetAnimFlags(this);
        if ((animFlags & 0xF) != 4) {
            return;
        }
    }

#if RAT
    if (xEntGetAnimFlags(this) & 0x80) {
#else
    if (xEntGetAnimFlags(this) & 0x100) {
#endif
        return;
    }

    xVec3 centerPos;
    xVec3Copy(&centerPos, &frame->mat.pos);
    centerPos.AddScale(frame->mat.up, LEDGE_GRAB_OFFSET_UP);

    xVec3 horizontalDirection;
    xNearFloorPoly nfpoly;
    nfpoly.box.upper.x = centerPos.x + LEDGE_BOXWIDTH;
    nfpoly.box.upper.y = centerPos.y + LEDGE_BOXHEIGHT;
    nfpoly.box.upper.z = centerPos.z + LEDGE_BOXWIDTH;
    nfpoly.box.lower.x = centerPos.x - LEDGE_BOXWIDTH;
    nfpoly.box.lower.y = centerPos.y - LEDGE_BOXHEIGHT;
    nfpoly.box.lower.z = centerPos.z - LEDGE_BOXWIDTH;
    nfpoly.floorDot = 0.866f;
    nfpoly.facingDot = -1.0f;
    nfpoly.facingVec = frame->mat.at;
    xVec3Lerp(&nfpoly.center, &nfpoly.box.upper, &nfpoly.box.lower, 0.5f);

#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(g_RED);
        xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z, nfpoly.box.upper.x,
                 nfpoly.box.upper.y, nfpoly.box.upper.z);
    }
#endif

    if (xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x46)) {
        if (!Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection)) {
            nfpoly.box.upper.x += 0.2f * frame->mat.at.x - 0.2f;
            nfpoly.box.upper.z += 0.2f * frame->mat.at.z - 0.2f;
            nfpoly.box.lower.x += 0.2f * frame->mat.at.x + 0.2f;
            nfpoly.box.lower.z += 0.2f * frame->mat.at.z + 0.2f;
            nfpoly.center.x += 0.2f * frame->mat.at.x;
            nfpoly.center.z += 0.2f * frame->mat.at.z;

#if DEBUG || RELEASE
            if (drawLedgeTests) {
                xDrawSetColor(g_GREEN);
                xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z,
                         nfpoly.box.upper.x, nfpoly.box.upper.y, nfpoly.box.upper.z);
            }
#endif

            if (xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x46)) {
                Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection);
            }
        }
    }

    if (ledge.state == LedgeState_JumpInterp && !ledge.flags.foundValidLedge) {
        ledge.state = LedgeState_None;
#if RAT
        return;
#endif
    }

#if RAT
    Clear_gravityDisabled();
#endif
}

bool zCommonPlayer::Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3&)
{
#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(0, 255, 0);
        xDrawTri(&nfpoly.vert[0], &nfpoly.vert[1], &nfpoly.vert[2]);
    }
#endif

    if (!IsLedgeGrabbable(nfpoly)) {
        return false;
    }

    S32 firstPoint, secondPoint, thirdPoint;
    xVec3 closestEdge;

    if (nfpoly.nearedge >= 0) {
        firstPoint = nfpoly.nearedge % 3;
        secondPoint = (firstPoint + 1) % 3;
        thirdPoint = (secondPoint + 1) % 3;

        xVec3Sub(&closestEdge, &nfpoly.vert[firstPoint], &nfpoly.vert[secondPoint]);
        xVec3Normalize(&closestEdge, &closestEdge);
    } else {
        xASSERT_L(5066, nfpoly.nearvert >= 0);

        xVec3 prevEdge, nextEdge;
        S32 prevVert = abs((nfpoly.nearvert - 1) % 3);
        S32 nextVert = abs((nfpoly.nearvert + 1) % 3);

        xVec3Sub(&prevEdge, &nfpoly.vert[prevVert], &nfpoly.vert[nfpoly.nearvert]);
        xVec3Normalize(&prevEdge, &prevEdge);
        xVec3Sub(&nextEdge, &nfpoly.vert[nfpoly.nearvert], &nfpoly.vert[nextVert]);
        xVec3Normalize(&nextEdge, &nextEdge);

        F32 prevDot = xVec3Dot(&prevEdge, &frame->mat.right);
        F32 nextDot = xVec3Dot(&nextEdge, &frame->mat.right);
        if (prevDot > nextDot) {
            xVec3Copy(&closestEdge, &prevEdge);
            firstPoint = prevVert;
            secondPoint = nfpoly.nearvert;
            thirdPoint = (nfpoly.nearvert + 1) % 3;
        } else {
            xVec3Copy(&closestEdge, &nextEdge);
            firstPoint = nfpoly.nearvert;
            secondPoint = nextVert;
            thirdPoint = (nextVert + 1) % 3;
        }
    }

    xVec3Cross(&ledge.playerToLedge, &closestEdge, &g_Y3);
    ledge.playerToLedge.safe_normalize(frame->mat.at);

    F32 neardx = nfpoly.nearpt.x - centerPos.x;
    F32 neardz = nfpoly.nearpt.z - centerPos.z;
    F32 nearmag = xsqrt(xsqr(neardx) + xsqr(neardz));
    F32 nearDotFacing = neardx * nfpoly.facingVec.x + neardz * nfpoly.facingVec.z;
    if (nearmag < EPSILON || nearDotFacing / nearmag < LEDGE_MIN_COSANGLE) {
        return false;
    }

    S32 start = 0, end = 3;

    xVec3 right_offset;
    xVec3Cross(&right_offset, &g_Y3, &ledge.playerToLedge);
    right_offset.safe_normalize(frame->mat.right);

    bool failed = false;
    for (S32 i = start; !failed && i < end; i++) {
        xRay3 groundray;
        xCollis groundcoll;
        xVec3Copy(&groundray.origin, &centerPos);
        groundray.origin.y += 0.05f + LEDGE_BOXHEIGHT;
        groundray.origin.AddScale(ledge.playerToLedge, LEDGE_GRAB_OFFSET_AT + LEDGE_GROUNDRAY_AT);
        groundray.origin.AddScale(right_offset, (i - 1) * bound.sph.r);
        groundray.dir.x = 0.0f;
        groundray.dir.y = -1.0f;
        groundray.dir.z = 0.0f;
        groundray.min_t = 0.0f;
        groundray.max_t = 0.05f + (LEDGE_GROUNDRAY_LENGTH + LEDGE_BOXHEIGHT);
        groundray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
        groundcoll.flags = 0;
        groundcoll.dist = HUGE;
        groundcoll.optr = NULL;
        groundcoll.mptr = NULL;

#if DEBUG || RELEASE
        if (drawLedgeGroundRays) {
            xVec3 dest;
            xVec3SMul(&dest, &groundray.dir, groundray.max_t);
            xVec3Add(&dest, &dest, &groundray.origin);
            xDrawSetColor(255, 255, 255);
            xDrawArrowXY(&groundray.origin, &dest, false, 1.0f);
        }
#endif

        xRayHitsSceneFlags(sc, &groundray, &groundcoll, 0x10, 0x46);

        if (groundcoll.dist < HUGE) {
            failed = true;
        }
    }

    if (failed) {
        return true;
    }

    xVec3 point = nfpoly.nearpt;
    xVec3 rightDirGuess = g_O3;
    right_offset.Sub(nfpoly.vert[secondPoint], nfpoly.vert[firstPoint]);
    right_offset.safe_normalize(frame->mat.right);
    if (xVec3Dot(&right_offset, &frame->mat.right) < 0.0f)
        xVec3Inv(&right_offset, &right_offset);
    right_offset *= LEDGE_HAND_BOX_RIGHT;
    xVec3 box_width = { LEDGE_HAND_BOX_WIDTH, LEDGE_HAND_BOX_WIDTH, LEDGE_HAND_BOX_WIDTH };
    xVec3 hand_box_fudge;
    xVec3SMul(&hand_box_fudge, &frame->mat.at, LEDGE_HAND_BOX_AT);
    hand_box_fudge.y += LEDGE_HAND_BOX_UP;
    nfpoly.box.upper.AddAddAdd(point, right_offset, hand_box_fudge, box_width);
    nfpoly.box.lower.AddAddSub(point, right_offset, hand_box_fudge, box_width);

    nfpoly.floorDot = 0.866f;
    nfpoly.facingDot = -1.0f;
    nfpoly.facingVec = frame->mat.at;
    xVec3Add(&nfpoly.center, &point, &right_offset);

#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(g_BLUE);
        xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z, nfpoly.box.upper.x,
                 nfpoly.box.upper.y, nfpoly.box.upper.z);
    }
#endif

    if (!xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x46)) {
        return true;
    }

    if (!IsLedgeGrabbable(nfpoly)) {
        return true;
    }

    xVec3AddTo(&rightDirGuess, &point);
    xVec3SubFrom(&rightDirGuess, &nfpoly.nearpt);

    nfpoly.box.upper.SubAddAdd(point, right_offset, hand_box_fudge, box_width);
    nfpoly.box.lower.SubAddSub(point, right_offset, hand_box_fudge, box_width);

    nfpoly.floorDot = 0.866f;
    nfpoly.facingDot = -1.0f;
    nfpoly.facingVec = frame->mat.at;
    xVec3Sub(&nfpoly.center, &point, &right_offset);

#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(g_PIMP_GOLD);
        xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z, nfpoly.box.upper.x,
                 nfpoly.box.upper.y, nfpoly.box.upper.z);
    }
#endif

    if (!xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x46)) {
        return true;
    }

    if (!IsLedgeGrabbable(nfpoly)) {
        return true;
    }

    xVec3SubFrom(&rightDirGuess, &point);
    xVec3AddTo(&rightDirGuess, &nfpoly.nearpt);

    ledge.grab_position = point;

    rightDirGuess.y = 0.0f;
    rightDirGuess.safe_normalize(frame->mat.right);
    xVec3Cross(&ledge.playerToLedge, &rightDirGuess, &g_Y3);

    xVec3 toFirst, toSecond, toThird;
    xVec3Sub(&toFirst, &nfpoly.vert[firstPoint], &centerPos);
    xVec3Sub(&toSecond, &nfpoly.vert[secondPoint], &centerPos);
    xVec3Sub(&toThird, &nfpoly.vert[thirdPoint], &centerPos);

    S32 count = (xsignbit(xVec3Dot(&toFirst, &ledge.playerToLedge))) +
                (xsignbit(xVec3Dot(&toSecond, &ledge.playerToLedge))) +
                (xsignbit(xVec3Dot(&toThird, &ledge.playerToLedge)));

    if (count != 0 && count != 3) {
        return true;
    }

    if (count > 0) {
        xVec3Sub(&ledge.playerToLedge, &g_O3, &ledge.playerToLedge);
    }

    if (ledge.state == LedgeState_None) {
        ledge.state = LedgeState_JumpInterp;
    }
    ledge.flags.foundValidLedge = true;

#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(0x80, 0, 0x80);
        xDrawLine(nfpoly.vert[0].x, nfpoly.vert[0].y + 0.01f, nfpoly.vert[0].z, nfpoly.vert[1].x,
                  nfpoly.vert[1].y + 0.01f, nfpoly.vert[1].z);
        xDrawLine(nfpoly.vert[1].x, nfpoly.vert[1].y + 0.01f, nfpoly.vert[1].z, nfpoly.vert[2].x,
                  nfpoly.vert[2].y + 0.01f, nfpoly.vert[2].z);
        xDrawLine(nfpoly.vert[2].x, nfpoly.vert[2].y + 0.01f, nfpoly.vert[2].z, nfpoly.vert[0].x,
                  nfpoly.vert[0].y + 0.01f, nfpoly.vert[0].z);

        if (nfpoly.nearedge >= 0)
            xDrawSetColor(0x80, 0, 0);
        else
            xDrawSetColor(0, 0, 0x80);
        xDrawSphere2(nfpoly.nearpt.x, nfpoly.nearpt.y, nfpoly.nearpt.z, 0.15f, 5);
    }
#endif

    return true;
}
#endif

void zCommonPlayer::StepFX::Init_StepFX()
{
    decals = xMEMNEW(eMemMgrTag_Decal) zDecalEmitterList;
    decals->Init();

    currentSurface = NULL;
    lastSurface = NULL;

#if RAT || ROTU
    dust_emit_time_L = 0.05f;
    dust_time_L = 0.0f;
    dust_emit_remaining_L = 0.0f;

    dust_emit_time_R = 0.05f;
    dust_time_R = 0.0f;
    dust_emit_remaining_R = 0.0f;
#endif
}

void zCommonPlayer::StepFX::zDecalEmitterWithID::Set(const zFootstepsData& foot)
{
    textureID = foot.texture;
    ec.texture = (RwTexture*)xSTFindAsset(foot.texture);
    ec.life = foot.duration;
}

zCommonPlayer::StepFX::zDecalEmitterWithID* zCommonPlayer::StepFX::zDecalEmitterList::Get(const zFootstepsData& foot)
{
    if (xfeq0(foot.duration) || foot.texture == 0) {
        return NULL;
    }
    for (U32 i = 0; i < NUM_FOOTSTEP_EMITTERS; i++) {
        if (foot.texture == decal_emitters[i].textureID && foot.duration == decal_emitters[i].ec.life) {
            return &decal_emitters[i];
        }
    }

    decal_emitters[currentIndex].Set(foot);
    zDecalEmitterWithID* emitter = &decal_emitters[currentIndex];
    currentIndex = (currentIndex + 1) % NUM_FOOTSTEP_EMITTERS;
    return emitter;
}

void zCommonPlayer::StepFX::zDecalEmitterList::Init()
{
    currentIndex = 0;

    static const xDecal::curve_node footstep_curve[3] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
    };

    curve.reset(6, footstep_curve, ARRAY_LENGTH(footstep_curve));

    for (U32 i = 0; i < NUM_FOOTSTEP_EMITTERS; i++) {
        xDecal::emit_context& ec = decal_emitters[i].ec;
        memset(&ec, 0, sizeof(ec));
        ec.owner = IDTAG('F','O','O','T');
        ec.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
        ec.priority = 0;
        ec.life = 10.0f;
        ec.max_dist = 0.2f;
        ec.size.assign(0.3f, 0.3f);
        ec.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        ec.texture = NULL;
        ec.uv[0].assign(0.0f, 0.0f);
        ec.uv[1].assign(1.0f, 1.0f);
        ec.curve = &curve;
    }
}

void zCommonPlayer::StepFX::Update_StepFXLeaveCurrentSurface()
{
    if (!currentSurface) {
        return;
    }

    if (lastSurface) {
        return;
    }

    if (currentSurface->off_surface_time > 0.0f) {
        lastSurface = currentSurface;
        lastSurfaceTime = currentSurface->off_surface_time;
        currentSurface = NULL;
        return;
    }

    lastSurface = NULL;
    currentSurface = NULL;
}

zSurfAssetIN* zCommonPlayer::StepFX::Update_StepFXGetNewSurface(zCommonPlayer* player)
{
    if (!player->Get_floor_collision()) {
        return NULL;
    }

    xSurface* floor = player->GetFloorSurface();
    xFAIL_RETURN_VALUE_IF_L(5466, floor == NULL, NULL);

    if (floor->state) {
        return NULL;
    }

    zSurfaceProps* prop = (zSurfaceProps*)floor->moprops;
    if (!prop || !prop->asset) {
        return NULL;
    }

    return prop->asset;
}

void zCommonPlayer::StepFX::Update_StepFXUpdateLastSurface(F32 dt)
{
    if (!lastSurface) {
        return;
    }

    lastSurfaceTime -= dt;

    if (lastSurfaceTime < 0.0f) {
        lastSurface = NULL;
    }
}

void zCommonPlayer::StepFX::Update_StepFXSurfaces(F32 dt, zCommonPlayer* player)
{
    zSurfAssetIN* newSurface = Update_StepFXGetNewSurface(player);

    if (!newSurface) {
        Update_StepFXLeaveCurrentSurface();
        Update_StepFXUpdateLastSurface(dt);
        return;
    }

    if (newSurface == currentSurface) {
        Update_StepFXUpdateLastSurface(dt);
        return;
    }

    if (newSurface == lastSurface) {
        currentSurface = newSurface;
        lastSurface = NULL;
        return;
    }

    Update_StepFXLeaveCurrentSurface();
    currentSurface = newSurface;
}

void zCommonPlayer::StepFX::Update_StepFX(F32 dt, U32 leftAnkleIndex, U32 leftToeIndex, U32 rightAnkleIndex, U32 rightToeIndex, zCommonPlayer* player)
{
    xVec3 rightAnklePos, leftAnklePos, rightToePos, leftToePos;
    bool emit_left, emit_right;
    xSndGroupHandle walk_sound_id;
    zDecalEmitterWithID* decal_emitter;
    const char* name;
    xPlane floor_plane;

    Update_StepFXSurfaces(dt, player);

    RwV3dTransformPoints((RwV3d*)&rightAnklePos, &player->model->Mat[rightAnkleIndex].pos, 1, player->model->Mat);
    RwV3dTransformPoints((RwV3d*)&leftAnklePos, &player->model->Mat[leftAnkleIndex].pos, 1, player->model->Mat);
    RwV3dTransformPoints((RwV3d*)&rightToePos, &player->model->Mat[rightToeIndex].pos, 1, player->model->Mat);
    RwV3dTransformPoints((RwV3d*)&leftToePos, &player->model->Mat[leftToeIndex].pos, 1, player->model->Mat);

    emit_left = Update_StepFXDetect(dt, footsteps[0], leftAnklePos, leftToePos, player);
    emit_right = Update_StepFXDetect(dt, footsteps[1], rightAnklePos, rightToePos, player);

    if (!player->Get_floor_collision()) {
        return;
    }

    if (!emit_left && !emit_right) {
        return;
    }

    player->HandleFootstepCustom(currentSurface);

#if RAT
    if (player->model->Anim->Single->State->UserFlags & 0x400) {
#elif ROTU
    if (player->model->Anim->Single->State->UserFlags & 0x4000) {
#else
    stats::add("Steps", 1.0f);

    if (player->model->Anim->Single->State->UserFlags & 0x40000) {
#endif
        return;
    }

    if (lastSurface) {
        walk_sound_id = xSndMgrGetSoundGroup(lastSurface->off_surface.sound);
        decal_emitter = decals->Get(lastSurface->off_surface);
    }
    else if (currentSurface) {
        walk_sound_id = xSndMgrGetSoundGroup(currentSurface->on_surface.sound);
#if RAT || ROTU
        name = xSceneID2Name(xglobals->sceneCur, currentSurface->on_surface.sound);
#endif
        decal_emitter = decals->Get(currentSurface->on_surface);
    } else {
        return;
    }

#if RAT || ROTU
    floor_plane.Init(player->GetFloorNormal(), *player->GetFloorPosition());

    if (emit_left == true)
        dust_time_L = dust_emit_time_L;
    // BUG: sets the left foot's timer
    if (emit_right == true)
        dust_time_L = dust_emit_time_R;
    Update_StepFXDust(dt, leftAnklePos, leftToePos, floor_plane, player, dust_time_L, dust_emit_remaining_L);
    Update_StepFXDust(dt, rightAnklePos, rightToePos, floor_plane, player, dust_time_R, dust_emit_remaining_R);
#endif

    if (walk_sound_id == -1 && !decal_emitter) {
        return;
    }

#if INCREDIBLES
    floor_plane.Init(player->GetFloorNormal(), *player->GetFloorPosition());
#endif

    if (emit_left == true) {
        Update_StepFXEmit(dt, leftAnklePos, leftToePos, floor_plane, walk_sound_id, NULL, decal_emitter, player);
    }

    if (emit_right == true) {
        Update_StepFXEmit(dt, rightAnklePos, rightToePos, floor_plane, walk_sound_id, NULL, decal_emitter, player);
    }
}

bool zCommonPlayer::StepFX::Update_StepFXDetect(F32, zFootstepDetect& footstep, const xVec3& anklePos, const xVec3& toePos, zCommonPlayer* player)
{
    F32 toeDist = toePos.y - player->GetFloorPosition()->y;

    if (toeDist > 0.08f) {
        footstep.was_lifted = true;
        return false;
    }

    if (!footstep.was_lifted) {
        return false;
    }

    xVec3 toOldPos;
    xVec3Sub(toOldPos, anklePos, footstep.last_emit_position);

    F32 distToOldPosSqu = toOldPos.length2();

    if (distToOldPosSqu < 1.0f) {
        return false;
    }

    footstep.was_lifted = false;
    footstep.last_emit_position = anklePos;

    return true;
}

#if RAT || ROTU
void zCommonPlayer::StepFX::Update_StepFXDust(F32 dt, const xVec3& unprojAnklePos, const xVec3&, const xPlane& floor_plane, zCommonPlayer* player, F32 dust_time, F32 dust_emit_remaining)
{
    dust_time -= dt;
    if (dust_time > 0.0f) {
        xVec3 anklePos;
        floor_plane.Project(anklePos, unprojAnklePos);
        zFX::light_dust::emit(anklePos, player->GetFloorNormal(), dust_emit_remaining, g_O3, dt, &sFootstepDustConfig);
    }
}
#endif

#if INCREDIBLES
void zCommonPlayer::StepFX::Update_StepFXEmit(F32, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& floor_plane, xSndGroupHandle walk_sound_id, zParEmitter*, zDecalEmitterWithID* decal, zCommonPlayer* player)
#else
void zCommonPlayer::StepFX::Update_StepFXEmit(F32, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& floor_plane, xSndGroupHandle walk_sound_id, zParEmitter*, zDecalEmitterWithID*, zCommonPlayer*)
#endif
{
    xVec3 anklePos, toePos;
    floor_plane.Project(anklePos, unprojAnklePos);
    floor_plane.Project(toePos, unprojToePos);

    xSndMgrPlay(walk_sound_id, 0, NULL);

#if INCREDIBLES
    if (decal) {
        xMat4x3 mat;
        mat.at = player->GetFloorNormal();
        mat.at.negate();
        mat.up = toePos - anklePos;
        mat.right = mat.up.cross(mat.at);
        mat.up.normalize();
        mat.right.normalize();
        xVec3Add(mat.pos, anklePos, toePos);
        xVec3ScaleC(mat.pos, 0.5f);
        mat.pos -= mat.at * 0.1f;
        xDecal::emit(decal->ec, mat, 0x26);
    }
#endif
}

#if RAT || ROTU
void zCommonPlayer::ResetInvincibilityTimer()
{
    hitTimer = globals.settings.DamageInvincibility;
}
#endif

#if INCREDIBLES
#if !IN_JUL19
F32 zCommonPlayer::get_invincibility_time()
{
    return globals.player.g.DamageInvincibility;
}
#endif
#endif

#if ROTU
void zCommonPlayer::ResetRespawnTimer()
{
    respawnTimer = 4.0f;
}
#endif

#if !RAT
void zCommonPlayer::Update_Control()
{
#if INCREDIBLES
    if (globals.player.ControlOnEvent) {
        zPlayerControlOn(CONTROL_OWNER_EVENT);
        globals.player.ControlOnEvent = 0;
    }
#else
    if (controlOnEvent) {
        TurnControlOn(CONTROL_OWNER_EVENT);
        controlOnEvent = 0;
    }
#endif
}
#endif

#if INCREDIBLES
void zCommonPlayer::AddStates(xAnimTable* table)
{
    zPlayer::AddStates(table);

    xAnimTableNewStateMany(table, "Idle01", 2, AnimState_EndTranToSelf, 0x2004000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anIdleBeforeHandler12);
    xAnimTableNewState(table, "Idle03", AnimState_EndTransition, 0x2004000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anIdleBeforeHandler3);
    xAnimTableNewState(table, "Idle04", AnimState_EndTransition, 0x2004000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anIdleBeforeHandler4);
    xAnimTableNewStateMany(table, "Idle05", 2, AnimState_EndTransition, 0x400A, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewStateMany(table, "Walk01", 2, AnimState_EndLoop, 0x4022, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Move01", AnimState_EndLoop, 0x4002, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewStateMany(table, "Run01", 2, AnimState_EndLoop, 0x8023, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Cheat01", AnimState_EndLoop, 0x3, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Menu01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Turret01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableNewState(table, "Land01", AnimState_EndTransition, 0x400B, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLandBeforeEnter);
    xAnimTableNewState(table, "Land02", AnimState_EndTransition, 0x800C, 1.0f, NULL, NULL, 0.0f, NULL, NULL, anLandBeforeEnter);
    xAnimTableNewState(table, "LandHigh01", AnimState_EndTransition, 0x4000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "LandHigh02", AnimState_EndTransition, 0x4000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    xAnimTableNewState(table, "LedgeGrab01", AnimState_EndTransition, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeGrabMatrixManipulator);
    xAnimTableNewStateMany(table, "LedgeIdle01", 2, AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeLeft01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeRight01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeThrowReach01", AnimState_EndTransition, 0x2400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeThrowAbort01", AnimState_EndTransition, 0x2400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeThrowToss01", AnimState_EndTransition, 0x2400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeDown01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeDownMatrixManipulator);
    xAnimTableNewState(table, "LedgeUp01", AnimState_EndTransition, 0x440, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeUpMatrixManipulator);
    xAnimTableNewState(table, "LedgeJumpUp01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeJumpMatrixManipulator);
    xAnimTableNewState(table, "LedgeJumpUpCycle01", AnimState_EndLoop, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "LedgeJumpUpGrab01", AnimState_EndTransition, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
    xAnimTableNewState(table, "LedgeJumpAway01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeJumpMatrixManipulator);
    xAnimTableNewState(table, "LedgeDeath01", AnimState_EndTransition, 0x240, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeDownMatrixManipulator);
    xAnimTableNewState(table, "LedgeHit01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, anLedgeMatrixManipulator);
#endif
    triggeredAnims[0] = xAnimTableNewState(table, "Triggered01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    triggeredAnims[1] = xAnimTableNewState(table, "Triggered02", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    triggeredAnims[2] = xAnimTableNewState(table, "Triggered03", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    triggeredAnims[3] = xAnimTableNewState(table, "Triggered04", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zCommonPlayer::AddTransitions(xAnimTable* table)
{
    zPlayer::AddTransitions(table);

    xAnimTableNewTransition(table, "Idle01", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle02", "Idle02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle01", "Idle03", anInactiveCheck, anInactiveCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle02", "Idle04", anInactiveCheck, anInactiveCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle02", "Idle01", anIdleNormalCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle01", "Idle02", anIdleEnemyCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle03 Idle05", "Idle01", NULL, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle04 Idle06", "Idle02", NULL, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk# Move# Run#", "Idle01", anIdleNormalCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk# Move# Run#", "Idle02", anIdleEnemyCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk# Run#", "Idle05", anIdleNormalStopCheck, anIdleStopCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk# Run#", "Idle06", anIdleEnemyStopCheck, anIdleStopCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk# Move01 Run# Land# LandHigh02", "Walk01", anWalkNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk# Move01 Run# Land# LandHigh02", "Walk02", anWalkEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Walk# Move01 Run# Land# LandHigh02", "Move01", anSlipCheck, NULL, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move01 Land<#;02> LandHigh02", "Run01", anRunNormalCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move01 Land<#;02> LandHigh02", "Run02", anRunEnemyCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move01 Land# LandHigh02", "Move01", anSlipCheck, NULL, 0, 0, 0.0f, 0.0f, 1100, 0, 0.15f);
    xAnimTableNewTransition(table, "Land#", "Idle01", anIdleNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Land01", "Idle02", anIdleEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Land02", "Idle02", anIdleEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Land02", "Run01", anRunNormalCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Land02", "Run02", anRunEnemyCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
#if IN_JUL19
    xAnimTableNewTransition(table, "Ledge*Grab*", "LedgeIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle01", "LedgeIdle02", anInactiveCheck, anInactiveCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle#", "LedgeUp01", anLedgeUpCheck, anLedgeGrabUpCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeGrab01 LedgeLeft01 LedgeRight01 LedgeJumpUpGrab01", "LedgeUp01", anLedgeUpCheck, anLedgeGrabUpCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.08f);
    xAnimTableNewTransition(table, "Ledge*Grab* LedgeIdle#", "LedgeDown01", anLedgeDownCheck, anLedgeDownCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeLeft01 LedgeRight01", "LedgeDown01", anLedgeDownCheck, anLedgeDownCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "Ledge*Grab* LedgeIdle#", "LedgeLeft01", anLedgeLeftCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeLeft01", "LedgeIdle01", anLedgeLeftDoneCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Ledge*Grab* LedgeIdle#", "LedgeRight01", anLedgeRightCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeRight01", "LedgeIdle01", anLedgeRightDoneCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Ledge*", "LedgeJumpUp01", anLedgeJumpUpCheck, anLedgeJumpUpCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
    xAnimTableNewTransition(table, "Ledge*", "LedgeJumpAway01", anLedgeJumpAwayCheck, anLedgeJumpAwayCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeJumpUp01", "LedgeJumpUpCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeJumpUp01", "LedgeJumpUpGrab01", anLedgeGrabCheck, anLedgeGrabCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeJumpUpCycle01", "LedgeJumpUpGrab01", anLedgeGrabCheck, anLedgeGrabCB, 0, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeIdle# LedgeLeft01 LedgeRight01 LedgeGrab01", "LedgeThrowReach01", anLedgeThrowCheck, anLedgeThrowCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowReach01", "LedgeThrowAbort01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowReach01", "LedgeThrowToss01", anLedgeThrowGrabCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowAbort01", "LedgeIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeThrowToss01", "LedgeIdle01", NULL, anLedgeThrowDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Ledge<*;(Up#|Grab#)>", "LedgeHit01", anHitAnyCheck, anHitCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LedgeHit01", "LedgeIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Ledge<*;(Up#|Grab#)>", "LedgeDeath01", anDeathCheck, anDeathCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
#endif
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move# Land#", "Triggered01", anTriggeredAnimCheck, NULL, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move# Land#", "Triggered02", anTriggeredAnimCheck, NULL, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move# Land#", "Triggered03", anTriggeredAnimCheck, NULL, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle* Run# Walk# Move# Land#", "Triggered04", anTriggeredAnimCheck, NULL, 0, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "Triggered#", "Idle01", NULL, anTriggeredAnimDoneCB, AnimTransition_Default, 0, 0.0f, 0.0f, 2000, 0, 0.15f);
    xAnimTableNewTransition(table, "<*;Turret01>", "Turret01", anTurretStartCheck, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.0f);
    xAnimTableNewTransition(table, "Turret01", "Idle01", anTurretEndCheck, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.0f);
}
#else
void zCommonPlayer::AddStates(xAnimTable* table)
{
    InitActions();

    actionManager.AddStates(table);
}

#if RAT
void zCommonPlayer::AddTransitions(xAnimTable*)
#else
void zCommonPlayer::AddTransitions(xAnimTable* table)
#endif
{
#if ROTU
    actionManager.AddTransitions(table);
#endif
}
#endif

#if !RAT
#if INCREDIBLES
void zCommonPlayer::SetJump(jump* new_jump)
#else
void zCommonPlayer::SetJump(zJump* new_jump)
#endif
{
    zPlayer::SetJump(new_jump);
    if (new_jump) {
        stepfx.footsteps[0].last_emit_position = xVec3::m_Null;
        stepfx.footsteps[1].last_emit_position = xVec3::m_Null;
    }
}
#endif

#if RAT || ROTU
zCommonPlayerUpgradeLevel zCommonPlayer::GetUpgradeLevel(zCommonPlayerUpgradeType forThisType)
{
    xASSERT_FMT_L(5884, forThisType < ezCommonPlayerUpgradeType_Count, "Unrecognized attack type (zCommonPlayerAttackLevel)");

    return (zCommonPlayerUpgradeLevel)powerUpTbl[forThisType];
}

void zCommonPlayer::LoadUpgrades()
{
    SetUpgrade(ezCommonPlayerUpgradeType_Health, (zCommonPlayerUpgradeLevel)powerUpTbl[ezCommonPlayerUpgradeType_Health]);
}

void zCommonPlayer::SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level)
{
    xASSERT_FMT_L(5896, forThisType < ezCommonPlayerUpgradeType_Count, "Unrecognized attack type (zCommonPlayerAttackLevel)");

    zCombat* zcombat = GetCombat();
    if (forThisType == ezCommonPlayerUpgradeType_Health && zcombat) {
        zcombat->maximumHitPoints = HIT_POINT_LEVEL[level];
        if (!Get_defeated()) {
            zcombat->currentHitPoints = zcombat->maximumHitPoints;
        }
    }
    powerUpTbl[forThisType] = level;
}

void zCommonPlayer::InitAttackFX(AttackFX* list, U32 len)
{
    AttackFX* atk = list;
    for (S32 i = 0; i < (S32)len; i++, atk++) {
        xASSERT_L(5918, atk->bone < model->Anim->BoneCount);

        xAnimState* found = xAnimTableGetStateID(model->Anim->Table, atk->anim);
        if (!found)
            continue;
        AttackFX* prev = list;
        for (S32 j = 0; j < i; j++, prev++) {
            if (prev->anim == atk->anim && prev->start == atk->start && prev->end == atk->end && prev->dt == atk->dt) {
                break;
            }
        }
        if (prev != atk) {
            atk->num = prev->num;
            atk->mat = prev->mat;
            iprintf("### attackFX anim cache saved %5d bytes\n", atk->num * sizeof(xMat4x3));
            continue;
        }
        atk->num = (atk->end - atk->start) / atk->dt + 0.5f;
        atk->mat = (xMat4x3*)xMEMALLOC_L(atk->num * sizeof(xMat4x3), 0, eMemMgrTag_Anim, 0, 5941);
        iprintf("### attackFX anim cache anim %08X dt %6.3f:  %5d bytes\n", atk->anim, atk->dt, atk->num * sizeof(xMat4x3));

        xMat4x3 matrices[IANIM_MAX_BONES];
        xVec3* tran = (xVec3*)xMEMPUSHTEMP_L(IANIM_MAX_BONES * (sizeof(xVec3) + sizeof(xQuat)), 0, 5945);
        xQuat* quat = (xQuat*)(tran + IANIM_MAX_BONES);

        F32 time = atk->start;
        for (S32 j = 0; j < (S32)atk->num; j++) {
            iAnimEval(found->Data->RawData[0], time, 0, tran, quat);
            iModelAnimMatrices(model->Data, quat, tran, (RwMatrix*)&matrices[1]);

            xMat4x3Copy(&atk->mat[j], &matrices[atk->bone]);

            time += atk->dt;
        }
        xMEMPOPTEMP(tran);
    }
}

U32 zCommonPlayer::GetExperiencePointsToUpgrade()
{
    return globals.economics->GetPointsToUpgrade(expPoints);
}

void zCommonPlayer::GiveExperiencePoints(U32 points)
{
    points = globals.XPMultiplier * points;

    xASSERT_L(5981, (U32)zEconomics::lastUpgradeValue >= expPoints);
    expPoints += points;

    if (expPoints > (U32)zEconomics::lastUpgradeValue) {
        expPoints = zEconomics::lastUpgradeValue;
    }
}

S32 zCommonPlayer::GetAvailableUpgradePoints()
{
    S32 earnedUpgrades = 0;
    U32 i;

    earnedUpgrades = globals.economics->GetUpgradesEarned(expPoints);

    S32 boughtUpgrades = 0;
    for (i = 0; i < ezCommonPlayerUpgradeType_Count; i++) {
        boughtUpgrades += GetUpgradeLevel((zCommonPlayerUpgradeType)i);
    }

    return earnedUpgrades - boughtUpgrades;
}

void zCommonPlayer::GiveNuke(U32 num)
{
    nukes += num;

    U32 nukeCapacity = GetNukeCapacity();
    if (nukes > nukeCapacity) {
        nukes = nukeCapacity;
    }
}

S32 zCommonPlayer::TakeNuke(U32 num)
{
    if (num > nukes) {
        return FALSE;
    }

    nukes -= num;
    return TRUE;
}

void zCommonPlayer::MoveJaw(xJawSpeaker speaker, xVec3* jawTranslation, xQuat* jawQuat)
{
    F32 jawValue = zConversationGetJaw(speaker);
    if (xfeq0(jawValue))
        return;
    if (gCheats.bigMouth) {
        xQuat* headQuat = jawQuat - 1;
        xQuat talkQuat;
        xQuatFromAxisAngle(&talkQuat, &xVec3::m_UnitAxisX, jawValue * JAW_ROTATION_MAX);
        xQuatMul(jawQuat, jawQuat, &talkQuat);
        xQuatConj(&talkQuat, &talkQuat);
        xQuatMul(headQuat, headQuat, &talkQuat);
    } else {
        F32 cameraDist = frame->mat.pos.Distance(globals.cam->mat.pos);
        F32 maxTranslation = (CLAMP(cameraDist, JAW_CAMERA_DIST_NEAR, JAW_CAMERA_DIST_FAR) - JAW_CAMERA_DIST_NEAR) / (JAW_CAMERA_DIST_FAR - JAW_CAMERA_DIST_NEAR);
        maxTranslation *= JAW_TRANSLATION_FAR - JAW_TRANSLATION_NEAR;
        maxTranslation += JAW_TRANSLATION_NEAR;
        jawTranslation->AddScale(frame->mat.up, -maxTranslation * jawValue);
    }
}
#endif

#if RAT
F32 zCommonPlayer::GetNoiseLevel()
{
    F32 noise = 0.0f;
    if (actionManager.GetCurrentActionID() == ezCommonPlayerActions_Run) {
        noise = (model->Anim->Single->CurrentSpeed - 1.0f) / 0.5f;
    }

    return noise;
}
#endif

#if ROTU
S32 zCommonPlayer::IsPunching()
{
    return actionManager.GetCurrentActionID() == ezCommonPlayerActions_Punch;
}

S32 zCommonPlayer::IsIdle()
{
    return actionManager.GetCurrentActionID() == ezCommonPlayerActions_Idle;
}

S32 zCommonPlayer::IsFalling()
{
    return actionManager.GetCurrentActionID() == ezCommonPlayerActions_Fall;
}
#endif

#if INCREDIBLES
U32 zCommonPlayer::LandCB(xAnimTransition*, xAnimSingle*)
{
    dust_time = dust_emit_time;
    return 0;
}

U32 zCommonPlayer::HitFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_FrontGround && !IsDead();
}

U32 zCommonPlayer::HitBackCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_BackGround && !IsDead();
}

U32 zCommonPlayer::LaunchFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_FrontAir;
}

U32 zCommonPlayer::LaunchBackCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_BackAir;
}

U32 zCommonPlayer::HitEitherFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_FrontAir || currentHitType == eHitType_FrontGround;
}

U32 zCommonPlayer::HitEitherBackCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_BackAir || currentHitType == eHitType_BackGround;
}

U32 zCommonPlayer::HitAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType != eHitType_None && !IsDead();
}

U32 zCommonPlayer::JumpFallCheck(xAnimTransition*, xAnimSingle*)
{
    return !GetJump() || GetJump()->State() == FALL_START || GetJump()->State() == FALL;
}

U32 zCommonPlayer::HitRunCheck(xAnimTransition*, xAnimSingle*)
{
    return speed && (currentHitType == eHitType_FrontGround || currentHitType == eHitType_BackGround) && !IsDead();
}

U32 zCommonPlayer::HitDoneCheck(xAnimTransition*, xAnimSingle*)
{
    return currentHitType == eHitType_None;
}

U32 zCommonPlayer::HitLandCB(xAnimTransition*, xAnimSingle*)
{
    xVec3Init(&frame->vel, 0.0f, 0.0f, 0.0f);
    return 0;
}

U32 zCommonPlayer::HitCB(xAnimTransition*, xAnimSingle*)
{
    currentHitType = eHitType_None;
#if IN_JUL19
    hitTimer = globals.player.g.DamageInvincibility;
#else
    hitTimer = get_invincibility_time();
#endif
    return 0;
}

U32 zCommonPlayer::DeathCheck(xAnimTransition*, xAnimSingle*)
{
    return IsDead();
}

#if !IN_JUL19
U32 zCommonPlayer::InfiniteFallDeathCheck(xAnimTransition*, xAnimSingle*)
{
    zCombat* combat = GetCombat();
    if (combat == NULL) {
        return false;
    } else {
        return IsDead() == true && combat->lastHitSource == zHS_INFINITE_FALL;
    }
}
#endif

U32 zCommonPlayer::DeathCB(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19
    pOneLinerSys->Inform(eOL_DIED, true, 0.0f);
#endif
    stats::add("Deaths", 1.0f);

#if !IN_JUL19
    zCombat* combat = GetCombat();
    if (combat && combat->lastHitSource == zHS_INFINITE_FALL) {
        pOneLinerSys->Inform(eOL_DIED_FALLING, true, 0.0f);
    } else {
        pOneLinerSys->Inform(eOL_DIED, true, 0.0f);
    }
#endif

    return 0;
}

U32 zCommonPlayer::ControlOffCheck(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19
    return globals.player.ControlOff != 0;
#else
    return globals.player.ControlOff || Get_cutsceneReady();
#endif
}

U32 zCommonPlayer::TriggeredAnimCheck(xAnimTransition* tran, xAnimSingle*)
{
    return triggeredAnimIndex < numTriggeredAnims && tran->Dest == triggeredAnims[triggeredAnimIndex];
}

U32 zCommonPlayer::TriggeredAnimDoneCB(xAnimTransition*, xAnimSingle*)
{
    F32 parms[4] = { triggeredAnimIndex };
    zEntEvent(triggeredAnimSender, this, eEventTriggeredAnimDone, parms);
    triggeredAnimIndex = numTriggeredAnims;
    return 0;
}

U32 zCommonPlayer::TurretStartCheck(xAnimTransition*, xAnimSingle*)
{
    return Get_turretTime();
}

U32 zCommonPlayer::TurretEndCheck(xAnimTransition*, xAnimSingle*)
{
    return !Get_turretTime();
}

#if IN_JUL19
void zCommonPlayer::LedgeMatrixManipulator(xAnimPlay*, xQuat*, xVec3* tran, S32)
{
    tran->z += ledge.characterForward;
}

void zCommonPlayer::LedgeJumpMatrixManipulator(xAnimPlay* play, xQuat*, xVec3* tran, S32)
{
    xVec3 pos = *(xVec3*)&model->Mat->pos;
    F32 percent = xAnimGetCurrentTimePercent(play);
    xVec3 delta = ledge.animPos - pos;
    xMat3x3LMulVec(&delta, (xMat3x3*)model->Mat, &delta);
    if (percent > 0.8f) {
        F32 t = (percent - 0.8f) / (1.0f - 0.8f);
        F32 dist = MIN(20.0f * last_dt, delta.length());
        xVec3 dir = -delta;
        dir.safe_normalize(g_O3);
        dir *= dist;
        delta += dir;
        ledge.animPos += dir;
        tran->z += (1.0f - t) * ledge.characterForward;
    } else {
        tran->z += ledge.characterForward;
    }
    *tran += delta;
}

void zCommonPlayer::LedgeGrabMatrixManipulator(xAnimPlay* play, xQuat*, xVec3* tran, S32)
{
    xVec3 pos = *(xVec3*)&model->Mat->pos;
    F32 percent = xAnimGetCurrentTimePercent(play);
    xVec3 delta = frame->mat.pos - pos;
    xMat3x3LMulVec(&delta, (xMat3x3*)model->Mat, &delta);
    if (percent < 0.15f) {
        F32 t = percent / 0.15f;
        F32 y = MIN(MAX(-2.99f, delta.y), 20.0f * last_dt + delta.y);
        delta.y = y;
        ledge.animPos.y = y + pos.y;
        tran->z += t * ledge.characterForward;
    } else {
        tran->z += ledge.characterForward;
    }
    *tran += delta;
}

void zCommonPlayer::LedgeDownMatrixManipulator(xAnimPlay* play, xQuat*, xVec3* tran, S32)
{
    xVec3 pos = *(xVec3*)&model->Mat->pos;
    F32 percent = xAnimGetCurrentTimePercent(play);
    xVec3 delta = ledge.animPos - pos;
    xMat3x3LMulVec(&delta, (xMat3x3*)model->Mat, &delta);
    if (percent > 0.5f) {
        F32 t = (percent - 0.5f) / 0.5f;
        F32 y = MIN(MAX(-2.99f, delta.y), 20.0f * last_dt + delta.y);
        delta.y = y;
        ledge.animPos.y = y + pos.y;
        tran->z += (1.0f - t) * ledge.characterForward;
    } else {
        tran->z += ledge.characterForward;
    }
    *tran += delta;
}

void zCommonPlayer::LedgeUpMatrixManipulator(xAnimPlay*, xQuat*, xVec3* tran, S32)
{
    tran->z += ledge.flipUpForward;
}

U32 zCommonPlayer::LedgeUpCheck(xAnimTransition*, xAnimSingle*)
{
    if (!ledge.landingValid) {
        return 0;
    }
    if (globals.pad0->analog1.y >= -64) {
        return 0;
    }
    return (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_A)) ? 1 : 0;
}

U32 zCommonPlayer::LedgeJumpAwayCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

U32 zCommonPlayer::LedgeDownCheck(xAnimTransition*, xAnimSingle*)
{
    return globals.pad0->analog1.y > 64 && !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_A);
}

U32 zCommonPlayer::LedgeGrabCheck(xAnimTransition*, xAnimSingle*)
{
    return (&ledge_up_jump != GetJump() || ledge_up_jump.ShouldCheckLedge()) && ledge.foundValidLedge == true;
}

U32 zCommonPlayer::LedgeThrowCheck(xAnimTransition*, xAnimSingle*)
{
    return !globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_C);
}

U32 zCommonPlayer::LedgeThrowGrabCheck(xAnimTransition*, xAnimSingle*)
{
    if (!ledge_grab_entity) {
        return 0;
    }
    npc_to_grab = ledge_grab_entity;
    return 1;
}

void zCommonPlayer::LedgeThrowHandPos(xVec3& pos)
{
    xMat4x3Toworld(&pos, (xMat4x3*)model->Mat, (xVec3*)&model->Mat[left_hand_bone_index + 1].pos);
}

U32 zCommonPlayer::LedgeDownCB(xAnimTransition*, xAnimSingle*)
{
    ledgeTimer = 0.4f;
    ledge.foundValidLedge = false;
    ledge.delay = 0.0f;
    ledge.animPos = frame->mat.pos;
    pOneLinerSys->Inform(eOL_LEDGE_JUMP_DOWN, (void*)NULL, -1.0f);
    return 0;
}

U32 zCommonPlayer::LedgeJumpUpCB(xAnimTransition*, xAnimSingle*)
{
    SetJump(&ledge_up_jump);
    ledge.foundValidLedge = false;
    ledge.delay = 0.0f;
    ledge.animPos = frame->mat.pos;
    pOneLinerSys->Inform(eOL_LEDGE_JUMP_UP, (void*)NULL, -1.0f);
    return 0;
}

U32 zCommonPlayer::LedgeJumpAwayCB(xAnimTransition*, xAnimSingle*)
{
    SetJump(&ledge_away_jump);
    ledge.foundValidLedge = false;
    ledge.delay = 0.0f;
    frame->vel = -frame->mat.at * ledgeAwayJumpHorizontalSpeed;
    frame->mode = k_XENT_SET_VEL;
    ledge.animPos = frame->mat.pos;
    return 0;
}

U32 zCommonPlayer::LedgeJumpAwayDoneCB(xAnimTransition*, xAnimSingle*)
{
    frame->mat.at = -frame->mat.at;
    frame->mat.right = -frame->mat.right;
    frame->mode |= 0x40;
    return 0;
}

U32 zCommonPlayer::LedgeGrabCB(xAnimTransition*, xAnimSingle*)
{
    ledge.animPos = frame->mat.pos;
    SetJump(NULL);
    ledge.foundValidLedge = false;
    ledge.delay = 0.0f;
    if (!has_grabbed_ledge) {
        zEntEvent(this, eEventFirstLedgeGrab);
    }
    pOneLinerSys->Inform(eOL_LEDGE_GRAB, (void*)NULL, -1.0f);
    return 0;
}

U32 zCommonPlayer::LedgeThrowCB(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

U32 zCommonPlayer::LedgeThrowDoneCB(xAnimTransition*, xAnimSingle*)
{
    npc_to_grab = NULL;
    return 0;
}

U32 zCommonPlayer::LedgeGrabUpCB(xAnimTransition*, xAnimSingle*)
{
    ledge.delay = 0.00001f;
    pOneLinerSys->Inform(eOL_LEDGE_FLIP, (void*)NULL, -1.0f);
    ledge.startYaw = frame->rot.angle;
    if (ledge.startYaw > ledge.endYaw + M_PI) {
        ledge.startYaw -= 2.0f * M_PI;
    } else if (ledge.startYaw < ledge.endYaw - M_PI) {
        ledge.startYaw += 2.0f * M_PI;
    }
    ledgeTimer = 1.0f;
    xVec3Copy(&ledge.flipUpStart, xEntGetPos(this));
    return 0;
}

U32 zCommonPlayer::LedgeFinishCB(xAnimTransition*, xAnimSingle*)
{
    extraIdleTimer = 0.0f;
    return 0;
}

U32 zCommonPlayer::LedgeLeftCheck(xAnimTransition*, xAnimSingle*)
{
    return ledge.shimmyDir == 1 && ledge.allowedToMove;
}

U32 zCommonPlayer::LedgeLeftDoneCheck(xAnimTransition*, xAnimSingle*)
{
    return ledge.shimmyDir != 1 || !ledge.allowedToMove;
}

U32 zCommonPlayer::LedgeRightCheck(xAnimTransition*, xAnimSingle*)
{
    return ledge.shimmyDir == 2 && ledge.allowedToMove;
}

U32 zCommonPlayer::LedgeRightDoneCheck(xAnimTransition*, xAnimSingle*)
{
    return ledge.shimmyDir != 2 || !ledge.allowedToMove;
}
#endif

void zCommonPlayer::IdleBeforeHandler12(xAnimPlay*, xAnimState* state)
{
    if (state->MultiFile) {
        U32 ID = IsBadlyHurt() ? HASH_HURT : HASH_NORMAL;
        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == ID) {
                state->Data = state->MultiFile->Files[i].File;
                return;
            }
        }
    }
}

void zCommonPlayer::IdleBeforeHandler3(xAnimPlay* play, xAnimState* state)
{
    IdleBeforeHandler(play, state, globals.sceneCur->parameters->idle03Extras, globals.sceneCur->parameters->idle03ExtraCount);
}

void zCommonPlayer::IdleBeforeHandler4(xAnimPlay* play, xAnimState* state)
{
    IdleBeforeHandler(play, state, globals.sceneCur->parameters->idle04Extras, globals.sceneCur->parameters->idle04ExtraCount);
}

void zCommonPlayer::IdleBeforeHandler(xAnimPlay*, xAnimState* state, xAnimFile** extras, U32 extraCount)
{
    xAnimFile* idles[32];
    U32 idleCount = 0;

    for (U32 i = 0; i < extraCount; i++)
        idles[idleCount++] = extras[i];

    if (idleCount == 0 && state->MultiFile) {
        for (U32 i = 0; i < state->MultiFile->Count; i++)
            idles[idleCount++] = state->MultiFile->Files[i].File;
    }

    if (idleCount)
        state->Data = idles[xrand_RandomInt32() % idleCount];
}

U32 zCommonPlayer::IdleAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return !GetJump() && speed == 0;
}

U32 zCommonPlayer::IdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return (IdleAnyCheck(tran, anim) && !Get_nearEnemy()) &&
           ((!Get_stopping() || runTimer <= minimumRunTime) || minimumRunTime < 0.0f);
}

U32 zCommonPlayer::IdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return (IdleAnyCheck(tran, anim) && Get_nearEnemy()) &&
           ((!Get_stopping() || runTimer <= minimumRunTime) || minimumRunTime < 0.0f);
}

U32 zCommonPlayer::IdleNormalStopCheck(xAnimTransition*, xAnimSingle*)
{
    return ((Get_stopping() && !Get_nearEnemy()) && minimumRunTime >= 0.0f) && runTimer > minimumRunTime;
}

U32 zCommonPlayer::IdleEnemyStopCheck(xAnimTransition*, xAnimSingle*)
{
    return ((Get_stopping() && Get_nearEnemy()) && minimumRunTime >= 0.0f) && runTimer > minimumRunTime;
}

U32 zCommonPlayer::IdleCB(xAnimTransition*, xAnimSingle*)
{
    extraIdleTimer = 0.0f;
    return 0;
}

U32 zCommonPlayer::IdleStopCB(xAnimTransition* tran, xAnimSingle* anim)
{
    dust_time = dust_emit_time;
    return IdleCB(tran, anim);
}

U32 zCommonPlayer::InactiveCheck(xAnimTransition*, xAnimSingle*)
{
    return !IsBadlyHurt() && extraIdleTimer >= xglobals->sceneCur->parameters->extraIdleDelay;
}

U32 zCommonPlayer::InactiveCB(xAnimTransition*, xAnimSingle*)
{
    extraIdleTimer = 0.0f;
    return 0;
}

U32 zCommonPlayer::MoveAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return !GetJump() && speed != 0;
}

U32 zCommonPlayer::WalkAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return !GetJump() && speed == 1;
}

U32 zCommonPlayer::WalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19
    return WalkAnyCheck(tran, anim) && !Get_nearEnemy();
#else
    return WalkAnyCheck(tran, anim);
#endif
}

#if IN_JUL19
U32 zCommonPlayer::WalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return WalkAnyCheck(tran, anim) && Get_nearEnemy();
}
#else
U32 zCommonPlayer::WalkEnemyCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}
#endif

U32 zCommonPlayer::RunAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return !GetJump() && speed == 2;
}

U32 zCommonPlayer::RunNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
#if IN_JUL19
    return RunAnyCheck(tran, anim) && !Get_nearEnemy() && surfSlickRatio == 0.0f;
#else
    return RunAnyCheck(tran, anim) && surfSlickRatio == 0.0f;
#endif
}

#if IN_JUL19
U32 zCommonPlayer::RunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return RunAnyCheck(tran, anim) && Get_nearEnemy() && surfSlickRatio == 0.0f;
}
#else
U32 zCommonPlayer::RunEnemyCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}
#endif

U32 zCommonPlayer::SlipCheck(xAnimTransition*, xAnimSingle*)
{
    return !GetJump() && speed != 0 && surfSlickRatio != 0.0f;
}

U32 zCommonPlayer::AnyMoveCheck(xAnimTransition*, xAnimSingle*)
{
    return speed != 0;
}

U32 zCommonPlayer::AnyStopCheck(xAnimTransition*, xAnimSingle*)
{
    return speed == 0;
}

U32 zCommonPlayer::JumpCheck(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19
    return !GetJump() && normal_jump.Check();
#else
    return !GetJump() && normal_jump.Check() &&
           (Get_floor_collision() || (fallingTime < 0.2f && !Get_floor_is_npc())) &&
           (!GetFloorEntity() || GetFloorEntity()->baseType != eBaseTypeNPC);
#endif
}

#if IN_JUL19
U32 zCommonPlayer::LedgeJumpUpCheck(xAnimTransition*, xAnimSingle*)
{
    if (GetJump() || !ledge_up_jump.Check()) {
        return 0;
    }
    return !(ledge.delay > 0.0f) ? 1 : 0;
}
#endif

U32 zCommonPlayer::JumpCB(xAnimTransition*, xAnimSingle*)
{
    if (globals.player.bCheatMode) {
        return 0;
    }

    SetJump(&normal_jump);
#if !IN_JUL19
    stats::add("Calories", 2.5f);
#endif
    return 0;
}

U32 zCommonPlayer::LandWalkCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && GetSpeed() < 2;
}

U32 zCommonPlayer::LandRunCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && GetSpeed() >= 2;
}

U32 zCommonPlayer::LandDeadCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && IsDead();
}

U32 zCommonPlayer::LandCheck(xAnimTransition*, xAnimSingle*)
{
    if (GetJump() && !GetJump()->State())
        return 0;
#if IN_JUL19
    return Get_floor_collision();
#else
    return Get_floor_collision() && !Get_floor_is_npc();
#endif
}

void zCommonPlayer::LandBeforeEnter(xAnimPlay*, xAnimState* state)
{
    if (state->MultiFile) {
        if (!landHint) {
            landHint = IDTAG('D','F','L','T');
        }

        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == landHint)
                state->Data = state->MultiFile->Files[i].File;
        }
    }

    landHint = 0;
}

U32 zCommonPlayer::FallCheck(xAnimTransition*, xAnimSingle*)
{
#if IN_JUL19
    return !Get_floor_collision() && fallingTime > 0.2f;
#else
    return (!Get_floor_collision() || Get_floor_is_npc()) && fallingTime > 0.2f;
#endif
}

U32 zCommonPlayer::JumpSpringCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

U32 zCommonPlayer::AttackTableCheck(xAnimTransition* tran, xAnimSingle*)
{
    if ((tran->UserFlags >> 16) != comboSectionStart) {
        return 0;
    }

    zAttackTableEntry* entry = &comboEntries[tran->UserFlags & 0xFFFF];
    return incrediPower >= entry->power;
}

U32 zCommonPlayer::AttackTableCB(xAnimTransition* tran, xAnimSingle*)
{
    RunAttackFinish(&comboEntries[tran->UserFlags & 0xFFFF]);
    return 0;
}
#endif
