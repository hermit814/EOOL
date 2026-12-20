// ADDED (evilengine, --allgames): generated from Rise of the Underminer's side (ROTU) of zCommonPlayer.cpp, then adapted to
// build on Ratatouille's engine. Part of the Rise of the Underminer player layer (namespace in2), which Mr.
// Incredible and Frozone build on in the Ratatouille prototype; see docs/allgames.md. Everything here is in
// namespace in2, so its names don't clash with Ratatouille's classes of the same names.
#if ALLGAMES_SUPPORT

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
#include "zNPCCommon.h"
#include "zOneLinerSystem.h"
#include "zPad.h"
#include "zPickup.h"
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
#include "xserializer.h"
#include "xSndMgr.h"
#include "xSpline.h"
#include "xSurface.h"
#include "zHudExperiencePointMeter.h"
#include "zHudHealthMeter.h"
#include "zInteraction.h"
// #include "zMrIncrediblePlayerActions.h" (Mr. Incredible and Frozone: stage 3 step 2)
#include "zEntTrigger.h"
#include "zGame.h"
#include "zSparkEmitter.h"
#include "zSplash.h"
#include "decomp.h"
#include <stdio.h>
#include <string.h>
#include "allgames/in2/zIN2Player.h"
#include "allgames/zAllGames.h"
#include "allgames/in2/zIN2CommonPlayerActions.h"

namespace in2
{

// ADDED (evilengine, --allgames): the layer uses Ratatouille's footstep effects (zCommonPlayer::StepFX, inherited),
// so Rise of the Underminer's StepFX members aren't here.






#if DEBUG || RELEASE
bool DRAW_ATTACK_AIM;
bool DRAW_CLIMAX_POS;
#endif
static xTWEAKABLE bool DRAW_ANIM_PHYSICS = false;
F32 CENTER_OF_MASS_HEIGHT = 1.0f;

namespace {
// UNUSED: needed to match (speculative code)
const char* INPUT_NAMES[] = { "NONE", "T1", "T2", "T3", "T4", "R1", "R2", "R3", "R4", "END" };

xTWEAKABLE S16 INSTANT_KILL_DAMAGE = 10000;
xTWEAKABLE bool NO_HIT_POINT_DAMAGE = true;
xTWEAKABLE F32 SPEED_INCREASE_MULTIPLIER = 1.5f;
xTWEAKABLE F32 Y_SPEED_NPC_KNOCK_BACK = 5.0f;
xTWEAKABLE F32 BOULDER_FORCE_MAX = 5.0f;
xTWEAKABLE F32 LEAN_MIN_ANGLE = M_PI * 5.0f / 180.0f;
xTWEAKABLE F32 LEAN_MAX_ANGLE = M_PI * 40.0f / 180.0f;
xTWEAKABLE F32 LEAN_SMOOTH_CONSTANT = 5.0f;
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
xTWEAKABLE F32 LEDGE_GRAB_OFFSET_UP = 2.61f;
xTWEAKABLE F32 LEDGE_GRAB_OFFSET_AT = 0.22f;
xTWEAKABLE F32 LEDGE_MOVE_SPEED = 2.0f;
xTWEAKABLE F32 LEDGE_BOXWIDTH = 0.6f;
xTWEAKABLE F32 LEDGE_BOXHEIGHT = 0.3f;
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
xTWEAKABLE F32 JAW_TRANSLATION_FAR = 0.1f;
xTWEAKABLE F32 JAW_TRANSLATION_NEAR = 0.05f;
xTWEAKABLE F32 JAW_CAMERA_DIST_NEAR = 4.0f;
xTWEAKABLE F32 JAW_CAMERA_DIST_FAR = 10.0f;
xTWEAKABLE F32 JAW_ROTATION_MAX = M_PI * 90.0f / 180.0f;
xTWEAKABLE S16 HIT_POINT_LEVEL[5] = { 100, 150, 200, 0, 0 };
xTWEAKABLE F32 CARRY_SPHERE_CORRECTION = 0.3f;
zFX::light_dust::config grab_dust_config;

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

void zCommonPlayerDamageDebug()
{
    xprintf("\npress X to cause damage.\n");
    xprintf("press Y to kill player.\n");

    if (zPad::GetDebugPad()->Pressed(k_XPAD_D)) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Damage(zCombatDamageInfo(NULL, 10, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 0));
    }

    if (zPad::GetDebugPad()->Pressed(k_XPAD_C)) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Damage(zCombatDamageInfo(NULL, 100000, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 0));
    }
}

bool drawPlayerBounds;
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

bool walkOnEnabled = true;
zSparkEmitterAsset sparkEmitter;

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

#define NUM_FRUSTUM_PLANES 5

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
bool IsLedgeGrabbable(xNearFloorPoly& nfpoly)
{
    if (!nfpoly.mptr) {
        return true;
    }

    const xSurface* surface = nfpoly.mptr->Surf;
    return surface && (((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURFASSETBASE_GRABBABLE);
}

void BeforeAnimMatricesWrapper(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    zCommonPlayer* player = (zCommonPlayer*)play->Object;
    player->BeforeAnimMatrices(play, quat, tran, boneCount);
}

xRumble::compositeEffect rumbleEffects[ezCommonPlayerRumbleType_Count];
} // namespace

void zCommonPlayer::WalkOnEnable(bool enable)
{
    walkOnEnabled = enable;
}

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

bool zCommonPlayer::TeleportNearOtherPlayer()
{
    if (GetJump() == &helper_ai_jump) {
        return false;
    }

    // ADDED (evilengine, --allgames): the other player is one of the layer's (Rise of the Underminer's players are
    // all zCommonPlayers), or there's none to teleport to
    zCommonPlayer* other = static_cast<zCommonPlayer*>(GetOtherPlayer());
    if (!other) {
        return false;
    }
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

static zFX::light_dust::config dust_config;
static zFX::light_dust::config sFootstepDustConfig;
static z::smoke_trail::smoke_config smoke_settings;

void zCommonPlayer::Init(xEntAsset* asset)
{
    actionManager.Setup();
    zAllGames_Trace("allgames:     common init: actions set up\n"); // ADDED (evilengine): load progress
    zPlayer::Init(asset);

    splashType = zSplashFindType("Default Splash");

    sparkEmitter.SetDefaults();
    sparkEmitter.num_sparks = 5;
    sparkEmitter.lifetime_min = 0.2f;
    sparkEmitter.lifetime_rand = 0.2f;
    smoke_settings = z::smoke_trail::default_config;
    smoke_settings.SMOKE_ALPHA_DELTA = -0.2f;
    smoke_settings.SMOKE_EMIT_RATE = 20.0f;
    smoke_settings.SMOKE_SIZE_DELTA = 0.0f;
    smoke_settings.SMOKE_START_SIZE = 1.3f;
    smoke_settings.SMOKE_VELOCITY.y = 1.0f;
    smoke_settings.START_ALPHA = 0.2f;
    smoke_settings.VELOCITY_RANDOM = 2.0f;
    z::smoke_trail::setup();

    dust_config = zFX::light_dust::default_config;
    dust_config.emit_rate = 300.0f;
    dust_config.fade_start = 0.2f;
    dust_config.glow = 0.06f;
    dust_config.max_life = 0.4f;
    dust_config.min_life = 0.4f;
    dust_config.max_size = 0.25f;
    dust_config.min_size = 0.25f;
    dust_config.size_delta = 1.5f;
    dust_config.slow = 40.0f;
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

    uCommonPlayerFlags = 0;

#if DEBUG || RELEASE
    if (DM_COMBO == -1)
        DM_COMBO = xDebugModeAdd("DM_COMBO", NULL);
    if (DM_PLAYERANIM == -1)
        DM_PLAYERANIM = xDebugModeAdd("DM_PLAYERANIM", NULL);
    if (DM_DAMAGE == -1) {
        DM_DAMAGE = xDebugModeAdd("DM_DAMAGE", zCommonPlayerDamageDebug);
    }
#endif
    zAllGames_Trace("allgames:     common init: jumps\n"); // ADDED (evilengine): load progress
    normal_jump.Init(this, "Normal");
    helper_ai_jump.Init(this, "Helper AI Jump");
    SetJump(NULL);

    stepfx.Init_StepFX();
    zAllGames_Trace("allgames:     common init: ledge\n"); // ADDED (evilengine): load progress

    Init_Ledge();

    collisionMasterRadius = 0.55f;
    pushedPlayerLastFrame = false;

    model->Anim->BeforeAnimMatrices = BeforeAnimMatricesWrapper;

    SetExperiencePointsToUpgrade(100);
    ClearExperiencePoints();
    globals.XPMultiplier = 1.0f;

    SetupRumbles();
    zAllGames_Trace("allgames:     common init done\n"); // ADDED (evilengine): load progress
}

#if DEBUG || RELEASE

#endif

void zCommonPlayer::Reset()
{
    zAllGames_Trace("allgames:     common reset: actions\n"); // ADDED (evilengine): load progress
    actionManager.Reset();
    zAllGames_Trace("allgames:     common reset: actions done\n"); // ADDED (evilengine): load progress

    ResetWalkOn();
    Set_attemptTeleport(false);

    oneLinerData.Reset();

    ResetFade();

    ledge.flags.hasGrabbedLedge = false;
    ledge.state = LedgeState_None;
    ledge.delay = 0.0f;
    ledge.flags.inLedgeAnim = false;

    dust_emit_time = 0.1f;
    dust_time = 0.0f;
    dust_emit_remaining = 0.0f;
    smoke_emit_timer = 0.0f;
    smoke_emit_remaining = 0.0f;
    max_smoke_emit_time = 2.0f;
    smoke_emit_increment = 0.5f;
    smoke_offset = 1.6f;

    zPlayer::Reset();
    zAllGames_Trace("allgames:     common reset: player reset done\n"); // ADDED (evilengine): load progress

    zCombat* combat = GetCombat();
    combat->currentHitPoints = combat->maximumHitPoints;

    currentHitType = eHitType_None;
    hitTimer = 0.0f;
    respawnTimer = 0.0f;
    hitJuggleCount = 0;

    speed = 0;
    Set_nearEnemy(false);
    extraIdleTimer = 0.0f;
    walkLerp = 0.0f;
    runTimer = 0.0f;
    turnInPlaceTimer = 0.0f;
    lastMag = 0.0f;
    lastAngle = 0.0f;
    Clear_stopping();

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

    Clear_gravityDisabled();

    move_supress.num_segments = 0;

    stickMagnitude = 0.0f;
    stickAngle = 0.0f;
    facingAngleValid = false;

    BoundUpdate(&frame->mat.pos);

    Set_upCloseAndPersonal();

    Clear_stopAiming();

    currAction = NULL;

    has_picked_up_incredimeter = false;
    has_picked_up_health = false;
    has_grabbed_zipline = false;

    normal_jump.Init(this, "Normal");
    helper_ai_jump.Init(this, "Helper AI Jump");
    finishingMove = 0;
    lastHitNPC = NULL;
    zAllGames_Trace("allgames:     common reset done\n"); // ADDED (evilengine): load progress

}

void zCommonPlayer::Update(F32 dt)
{
    actionManager.Update(dt);
}

void zCommonPlayer::Save(xSerial* serial)
{
    serial->Write(expPoints);
    serial->Write(expPointsToUpgrade);
    serial->Write(nukes);
    serial->Write(galleryPickupPoints);

    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++)
        serial->Write(powerUpTbl[i]);
}

void zCommonPlayer::Load(xSerial* serial)
{
    serial->Read(&expPoints);
    serial->Read(&expPointsToUpgrade);
    serial->Read(&nukes);
    serial->Read(&galleryPickupPoints);

    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++)
        serial->Read(&powerUpTbl[i]);

    LoadUpgrades();
}

void zCommonPlayer::DefaultUpdate(F32 dt, bool defeated)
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

    zPlayer::Update(dt);

    pHealthMeter->SetCurValue(GetCurrentHitPoints(), defeated);
    pHealthMeter->SetMaxValue(GetMaximumHitPoints());
    pExperiencePointMeter->SetExpPoints(GetExperiencePoints());
    pExperiencePointMeter->SetExpPointsToUpgrade(GetExperiencePointsToUpgrade());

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

    if (actionManager.GetCurrentActionID() != ezCommonPlayerActions_Hit &&
        actionManager.GetCurrentActionID() != ezCommonPlayerActions_Launch && hitTimer > 0.0f) {
        hitTimer -= dt;
        if (hitTimer < 0.0f) {
            hitTimer = 0.0f;
            hitJuggleCount = 0;
        }
    }

    if (respawnTimer > 0.0f) {
        respawnTimer -= dt;
        if (respawnTimer < 0.0f) {
            respawnTimer = 0.0f;
            hitJuggleCount = 0;
        }
    }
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
    UpdateWalkOn(dt);

    UpdateFade(dt);

    Update_Control();
}

void zCommonPlayer::ResetFade()
{
    SetModelAlpha(1.0f);
    SetExternalColorControl(false);
    Clear_FadeIn();
    Clear_FadeOut();
}

void zCommonPlayer::StartFadeIn()
{
    SetModelAlpha(0.0f);
    StartFadeInFromCurrentOpacity();
}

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

void zCommonPlayer::UpdateFade(F32 dt)
{
    if (Get_FadeIn()) {
        F32 newAlpha = model->Alpha + dt / FADE_IN_TIME;
        if (newAlpha < 1.0f) {
            SetModelAlpha(newAlpha);
        } else {
            ResetFade();
        }
    } else if (Get_FadeOut()) {
        F32 newAlpha = model->Alpha - dt / FADE_IN_TIME;
        if (newAlpha > 0.0f) {
            SetModelAlpha(newAlpha);
        } else {
            SetModelAlpha(0.0f);
        }
    }
}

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
                zCommonPlayer* other = static_cast<zCommonPlayer*>(GetOtherPlayer()); // ADDED (evilengine): cast, NULL
                if (other && (TeleportNextToOtherPlayer(other, validMeshPos, frame->mat.pos) ||
                    TeleportAtOtherPlayer(other, validMeshPos, frame->mat.pos))) {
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

void zCommonPlayer::DefaultEndUpdate(F32 dt)
{
    Update_Velocity(dt);
    zCombatSystemUpdateEntity(this, dt);

    zPlayer::EndUpdate(dt);
}

void zCommonPlayer::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    actionManager.Move(s, dt, frame);
}

namespace {
inline bool PushOffEnt(xEnt* ent_standing_on)
{
    return ent_standing_on && (ent_standing_on->baseType == eBaseTypeNPC || ent_standing_on->baseType == eBaseTypePlayer);
}

inline void AddDposOffStandingOn(F32 dt, const xVec3& enemy_pos, const xVec3& player_pos, const xVec3& player_facing, xVec3& dpos)
{
    xVec3 separation;
    xVec3Sub(separation, player_pos, enemy_pos);
    separation.y = 0.0f;

    if (0.0f == xVec3NormalizeSafe(separation)) {
        separation = player_facing;
    }

    dpos.AddScale(separation, 5.0f * dt);
}
} // namespace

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
        else if (base->baseType == eBaseTypeNPC) {
            zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)ent;
            if (IsInteractioning() && npc->IsFrozen()) {
                zCombatDamage(npc, zCombatDamageInfo(this, npc->GetMaxHitPoints(), zHS_DODGE_ROLL_LEVEL1, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 0));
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

bool zCommonPlayer::CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos)
{
    return actionManager.CollisionResponse(currentDir, sceneCollide, responseDpos);
}

void zCommonPlayer::HandleControl(F32 dt)
{
    if (!IsDead() && !OnLedge() && !(xEntGetAnimFlags(this) & 0x100)) {
        AbsControl(playerInput.stick1.x, playerInput.stick1.y, dt);
    } else {
        speed = 0;
    }
}

void zCommonPlayer::HandleMovement(xScene* s, F32 dt, xEntFrame* frame)
{
    xFIX_NAN_VEC3_L(1694, frame->dpos);

    if (!(flags & k_XENT_IS_VISIBLE)) {
        return;
    }

    zPlayer::Move(s, dt, frame);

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

    if (!cheatMode && !Get_gravityDisabled() && (!Get_floor_collision() || floor_normal.y < 0.85f) && !GetJump() &&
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
        noStandFloorTimer += dt;
        if (noStandFloorTimer > 0.4f) {
            Set_noStandFloorEnts();
        }
    } else {
        noStandFloorTimer = 0.0f;
    }

    if (shouldPushThisFrame == true || pushedPlayerLastFrame == true) {
        AddDposOffStandingOn(dt, pushedPlayerEnemyPos, *xEntGetPos(this), *xEntGetFacingDirection(this), frame->setDpos());
    }

    pushedPlayerLastFrame = shouldPushThisFrame;
    surfaceDamage = 0;

    HandleCollision(sc, dt, 10.0f);
    if (!Get_defeated()) {
        zHitSource source = zHS_SURFACE;
        if (GetFloorEntity() && zGooIs(GetFloorEntity())) {
            Damage(zCombatDamageInfo(NULL, GetMaximumHitPoints(), source, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 14));
            zSplashEmit(splashType, frame->mat.pos);

            currentHitType = eHitType_FallInGoo;
        } else if (surfaceDamage > 0) {
            Damage(zCombatDamageInfo(NULL, surfaceDamage, surfaceSource, zHT_GENERAL, surfaceKnockback, xVec3::m_Null, xVec3::m_Null, 0));
        }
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
    }

    bool bLedgeMoving = false;
    if (OnLedge()) {
        bLedgeMoving = LedgeMove(dt);
    }
}

void zCommonPlayer::DefaultMove(xScene* s, F32 dt, xEntFrame* frame)
{
    HandleControl(dt);
    actionManager.PostControlUpdate(dt);
    HandleMovement(s, dt, frame);
}

void zCommonPlayer::ClearCurrentAction()
{
    if (currAction) {
        zEntEvent(currAction, eEventStop);
        currAction = NULL;
        walkToActionTimer = -1.0f;
    }
}

void zCommonPlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventControlOff:
    case eEventControlOn:
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        break;

    case eEventMoveToTarget:
        if (GetControlOff() && toParamWidget) {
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

            walkToActionTimer = -1.0f;
        }
        return;

    case eEventFallToDeath:
        if (!IsDead()) {
            Damage(zCombatDamageInfo(from, GetMaximumHitPoints(), zHS_INFINITE_FALL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 14));
        }

        currentHitType = eHitType_InfiniteFall;
        break;

    case eEventNPCPatrolOff:
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        return;

    case eEventTriggerAnim:
    {
        zPlayerTriggered* triggered = (zPlayerTriggered*)actionManager.GetAction(ezCommonPlayerActions_Triggered);
        xASSERT_FMT_L(2020, triggered, "No triggered action, but we are triggering an animation");
        triggered->TriggerAnim(toParam[0], from);
        break;
    }

    case eEventFirstIncredimeterPickup:
        has_picked_up_incredimeter = true;
        return;

    case eEventFirstHealthPickup:
        has_picked_up_health = true;
        return;

    case eEventFirstZipLine:
        has_grabbed_zipline = true;
        return;

    case eEventFirstLedgeGrab:
        ledge.flags.hasGrabbedLedge = true;
        return;
    }

    zPlayer::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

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
        zSparkEmitter::EmitSparks(sparkEmitter, hitLocation, dir, globals.update_dt, -1, -1, ISND_INVALID_SND_GROUP_HANDLE);
    } else {
        xVec3 pos;
        pos.AddScale(frame->mat.pos, frame->mat.up, smoke_offset);
        zSparkEmitter::EmitSparks(sparkEmitter, pos, frame->mat.at, globals.update_dt, -1, -1, ISND_INVALID_SND_GROUP_HANDLE);
    }
}

bool zCommonPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
    if (IsDead() || cheatMode || !globals.settings.TakeDamage ||
        (Get_Invincibility() && damageInfo.source != zHS_INFINITE_FALL) || Get_turretTime()) {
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
    if (hitSource == zHS_FIRE) {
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
        } else {
            Rumble(ezCommonPlayerRumbleType_Small);
        }
    }

    if (xCMisRunning()) {
        damage = 0;
    }
    else if (damageInfo.flags & 0x2) {
        hitTimer = -1.0f;
    }
    else if (gCheats.halfDamage || gCheats.makeEasier) {
        damage = 0.5f * damage;
    }
    else if (gCheats.makeHarder) {
        damage *= 2;
    }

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

    zCombat* combat = GetCombat();
    combat->lastHitDamage = damage;
    combat->lastHitSource = damageInfo.source;
    combat->lastHitTarget = damageInfo.target;
    S16 newHitPoints = combat->currentHitPoints - (S16)damage;

    if (newHitPoints > 0 && !oneLinerData.Damage(damage)) {
        PlayGetHitSound();
        if (combat->currentHitPoints > LOW_HEALTH_THRESHOLD && newHitPoints <= LOW_HEALTH_THRESHOLD) {
            zOneLinerSystemPlay(this, (zOneLinerTypes)0x12);
        }
    }

    combat->currentHitPoints = newHitPoints;
    if (combat->currentHitPoints < 0) {
        combat->currentHitPoints = 0;
    }

    bool isLightHit = IsFloorColliding();
    xVec3 knockback = damageInfo.knockback;

    const U32* hitSoundsMap = GetHitSoundsMap();
    if (hitSoundsMap[damageInfo.source]) {
        xSndMgrPlay(xSndMgrGetSoundGroup(hitSoundsMap[damageInfo.source]), 0, NULL);
    }

    DamagedFX(hitSource, damageInfo.hitLocation);

    switch (hitSource) {
    case zHS_GENERAL:
    case zHS_LASER:
    case zHS_ENEMY_DAMAGE:
        break;

    case zHS_PROJECTILE:
        isLightHit = false;
        break;

    case zHS_LASERBEAM:
        isLightHit = false;
        break;

    case zHS_EXPLOSION:
        isLightHit = false;
        break;

    case zHS_ENEMY_FLYBACK:
        isLightHit = false;
        break;

    case zHS_MELEE_HIGH:
    case zHS_MELEE_MID:
    case zHS_MELEE_LOW:
        if (xabs(knockback.x) > 0.0f) {}
    case zHS_FIRE:
    case zHS_LEDGE_UP:
    case zHS_MELEE_UP:
        if (xabs(knockback.x) > 0.0f) {}
        break;
    }

    if (force_knockback || (xEntGetAnimFlags(this) & 0x100)) {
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

void zCommonPlayer::ParseIni()
{
    zPlayer::ParseIni();

    GetParameter("SurfAccelWalk", &surfAccelWalk, 4.0f);
    GetParameter("SurfAccelRun", &surfAccelRun, 8.0f);
    GetParameter("SurfDecelIdle", &surfDecelIdle, 2.0f);
    GetParameter("SurfDecelSkid", &surfDecelSkid, 8.0f);

    GetParameter("NormalTurnFactor", &normalTurnFactor, 7.0f);
    GetParameter("StoppedTurnSpeedUp", &stoppedTurnSpeedUp, 1.0f);
    GetParameter("AttackTurnFactor", &attackTurnFactor, 2.0f);
    GetParameter("AirTurnFactor", &airTurnFactor, 4.0f);
    GetParameter("SwimTurnFactor", &swimTurnFactor, 3.0f);

    F32 DEFAULT_SPEED[6] = { 0.6f, 3.0f, 7.0f, 0.1f, 0.5f, 1.0f };
    GetParameterList("MoveSpeedNormal", moveSpeedNormal, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedJump", moveSpeedJump, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedSwim", moveSpeedSwim, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedSneak", moveSpeedSneak, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);

    memcpy(helperAIMoveSpeedNormal, moveSpeedNormal, sizeof(helperAIMoveSpeedNormal));
    memcpy(helperAIMoveSpeedJump, moveSpeedNormal, sizeof(helperAIMoveSpeedJump));
    memcpy(helperAIMoveSpeedSwim, moveSpeedNormal, sizeof(helperAIMoveSpeedSwim));
    helperAIMoveSpeedSwim[0] = moveSpeedNormal[0];
    helperAIMoveSpeedSwim[1] = 2.0f * moveSpeedNormal[1];
    helperAIMoveSpeedSwim[2] = 3.0f * moveSpeedNormal[2];

    F32 DEFAULT_ANIM[3] = { 3.0f, 0.5f, 2.5f };
    GetParameterList("AnimWalk", animWalk, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
    GetParameterList("AnimRun", animRun, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
    GetParameterList("AnimSwim", animSwim, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);

    GetParameter("MoveAcceleration", &moveAcceleration, 10000.0f);
    GetParameter("MoveDeceleration", &moveDeceleration, 10000.0f);

    GetParameter("SkidStopDeceleration", &skidStopDeceleration, 10000.0f);
    GetParameter("SkidStopDecelTime", &skidStopDecelTime, 0.0f);
    GetParameter("SkidStopLerpTime", &skidStopLerpTime, 0.0f);

    GetParameter("MinimumRunTime", &minimumRunTime, -1.0f);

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

void DoDamageTweakCB(const tweak_info&)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        xVec3 knockback;
        xMat3x3RMulVec(&knockback, (xMat3x3*)CURPLAYERS[i]->model->Mat, &sTweakDamageKnockback);

        zCombatDamage(CURPLAYERS[i],
                      zCombatDamageInfo(NULL, sTweakDamagePoints, zHS_GENERAL, zHT_GENERAL, knockback, xVec3::m_Null, xVec3::m_Null, 0));
    }
}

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
}

#endif

bool zCommonPlayer::IsDoingNuke() const
{
    return actionManager.GetCurrentActionID() == ezCommonPlayerActions_Nuke;
}

void zCommonPlayer::BoundUpdateMidSphere(U32 chestBone, F32 radius)
{
        xSphere* midSphere = &extraSpheres[numExtraSpheres];

        numExtraSpheres++;

        midSphere->center = get_bone_world_position(chestBone);
        midSphere->center += GetBoundOffset();
        midSphere->r = radius;

        if (midSphere->center.y - midSphere->r < bound.sph.center.y - bound.sph.r) {
            midSphere->center.y = midSphere->r + (bound.sph.center.y - bound.sph.r);
        }
}

void zCommonPlayer::BeginUpdate(F32 dt)
{
    actionManager.BeginUpdate(dt);
}

void zCommonPlayer::DefaultBeginUpdate(F32 dt)
{
    Update_FlyCheatMode(dt);
    zPlayer::BeginUpdate(dt);

    xEntDriveUpdate(GetDrive(), sc, dt, NULL);

    BoundUpdate((xVec3*)&model->Mat->pos);

    Update_Motion(dt);

    xVec3Sub(&update_motion, &frame->mat.pos, &frame->oldmat.pos);
    UpdatePlayerDrive(dt);

    xASSERT_FMT_L(3019, collis->idx <= k_XENT_MAX_COLL, "The collision index is off, which could potentially cause a bad array access. Please fix this immediately!");
}

void zCommonPlayer::ApplyAnimPhysics(F32)
{
    if (model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY) {
        if (GetJump()) {
            SetJump(NULL);
        }

        frame->vel.y = 0.0f;
    }

    if (model->Anim->Single->SingleFlags & AnimSingle_PhysDisp) {
        F32 yawDisp = model->Anim->Single->YawDisp;
        if (yawDisp != 0.0f) {
            frame->drot.angle = yawDisp;
            frame->mode |= k_XENT_SET_DROT;
        }

        xVec3 disp;
        xMat3x3RMulVec(&disp, &frame->mat, &model->Anim->Single->PhysDisp);
        xVec3AddTo(frame->setDpos(), disp);

        xVec3Init(&model->Anim->Single->PhysDisp, 0.0f, 0.0f, 0.0f);
        model->Anim->Single->YawDisp = 0.0f;
        model->Anim->Single->SingleFlags &= ~AnimSingle_PhysDisp;

    }
}

void zCommonPlayer::InitCombat(zCombatAttack* attackTableStates, U16 attackTableStateCount)
{
    if (attackTableStates) {
        zAnimCacheCreateData(attackTableStates, attackTableStateCount, model->Anim);
    }

    user_data = xMEMALLOC_L(sizeof(zCombat), 0, eMemMgrTag_Player, 0, 3225);
    zCombat* combat = GetCombat();

    // ADDED (evilengine): Ratatouille's zCombat::Init fills in bounds that Setup allocated, as its zCommonPlayer does
    combat->Setup(GetHierarchyBoundInitData(), 0);
    combat->Init(GetHierarchyBoundInitData(), GetHierarchyMasterRadius(), attackTableStates, attackTableStateCount,
                 HIT_POINT_LEVEL[powerUpTbl[3]], 1.0f, "Player", GetBoneNames(), -1); // ADDED (evilengine): RAT's order

    combat->envCollisionCB = envCollisionCB;
}

#if DEBUG || RELEASE
void zCommonPlayer::DrawBounds() const
{
    if (Get_collisionOn())
        xDrawSetColor(0, 0, 255);
    else
        xDrawSetColor(0, 255, 0);

    xDrawSetColor(g_MAGENTA);
    for (S32 i = 0; i < numExtraSpheres; i++)
        xDrawSphere(&extraSpheres[i], 0xC0006);
}
#endif

const char* zCommonPlayer::GetComboSection(S32 section) const
{
    const char* sections[5] = { NULL, "Basic", "Run", "Jump", NULL };
    if (section < 5) {
        return sections[section];
    }

    return NULL;
}

void zCommonPlayer::Update_Velocity(F32 dt)
{
    xVec3* v = &frame->vel;
    if (cheatMode == 1) {
        xVec3Init(v, 0.0f, 0.0f, 0.0f);
        return;
    }

    bool knocked = currentHitType == eHitType_FrontAir || currentHitType == eHitType_BackAir;

    if (!(slideTimer > 0.0f || surfSlickRatio || slipFadeTimer > 0.0f)) {
        if (!knocked && Get_floor_collision()) {
            v->x = 0.0f;
            v->y = 0.0f;
            v->z = 0.0f;
        }

        return;
    }

    if (slide == 0 && slideTimer > 0.0f) {
        F32 mft = MAX(SLIDE_AIR_FADE_TIME, SLIDE_GROUND_FADE_TIME);
        F32 rft = mft - slideTimer;

        xASSERT_L(3331, rft > 0);

        if (!GetJump()) {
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
    else if (!(slideTimer > 0.0f)) {
        F32 sft = slipFadeTimer;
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
    return (!GetJump() && !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)) &&
           (currentHitType != eHitType_FrontAir && currentHitType != eHitType_BackAir);
}

bool gAdvanceBossStage;

void zCommonPlayer::Update_FlyCheatMode(F32)
{
    if (!pad) {
        return;
    }

    if (enableSuperSoaker) {
        return;
    }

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

            ClearCurrentAction();
            SetJump(NULL);
        }
    }
    if (pad->On(k_XPAD_R1) && pad->Pressed(k_XPAD_LEFT)) {
        gAdvanceBossStage = true;
    }
}

void zCommonPlayer::AbsControl(F32 x, F32 z, F32 dt)
{
    if (Get_ForceDeltaPos()) {
        Clear_ForceDeltaPos();
        return;
    }

    F32 autodist2d = 0.0f, scalemag = 0.0f, dir_dp = 0.0f;
    facingAngleValid = false;

    maxVelmag = 0.0f;

    surfMaxSpeed = 0.0f;

    U32 animUserFlag = model->Anim->Single->State ? model->Anim->Single->State->UserFlags : 0;

    U32 blendUserFlag = (model->Anim->Single->Blend && model->Anim->Single->Blend->State) ?
                            (model->Anim->Single->Blend->State->UserFlags | 0x80000000) : 0;

    F32 turnfactor = normalTurnFactor;

    if ((x < -0.15f || x > 0.15f) && allowTurnToFaceAbort) {
        shouldTurnToFace = false;
    }

    bool allowFastTurn = false;
    if ((animUserFlag & 0xF) == 8) {
        turnfactor = attackTurnFactor;
    }
    else if ((animUserFlag & 0xF) == 4) {
        turnfactor = airTurnFactor;
    }
    else if ((animUserFlag & 0xF) == 5) {
        turnfactor = swimTurnFactor;
    }
    else if ((animUserFlag & 0xF) == 7) {
        turnfactor = 8.0f;
    } else {
        allowFastTurn = true;
    }

    xVec3Init(frame->setDpos(), 0.0f, 0.0f, 0.0f);

    F32 angle, mag, absmag;
    bool move = false;

    if (IsControlOn()) {
        autoMoveMode = eAutoMoveOff;
    }

    if (autoMoveMode != eAutoMoveOff && currAction && walkToActionTimer > 0.0f) {
        walkToActionTimer -= dt;
        if (walkToActionTimer <= 0.0f ||
            (!playerInput.on.interact && currAction->GetType() != eInteractionTypeSwitchLever)) {
            ClearCurrentAction();
        }
    }

    if (autoMoveMode != eAutoMoveOff) {
        move = AutoDampenControls(&angle, &mag, dt);
    } else {
        angle = xatan2(x, z);
        mag = MAX(xabs(x), xabs(z));
        move = mag > 0.0f;
    }

    stickMagnitude = mag;
    stickAngle = angle;
    absmag = mag;
    mag = ProcessMovementSupression(mag);
    xMat4x3Copy(&playerAbsMat, &zCamGetMatrix());

    if (autoMoveMode == eAutoMoveOff) {
        angle = GetAngleCameraSpace(angle);
    }

    if ((animUserFlag & 0xF) == 9 && model->Anim->Single->Time < skidStopDecelTime + skidStopLerpTime) {
        lastAngle = angle = xatan2(frame->mat.at.x, frame->mat.at.z);
    }

    Clear_stopping();
    if (!cheatMode && autoMoveMode != eAutoMoveInterp) {
        if (lastMag != mag) {
            if (lastMag > mag) {
                F32 maxDecel, decellerp;

                if (mag <= 0.001f) {
                    Set_stopping();
                } else {
                    Clear_stopping();
                }

                if ((animUserFlag & 0xF) == 9) {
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

    lastMag = mag;
    lastAngle = angle;

    F32 diffAngle = 0.0f;
    S32 lastSpeed = speed;
    bool largeTurn = false;
    dir_dp = 0.0f;
    speed = 0;
    Clear_turning();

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

    if (!Get_humanPlayer()) {
        if (zPlayerIsOnScreen(frame->mat.pos)) {
            memcpy(moveSpeedNormal, helperAIMoveSpeedJump, sizeof(moveSpeedNormal));
        } else {
            memcpy(moveSpeedNormal, helperAIMoveSpeedSwim, sizeof(moveSpeedNormal));
        }
    } else {
        memcpy(moveSpeedNormal, helperAIMoveSpeedNormal, sizeof(moveSpeedNormal));
    }
    maxVelmag = moveSpeedNormal[1];
    scalemag = mag * moveSpeedNormal[1] / moveSpeedNormal[4];

    zCombat* combat = GetCombat();
    const zCombatAttack* attack = combat->runningAttack;
    bool disableTurning = (animUserFlag & 0x160) != 0;

    if ((model->Anim->Single->State->UserFlags & 0x8000) && useThrowTarget) {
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

    if (currentHitType == eHitType_BackGround || currentHitType == eHitType_FrontGround ||
        currentHitType == eHitType_BackAir || currentHitType == eHitType_FrontAir) {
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
                Set_turning();
            }

            dir_dp = icos(diffAngle);

            frame->drot.angle = absmag * (dt * (diffAngle * turnfactor));

            if (lastSpeed == 0 && largeTurn && allowFastTurn) {
                frame->drot.angle *= stoppedTurnSpeedUp;
            }

            frame->mode |= k_XENT_SET_DROT;

            if (Get_turning()) {
                extraIdleTimer = 0.0f;
            }
        }

        if (animUserFlag & 0x40) {
            dir_dp = 1.0f;
        }

        const MoveParamSingleSpeed* singleSpeedParams = NULL;
        F32* moveSpeed = moveSpeedNormal;
        U32 AnimFlags = model->Anim->Single->State->UserFlags;
        switch (AnimFlags & 0xF) {
        case 7:
            break;
        case 4:
        case 8:
            moveSpeed = moveSpeedJump;
            break;
        case 5:
            moveSpeed = moveSpeedSwim;
            break;
        case 1:
            moveSpeed = moveSpeedSneak;
            break;
        case 12:
        {
            // ADDED (evilengine, --allgames): Mr. Incredible's carry action is his own (defined with him)
            if (zMrIPlayerCarryIsLarge(this)) {
                singleSpeedParams = &CARRY_RUN_MOVE_PARAMS;
            }
            break;
        }
        }

        if (singleSpeedParams) {
            if (mag > singleSpeedParams->stickMagMin && (!largeTurn || lastSpeed != 0)) {
                maxVelmag = singleSpeedParams->moveSpeedMax;
                scalemag = mag * singleSpeedParams->moveSpeedMax / singleSpeedParams->stickMagMax;
                if (scalemag > 1.0f) {
                    scalemag = 1.0f;
                }
                speed = 1;
            }
        } else if (mag > moveSpeed[3] && (!largeTurn || lastSpeed != 0)) {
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
    } else {
        walkLerp = 0.0f;
    }

    if (!largeTurn) {
        turnInPlaceTimer = 0.0f;
    }

    if (speed >= 2)
        runTimer += dt;
    else if (!Get_stopping())
        runTimer = 0.0f;
    if ((animUserFlag & 0xF) == 6) {
        runTimer = 0.0f;
    }

    if (Get_stopping()) {
        speed = 0;
        dir_dp = 1.0f;
    }

    frame->mode &= ~k_XENT_SET_DPOS;

    Clear_gravityDisabled();

    if (((animUserFlag & 0xF) || (blendUserFlag & 0xF)) && !(animUserFlag & 0x20000)) {
        U32 moveFlag = animUserFlag & 0xF;
        if (!moveFlag) {
            moveFlag = blendUserFlag & 0xF;
        }

        switch (moveFlag) {
        case 6:
            mag = 0.0f;
            break;
        case 1:
        case 2:
        case 5:
        case 7:
        case 9:
        case 10:
        case 13:
            if (dir_dp <= 0.0f) goto lean;
            mag = scalemag * dir_dp;
            break;
        case 3:
        case 11:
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
        case 8:
            if (dir_dp <= 0.0f && !cheatMode) goto lean;
            mag = scalemag * dir_dp;
            break;
        }

        switch (animUserFlag & 0xF) {
        case 1:
        case 2:
            CalcAnimSpeed(mag, animWalk);
            break;
        case 3:
        case 12:
            CalcAnimSpeed(mag, animRun);
            break;
        case 6:
            break;
        case 5:
            CalcAnimSpeed(mag, animSwim);
            break;
        }

        if (surfSlickRatio && IsControlOn()) {
            if (mag) {
                F32 accelMag;
                F32 peakLerp;
                F32 slickLerp = 1.3333334f * surfSlipTimer;
                slickLerp = (1.0f - slickLerp) * surfSlickRatio + 20.0f * slickLerp * surfSlickRatio;
                if (moveFlag == 2 || moveFlag == 10 || moveFlag == 1) {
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

            if (cheatMode) {
                mag *= 3.0f;
                if (pad && pad->On(k_XPAD_L1 | k_XPAD_L2 | k_XPAD_R1 | k_XPAD_R2)) {
                    mag *= 4.0f;
                }
            }

                F32 sinAngle = isin(angle);
                frame->setDpos().x = sinAngle * mag;
                F32 cosAngle = icos(angle);
                frame->setDpos().z = cosAngle * mag;

                frame->mode |= k_XENT_SET_DPOS;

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

    if (animUserFlag & 0x10) {
        if (model->Anim->Single->State->Data->NumAnims[1] == 2)
            model->Anim->Single->BilinearLerp[1] = walkLerp;

        if (animUserFlag & 0x2000000)
            model->Anim->Single->BilinearLerp[0] = x < 0.0f ? 0.0f : 2.0f;
        else
            model->Anim->Single->BilinearLerp[0] = leanLerp;
    }

    if (blendUserFlag & 0x10) {
        if (model->Anim->Single->Blend->State->Data->NumAnims[1] == 2)
            model->Anim->Single->Blend->BilinearLerp[1] = walkLerp;

        if (blendUserFlag & 0x2000000)
            model->Anim->Single->Blend->BilinearLerp[0] = x < 0.0f ? 0.0f : 2.0f;
        else
            model->Anim->Single->Blend->BilinearLerp[0] = leanLerp;
    }
}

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

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("!(numLerp & 1)", "numLerp should be even", "numLerp >= 4", "numLerp should be at least 4",
                   "num_segments <= 2", "num_segments <= MAX_SUPRESS_CURVE_SEGS");
#endif

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("SHAGGY8: Unsupported magnet type...\n");
#endif

void zCommonPlayer::Update_Ledge(F32 dt)
{
    ledge.flags.foundValidLedge = false;

    bool on_ledge_now = (xEntGetAnimFlags(this) & 0x100) != 0;

    if (ledge.flags.inLedgeAnim != on_ledge_now) {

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

    if (xEntGetAnimFlags(this) & 0x100) {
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
        xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z, nfpoly.box.upper.x, nfpoly.box.upper.y,
                 nfpoly.box.upper.z);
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
                xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z, nfpoly.box.upper.x,
                         nfpoly.box.upper.y, nfpoly.box.upper.z);
            }
#endif

            if (xSceneNearestFloorPoly(sc, &nfpoly, 0x10, 0x46)) {
                Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection);
            }
        }
    }

    if (ledge.state == LedgeState_JumpInterp && !ledge.flags.foundValidLedge) {
        ledge.state = LedgeState_None;
    }

}




void zCommonPlayer::ResetRespawnTimer()
{
    respawnTimer = 4.0f;
}

void zCommonPlayer::Update_Control()
{
    if (controlOnEvent) {
        TurnControlOn(CONTROL_OWNER_EVENT);
        controlOnEvent = 0;
    }
}

// ADDED (evilengine): as Rise of the Underminer's zCommonPlayer::AddStates. Without it the layer's zPlayer::AddStates
// (empty) hid Ratatouille's, the players' actions were never made, and their setup crashed on the first one.
void zCommonPlayer::AddStates(xAnimTable* table)
{
    InitActions();

    actionManager.AddStates(table);
}

void zCommonPlayer::AddTransitions(xAnimTable* table)
{
    actionManager.AddTransitions(table);
}

void zCommonPlayer::SetJump(zJump* new_jump)
{
    zPlayer::SetJump(new_jump);
    if (new_jump) {
        stepfx.footsteps[0].last_emit_position = xVec3::m_Null;
        stepfx.footsteps[1].last_emit_position = xVec3::m_Null;
    }
}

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

} // namespace in2

#endif
