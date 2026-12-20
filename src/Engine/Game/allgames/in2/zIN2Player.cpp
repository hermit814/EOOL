// ADDED (evilengine, --allgames): generated from Rise of the Underminer's side (ROTU) of zPlayer.cpp, then adapted to
// build on Ratatouille's engine. Part of the Rise of the Underminer player layer (namespace in2), which Mr.
// Incredible and Frozone build on in the Ratatouille prototype; see docs/allgames.md. Everything here is in
// namespace in2, so its names don't clash with Ratatouille's classes of the same names.
#if ALLGAMES_SUPPORT

#include "xCommon.h"
#include "zPlayer.h"
#include "zPlayerBase.h"
#include "zGlobals.h"
#include "zEvent.h"
#include "zCheat.h"
#include "zPad.h"
#include "zMain.h"
#include "zFXFireTrail.h"
#include "xDebugTweak.h"
#include "xShadowSimple.h"
#include "xstransvc.h"
#include "zScene.h"
#include "xMath.h"
#include "zTransient.h"
#include "zEntTrigger.h"
#include "zSurface.h"
#include "zGameState.h"
#include "xScrFx.h"
#include "iScrFx.h"
#include "iDraw.h"
#include "xLight.h"
#include "xString.h"
#include "xRenderState.h"
#include "iDebug.h"
#include "zPlatform.h"
#include "xPlatformAsset.h"
#include "zCam.h"
#include "xDraw.h"
#include "xColor.h"
#include "xSndMgr.h"
#include "zHashes.h"
#include "zIncrediSlam.h"
#include "zHud.h"
#include "zTalkBox.h"
#include "zReactiveAnimation.h"
#include "iAnimSKB.h"
#include "iModel.h"
#include "zHitParameters.h"
#include "xQuickCull.h"
#include "xSurface.h"
#include "xModelAsset.h"
#include "xCollideSweptSphere.h"
#include "xMemory.h"
#include "zPlayerConstrainer.h"
#include "zGrid.h"
#include "xGrid.h"
#include "xBound.h"
#include "zNPCCommon.h"
#include "zEconomics.h"
#include "zNPCLevelSpecific.h"
#include "xNavigationMeshAsset.h"
#include "xHud.h"
#include "xMovePoint.h"
#include "xTRC.h"
#include "zConditional.h"
// #include "zFrozonePlayer.h" (Mr. Incredible and Frozone: stage 3 step 2)
#include "zHudExperiencePointMeter.h"
#include "zHudHealthMeter.h"
#include "zHudSuperMoveVials.h"
// #include "zMrIncrediblePlayer.h" (Mr. Incredible and Frozone: stage 3 step 2)
#include "zNPCBehavior.h"
#include "zNPCTypes.h"
#include "zOneLinerSystem.h"
#include "zUI.h"
#include "zUICustomHUD.h"
#include "zUIIncredibles.h"
#include "zMeshCollision.h"
#include "decomp.h"
#include <stdio.h>
#include <string.h>
#include "allgames/in2/zIN2Player.h"
#include "allgames/zAllGames.h"

namespace in2
{
#define MAX_COLLISION_DEPTH 8

S32 zPlayer::galleryPickupPoints;

xTWEAKABLE F32 PREDICT_SMOOTH = 0.1f;
xTWEAKABLE F32 TERMINAL_VELOCITY = 19.0f;
xTWEAKABLE F32 PLAYER_SCREEN_RADIUS = 1.0f;
xTWEAKABLE F32 HALF_PLAYER_HEIGHT = 1.0f;

namespace
{
    xTWEAKABLE F32 EXTRA_START_FADE_DIST = 0.0f;
    xTWEAKABLE F32 EXTRA_END_FADE_DIST = 10.0f;
    xTWEAKABLE bool drawScreenBound = false;
    xTWEAKABLE bool drawDebugAnim = false;
    xTWEAKABLE bool drawPrediction = false;
    xTWEAKABLE F32 LEDGE_UP_BIAS = 0.5f;
    xTWEAKABLE F32 LEDGE_DOWN_BIAS = 1.5f;
    xTWEAKABLE F32 LEDGE_FORWARD_BIAS = 0.5f;
    xTWEAKABLE bool DRAW_JSP_POLY = false;

    namespace tweak
    {
        namespace blur
        {
            xTWEAKABLE bool override = false;
            xTWEAKABLE bool active = false;
            xTWEAKABLE F32 radius = 1.0f;
            xTWEAKABLE S32 max_card_renders = 20;
            xTWEAKABLE F32 color_red = 1.5f;
            xTWEAKABLE F32 color_green = 1.5f;
            xTWEAKABLE F32 color_blue = 1.5f;
            xTWEAKABLE F32 color_alpha = 1.0f;
            xTWEAKABLE F32 card_dist = 0.05f;
            xTWEAKABLE F32 zbias = 0.0f;
            xTWEAKABLE F32 lifetime = 0.15f;
        } // namespace blur

#if DEBUG || RELEASE
        void add_tweaks()
        {
            const char* prefix = "Player|";
            xAUTOTWEAK_BOOL_VAR(prefix, blur::override, NULL, NULL, 0, true);
            xAUTOTWEAK_BOOL_VAR(prefix, blur::active, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blur::radius, 0.1f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blur::max_card_renders, 1, 32, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blur::color_red, 0.0f, 2.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blur::color_green, 0.0f, 2.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blur::color_blue, 0.0f, 2.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blur::color_alpha, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blur::card_dist, 0.01f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blur::zbias, -1e9f, 1e9f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blur::lifetime, 0.0f, 100.0f, NULL, NULL, 0, true);
        }
#else
        void add_tweaks()
        {
        }
#endif
    } // namespace tweak

    void bound_update_wrapper(xEnt* ent, xVec3* pos)
    {
        ((zPlayer*)ent)->BoundUpdate(pos);
    }

    void BeforeAnimMatricesWrapper(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone)
    {
        ((zPlayer*)play->Object)->BeforeAnimMatrices(play, quat, tran, bone);
    }

    xTWEAKABLE bool drawPlayerAxis = false;
    bool drawLorez;

    F32 normalize(xVec3& v)
    {
        F32 len2 = v.length2();

        if (len2 < 1e-6f) {
            return 0.0f;
        }

        F32 length = xsqrt(len2);
        xVec3ScaleC(v, 1.0f / length);
        return length;
    }

} // namespace

bool zPlayerIsOnScreen(xVec3 pos)
{
    pos.y += HALF_PLAYER_HEIGHT;

    RwSphere worldsph;
    worldsph.center = (RwV3d&)pos;
    worldsph.radius = PLAYER_SCREEN_RADIUS;
    switch (RwCameraFrustumTestSphere(xglobals->screen->icam, &worldsph)) {
    default:
        return true;
    case rwSPHEREOUTSIDE:
        return false;
    }
}

void zPlayer::GiveGalleryPickupPoints(S32 points)
{
    galleryPickupPoints += points;
}

S32 zPlayer::GetGalleryPickupPoints()
{
    return galleryPickupPoints;
}

void zPlayer::SwitchedNavmeshes()
{
    S32 count = CURPLAYERS.size();
    for (S32 i = 0; i < count; i++) {
        zPlayer* p = AsPlayer(CURPLAYERS[i]); // ADDED (evilengine, --allgames): only the layer's players
        if (p) {
            p->SwitchNavMesh();
            p->helperAI.SwitchNavMesh(p->bound.sph.r);
        }
    }
}

void zPlayer::SwitchNavMesh()
{
    validMeshPos.SwitchNavMesh(bound.sph.r, ePlayerJumpVolume, true);
    if (!currentMeshPos.SwitchNavMesh(bound.sph.r, ePlayerJumpVolume, false)) {
        Damage(zCombatDamageInfo(NULL, GetMaximumHitPoints(), zHS_DEATHPLANE, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 6));
    }
}

bool zPlayer::IsDefinitelyOffScreen() const
{
    xVec3 pos = frame->mat.pos;
    pos.y += HALF_PLAYER_HEIGHT;

    RwSphere worldsph;
    worldsph.center = (RwV3d&)pos;
    worldsph.radius = PLAYER_SCREEN_RADIUS;
    switch (RwCameraFrustumTestSphere(xglobals->screen->icam, &worldsph)) {
    default:
        return false;
    case rwSPHEREOUTSIDE:
        return true;
    }
}

void zPlayer::SetupHumanPlayer(bool useUnusedPad)
{
    if (brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
        S32 port = zPlayerMRIGetLastUsedPad();
        if (port == -1 || useUnusedPad) {
            pad = zPad::GetUnusedPad(false);
        } else {
            pad = zPad::CreatePadAtPort(port, false);
        }

        if (globals.enableHUD) {
            if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Portrait], eEventInvisible);
            }
        }
    } else {
        S32 port = zPlayerFROGetLastUsedPad();
        if (port == -1 || useUnusedPad) {
            pad = zPad::GetUnusedPad(false);
        } else {
            pad = zPad::CreatePadAtPort(port, false);
        }

        if (globals.enableHUD) {
            if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Portrait], eEventInvisible);
            }
        }
    }

    playerInput.SetHumanControl(true, pad, NULL);
    Set_cameraFocus(true);
    Set_humanPlayer(true);
}

struct xEntPlayerAsset
{
    U32 lightKitID;
};

fire_trail::config chronos_effect_config;

void zPlayer::Init(xEntAsset* asset)
{
    zAllGames_Trace("allgames:     player init: pads\n"); // ADDED (evilengine): load progress
    meshCircle.Reset();
    zPlayerFlags = 0;

    if (globals.enableHelperAI && (xTRCPadCountWereActiveTotal() != 2 || zAllGames_PartyWanted())) { // ADDED: party
        if (IsLeadPlayer(this)) { // ADDED (evilengine): was brain_id == globals.firstPlayerBrainID
            SetupHumanPlayer(true);
        } else {
            pad = zPad::GetUnusedPad(true);
            helperAI.SetPlayer(this);
            if (globals.enableHUD) {
                if (brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
                    if ((pUICustomHUDManager && !pUICustomHUDManager->IsPlayerHUDInState(eEventUIHUDPlayerMRIFollow))) {
                        if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIFollow);
                    }
                } else if ((pUICustomHUDManager && !pUICustomHUDManager->IsPlayerHUDInState(eEventUIHUDPlayerFROFollow))) {
                    if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROFollow);
                }
            }

            playerInput.SetHumanControl(false, pad, &helperAI);
        }

        helperAI.EnableAttackState(globals.enableHelperAIAttack);
    } else {
        SetupHumanPlayer(false);
    }

    Set_wasRendered(false);
    Set_wasUpdated(false);
    Clear_cutsceneReady();

    zAllGames_Trace("allgames:     player init: entity\n"); // ADDED (evilengine): load progress
    zEntInit(this, asset, 'PLYR');
    zAllGames_Trace("allgames:     player init: entity done\n"); // ADDED (evilengine): load progress

    chkby |= k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;

    Set_refract(false);
    Set_reflect(false);

    idleAnimationTimer = 0.0f;

    fire_trail::setup();
    chronos_effect_config = fire_trail::default_config;

    parameters = zEntGetModelParams(asset->modelInfoID, &parametersSize);

    ParseIni();
    zAllGames_Trace("allgames:     player init: parameters read\n"); // ADDED (evilengine): load progress

    entShadow = &entShadow_embedded;
    simpShadow = &simpShadow_embedded;

    xShadowSimple_CacheInit(simpShadow, this, 0x50);
    xVec3Copy(&entShadow->pos, &asset->pos);
    xVec3Init(&entShadow->vec, 0.0f, 1.0f, 0.0f);
    entShadow->shadowModel = NULL;

    xEntPlayerAsset* plyrAsset = (xEntPlayerAsset*)((xLinkAsset*)(asset + 1) + linkCount);
    if (plyrAsset->lightKitID) {
        xLightKit* pLightKit = (xLightKit*)xSTFindAsset(plyrAsset->lightKitID, NULL);
        if (pLightKit && pLightKit->tagID != IDTAG('T','I','K','L')) {
            pLightKit = NULL;
        }

        if (pLightKit) {
            xModelInstance* pModel = model;
            while (pModel) {
                pModel->LightKit = pLightKit;
                pModel = pModel->Next;
            }
        }
    }

    for (xModelInstance* m = model; m; m = m->Next)
        m->Flags |= ModelInstance_Render | ModelInstance_Eval;

    hirezModel = model;
    if (!lorezModelID)
        lorezModel = hirezModel;
    else {
        RpAtomic* file = (RpAtomic*)xSTFindAsset(lorezModelID, NULL);
        xASSERT_L(327, file != NULL);
        // ADDED (evilengine): a pack without the low-detail model uses the full one (Ratatouille's asserts are off)
        lorezModel = file ? xEntLoadModel(NULL, file) : NULL;
        if (!lorezModel) {
            zAllGames_Trace("allgames:     player init: no low-detail model 0x%08X, using the full one\n", lorezModelID);
            lorezModel = hirezModel;
        }
        xASSERT_L(329, lorezModel);

        if (lorezModel) {
            lorezModel->Anim = hirezModel->Anim;
            lorezModel->modelID = lorezModelID;
            lorezModel->LightKit = hirezModel->LightKit;
            lorezModel->Flags |= ModelInstance_UpdateAnim | ModelInstance_ChooseTransition;
            for (xModelInstance* m = lorezModel; m; m = m->Next) {
                m->Mat = hirezModel->Mat;
                m->Flags |= ModelInstance_Render | ModelInstance_Eval;
                m->Scale = hirezModel->Scale;
            }

            entShadow->shadowModel = lorezModel->Data;
        }
    }

    Set_collisionOn();

    xEntEnable(this);
    xEntShow(this);
    Set_visible(true);

    pflags &= (U8)~k_XENT_HAS_GRAVITY;
    collis->chk &= (U8)~k_XENT_COLLTYPE_TRIG;
    collis->chk &= k_XENT_COLLTYPE_DYN;

    render = (xEntRenderCallback)zPlayerRender;
    update = zPlayerUpdate;
    eventFunc = zPlayerEventCB;
    bupdate = bound_update_wrapper;

    move = zPlayerMove;
    idleSoundTimer = 5.0f * xurand() + 5.0f;
    Clear_switch_to_slide();

    if (linkCount)
        link = (xLinkAsset*)(asset + 1);
    else
        link = NULL;

    Clear_switch_to_slide();
    idleSoundTimer = 5.0f * xurand() + 5.0f;

    update_dt = SECS_PER_VBLANK;
    last_update_dt = SECS_PER_VBLANK;

    InitHitSoundsMap();

    pHealthMeter = xMEMNEW(eMemMgrTag_HUD) zHud::HealthMeter();
    pSuperMoveVials = xMEMNEW(eMemMgrTag_HUD) zHud::SuperMoveVials();
    pExperiencePointMeter = xMEMNEW(eMemMgrTag_HUD) zHud::ExperiencePointMeter();

    reticleTarget = NULL;
    reticleRot = 0.0f;
    reticleAlpha = 0.0f;
    reticleModel = (RpAtomic*)xSTFindAsset(HASH_target_reticle, NULL);

    zAllGames_Trace("allgames:     player init: HUD meters\n"); // ADDED (evilengine): load progress
    zHud::hud_system::instance().add(pHealthMeter);
    zHud::hud_system::instance().add(pSuperMoveVials);
    zHud::hud_system::instance().add(pExperiencePointMeter);

    mblur_setup();
    model->Anim->BeforeAnimMatrices = BeforeAnimMatricesWrapper;
    visuallyIdentifyTimer = 0.0f;
    zAllGames_Trace("allgames:     player init done\n"); // ADDED (evilengine): load progress
}

void zPlayer::BeforeAnimMatrices(xAnimPlay*, xQuat*, xVec3* tran, S32)
{
    const S32* bones = GetHeadBones();

    if (gCheats.scaleHead && bones) {
        F32 scale = zCheatGetHeadScale();
        for (S32 i = 1; bones[i] != -1; i++) {
            xVec3ScaleC(tran[bones[i]], scale);
        }
    }
}

F32 zPlayer::GetHealthRatio() const
{
    return pHealthMeter->GetRatio();
}

void zPlayer::SceneEnter(zScene* scene)
{
    if (globals.enableHelperAI) {
        helperAI.SceneEnter(scene);
    }

    floor_entity = NULL;
}

void zPlayer::SceneExit(zScene* scene)
{
    if (globals.enableHelperAI) {
        helperAI.SceneExit(scene);
    }

    floor_entity = NULL;
}

#if DEBUG || RELEASE
void zPlayer::SetupTweaks()
{

    xTWEAK_BOOL("Debugging Options|Player|Draw Player Axis", &drawPlayerAxis, NULL, NULL, 0);
    xTWEAK_BOOL("Debugging Options|Player|Draw Lorez", &drawLorez, NULL, NULL, 0);
    xTWEAK_BOOL("Debugging Options|Player|Draw JSP Poly", &DRAW_JSP_POLY, NULL, NULL, 0);

    xTWEAK("Player|Terminal Velocity", &TERMINAL_VELOCITY, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Prediction Smoothing", &PREDICT_SMOOTH, 0.0f, 1.0f, NULL, NULL, 0);
    xTWEAK("Player|Ledge Detection|LEDGE_UP_BIAS", &LEDGE_UP_BIAS, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("Player|Ledge Detection|LEDGE_DOWN_BIAS", &LEDGE_DOWN_BIAS, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("Player|Ledge Detection|LEDGE_FORWARD_BIAS", &LEDGE_FORWARD_BIAS, 0.0f, 1000.0f, NULL, NULL, 0);

    const char* prefix = "Player|Controls|";
    char buffer[128];
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_JUMP, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_ACTION_MOVE, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_OTHER_MOVE, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_CONTEXT_MOVE, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);

    tweak::add_tweaks();

    sprintf(buffer, "Player|%s|", xSceneID2Name(xglobals->sceneCur, id));
    prefix = buffer;
    xAUTOTWEAK(prefix, "Position", &frame->mat.pos, 0, 0, NULL, NULL, 4, false);
    xAUTOTWEAK(prefix, "Velocity ", &frame->vel, 0, 0, NULL, NULL, 4, false);

    sprintf(buffer, "Player|OnScreen|");
    xAUTOTWEAK_BOOL_VAR(prefix, drawScreenBound, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, PLAYER_SCREEN_RADIUS, 0.0f, 5.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, HALF_PLAYER_HEIGHT, 0.0f, 1000.0f, NULL, NULL, 0, true);

    sprintf(buffer, "Player|");
    xAUTOTWEAK_BOOL(prefix, "Draw Debug Anim Physics", &drawDebugAnim, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Prediction", &drawPrediction, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Fade|Extra start fade dist", &EXTRA_START_FADE_DIST, 0.0f, 100000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Fade|Extra end fade dist", &EXTRA_END_FADE_DIST, 0.0f, 100000.0f, NULL, NULL, 0, false);
}
#endif

bool zPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
    playStats.damageTaken += damageInfo.damage;

    if (IsDead()) {
        if (driver) {
            if (driver)
                driver->driving_count--;
            driver = NULL;
            xVec3Copy(&frame->vel, &g_O3);
            xVec3Copy(&frame->oldvel, &g_O3);
        }

        zEntEvent(NULL, this, eEventPlayerDeath, NULL, NULL, 0);
        if (damageInfo.from) {
            zEntEvent(damageInfo.from, eEventNPCKillsPlayer);
        }
    }

    return true;
}

namespace
{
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

void zPlayer::Update_MiscDamage(F32)
{

    xSphere* spheres[6];
    S32 spheres_size = GetCollisionSpheres((const xSphere**)spheres);
    xASSERT_L(650, spheres_size <= ARRAY_LENGTH(spheres));
    xASSERT_L(651, spheres_size > 0);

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

        if (hit->knockbackDir == xVec3::m_Null) {
            const xVec3& hitcenter = *xBoundCenter(&hit->bound);
            xVec3 hitdir = { 0.0f, 0.0f, 0.0f };
            xVec3SubMacro(&hitdir, &(*o)->center, &hitcenter);
            hitdir.up_normalize();
            hit->knockbackDir = hitdir;
        }

        zCombatDamageInfo info;
        if (hit->source == zHS_FIRE)
            info.flags |= 0x1;
        info.from = NULL;
        info.damage = hit->damage;
        info.source = hit->source;
        info.target = zHT_GENERAL;
        info.knockback.x = hit->knockbackDir.x * hit->knockbackAmt;
        info.knockback.y = hit->knockbackDir.y * hit->knockbackAmt;
        info.knockback.z = hit->knockbackDir.z * hit->knockbackAmt;
        info.hitLocation.x = (*o)->center.x - hit->knockbackDir.x * (*o)->r;
        info.hitLocation.y = (*o)->center.y - hit->knockbackDir.y * (*o)->r;
        info.hitLocation.z = (*o)->center.z - hit->knockbackDir.z * (*o)->r;
        Damage(info);
    }
}

void zPlayer::CollideTrigger(xScene* sc)
{
    xASSERT_L(722, sc);

#if DEBUG || RELEASE
    zEntTriggerDMDrawthem();
#endif

    if (Get_walkingOn()) {
        return;
    }

    xVec3 end_pos;
    xVec3Add(end_pos, frame->mat.pos, frame->getDpos());

    if (HUGE == trigLastFramePos.x) {
        trigLastFramePos = end_pos;
    }

    xVec3 start_pos = trigLastFramePos;
    xVec3 frame_disp;
    xVec3Sub(frame_disp, end_pos, start_pos);
    if (frame_disp.length2() > xsqr(20.0f)) {
        start_pos = frame->mat.pos;
        xVec3Sub(frame_disp, end_pos, start_pos);
    }
    xVec3 frame_dir;
    F32 frame_dist = xVec3NormalizeSafe(frame_dir, frame_disp);
    if (0.0f == frame_dist) {
        frame_dir = frame->mat.at;
    }

    trigLastFramePos = end_pos;

    xEnt** triggers[2] = { sc->trigs, sc->specialTriggers };
    S32 numTriggers[2] = { sc->numTrigs, sc->numSpecialTriggers };
    S32 triggerTypes;
    U32 playerMask;
    switch (brain_id) {
    case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
        playerMask = 0x8;
        break;
    case PLAYER_TYPE_FROZONE:
        playerMask = 0x10;
        break;
    default:
        playerMask = 0x1;
    }

    for (triggerTypes = 0; triggerTypes < ARRAY_LENGTH(triggers); triggerTypes++) {
        for (S32 i = 0; i < numTriggers[triggerTypes]; i++) {
            zEntTrigger* trig = (zEntTrigger*)triggers[triggerTypes][i];

            if (!xBaseIsEnabled(trig)) {
                continue;
            }

            xTriggerAsset* tasset = (xTriggerAsset*)(trig->asset + 1);
            xASSERT_L(837, trig->collType == k_XENT_COLLTYPE_TRIG);

            xRay3 ray;
            ray.origin = start_pos;
            ray.dir = frame_dir;
            ray.min_t = 0.0f;
            ray.max_t = frame_dist;
            ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

            bool start_inside = (trig->entered & playerMask & 0x18) ? true : false;
            bool end_inside = false;
            bool collide = false;

            switch (trig->subType) {
            case eEntTriggerTypeBox:
                xVec3 start, end;
                xMat4x3ToLocal(&end, &trig->frame->mat, &end_pos);
                xMat4x3ToLocal(&start, &trig->frame->mat, &start_pos);
                collide = xRayHitsTrigger(start, end, trig->triggerBox, end_inside);
                break;
            case eEntTriggerTypeSphere:
                xSphere sphere;
                sphere.center = tasset->p[0];
                sphere.r = tasset->p[1].x;
                collide = xRayHitsTrigger(start_pos, end_pos, frame_dir, frame_dist, sphere, end_inside);
                break;
            }

            if ((collide && !start_inside && !end_inside) || (!start_inside && end_inside)) {
                if (!(tasset->flags & eDirectionalTrigger) || xVec3Dot(&tasset->direction, &ray.dir) <= 0.0f) {
                    if (playerMask & 0x8) {
                        gThisPlayer = xStrHash("MRI_PLYR");
                        zEntEvent(this, trig, eEventEnterMrI);
                    } else if (playerMask & 0x10) {
                        gThisPlayer = xStrHash("FRO_PLYR");
                        zEntEvent(this, trig, eEventEnterFrozone);
                    }

                    zEntEvent(this, trig, eEventEnterAny);
                    if (trig->entered & 0x1) {
                        zEntEvent(this, trig, eEventEnterAll);
                    } else {
                        zEntEvent(this, trig, eEventEnterOne);
                    }
                }

                trig->entered |= 0x1;
                trig->entered |= playerMask;
            }

            if ((collide && !start_inside && !end_inside) || (!end_inside && start_inside)) {
                if (!(tasset->flags & eDirectionalTrigger) || xVec3Dot(&tasset->direction, &ray.dir) <= 0.0f) {
                    if (playerMask & 0x8) {
                        gThisPlayer = xStrHash("MRI_PLYR");
                        zEntEvent(this, trig, eEventExitMrI);
                    } else if (playerMask & 0x10) {
                        gThisPlayer = xStrHash("FRO_PLYR");
                        zEntEvent(this, trig, eEventExitFrozone);
                    }

                    zEntEvent(this, trig, eEventExitAny);
                    if (trig->entered & 0x1) {
                        zEntEvent(this, trig, eEventExitOne);
                    } else {
                        zEntEvent(this, trig, eEventExitAll);
                    }
                }

                trig->entered &= ~0x1;
                trig->entered &= ~playerMask;
            }
        }

        gThisPlayer = 0;
    }
}

#if DEBUG || RELEASE

#endif

zPlayer::zPlayer()
{
    loaded_assetid = 0;

    lorezModelID = 0;
    depenetration_velocity = -1.0f;
    fallingTime = 0.0f;
    meshCircle.ownerEntity = this;
}

void zPlayer::SetJump(zJump* new_jump)
{
    zCamTrackGround(!new_jump || !new_jump->GetCameraTrack());

    if (currentJump) {
        currentJump->StopBlur();
        currentJump->End();
    }

    if (new_jump) {
        new_jump->StartBlur();
    }

    if (new_jump && new_jump != currentJump) {
        new_jump->Begin();
    }

    currentJump = new_jump;
}

zJump* zPlayer::GetJump() const
{
    return currentJump;
}

void zPlayer::RenderEffects()
{
    VisuallyIdentifyRender();
}

void zPlayer::Render()
{
    flags |= k_XENT_NO_SHADOW;

    if (!Get_visible()) {
        return;
    }

    flags &= (U8)~k_XENT_NO_SHADOW;

    Set_wasRendered(true);
    Set_wasUpdated(false);

    zEnt* ent = this;

    ReticleOrder order = GetReticleOrder(ent);
    if (order == ROR_First) {
        Render_Reticle(ent);
    }

#if DEBUG || RELEASE
    UseLorezModel(drawLorez);
#endif

    xEntRender(this);

    if (order == ROR_Last)
        Render_Reticle(ent);
}

void zPlayer::Reset()
{
    floor_entity = NULL;
    floor_surface = &zSurfaceGetDefault();
    Clear_cutsceneReady();
    Set_wasRendered(false);
    Set_wasUpdated(false);
    Set_visible(true);
    Set_defeated(false);
    Set_navMeshCollision(true);
    oldSlidePen = 0;
    Clear_floor_collision();
    visuallyIdentifyDecal.Reset();

    if (xTRCPadCountWereActiveTotal() != 2 && IsLeadPlayer(this) && !Get_humanPlayer()) { // ADDED (evilengine): lead
        zPlayer* other = GetPartner(this); // ADDED (evilengine, --allgames): the other of the layer's players
        if (other) {
            MakeHumanPlayer(other->TakePad(), false);
            other->MakeAIPlayer();
        }
    }

    zAllGames_Trace("allgames:     player reset: pads done\n"); // ADDED (evilengine): load progress
    for (S32 i = 0; i < ezNPCAT_Total; i++) {
        npcAttacker[i].npcAttackerTotal = 0;
        npcAttacker[i].npcAttackerTotalLastFrame = 0;
    }
    roundRobinMelee = NULL;
    roundRobinTimeOut = 0.0f;
    enemyKilledComboTimer = 0.0f;
    enemyKilledCombo = 0;

    trigLastFramePos.x = HUGE;
    trigLastFramePos.y = 0.0f;
    trigLastFramePos.z = 0.0f;

    Set_collisionOn();
    SetJump(NULL);

    xVec3Init(&predictCurrDir, 0.0f, 1.0f, 0.0f);
    predictCurrVel = 0.0f;

    update = zPlayerUpdate;
    move = zPlayerMove;
    render = (xEntRenderCallback)zPlayerRender;

    if (zGameModeGet() == eGameMode_Game && (zGameStateGet() == eGameState_SceneSwitch || zGameStateGet() == eGameState_Play || zGameStateGet() == eGameState_GameStats)) {
    } else if (zGameModeGet() == eGameMode_Game && zGameStateGet() == eGameState_LoseChance) {
        ResetHealth();
    } else {
        ResetHealth();
    }

    controlOff = 0;
    controlOnEvent = 0;
    teeter = 0;
    slide = 0;
    slideTimer = 0.0f;
    controlOffTimer = 0.0f;
    controlOnTime = 0.0f;
    cheatMode = false;

    floorNorm = g_Y3;

    collis->chk = k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV;

    zAllGames_Trace("allgames:     player reset: entity\n"); // ADDED (evilengine): load progress
    xEntReset(this);
    zAllGames_Trace("allgames:     player reset: drive\n"); // ADDED (evilengine): load progress

    xVec3Copy(&frame->rot.axis, &g_Y3);
    frame->rot.angle = asset->ang.x;

    xEntDriveInit(GetDrive(), this);
    GetDrive()->flags = 1;

    xEntBeginCollide(this, globals.sceneCur, 0.0f);
    zAllGames_Trace("allgames:     player reset: animation\n"); // ADDED (evilengine): load progress

    xMat4x3Identity(&reticleMat);
    reticleTarget = NULL;

    model = hirezModel;

        xAnimState* firstState = model->Anim->Table->StateList;
        xAnimSingle* single = model->Anim->Single;

        xAnimPlaySetState(single, firstState);

        if (firstState->BeforeEnter) {
            firstState->BeforeEnter(single->Play, firstState, single->Play->Object);
        }

    if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
        TurnControlOff(CONTROL_OWNER_EVENT);
        controlOnEvent = 0;
    }

    xScrFxFade(&g_BLACK, &g_CLEAR, 1.0f, 0);

    floorNorm = g_Y3;
    floor_bspTriangle = NULL;
    currentIsNearLedgeValid = false;

    if (lorezModel != hirezModel) {
        for (xModelInstance* m = lorezModel; m; m = m->Next)
            m->Scale = hirezModel->Scale;
    }

    mblur_reset();
    visuallyIdentifyTimer = 0.0f;

#if DEBUG || RELEASE
    AnimPhysicsDebugReset();
#endif

    zAllGames_Trace("allgames:     player reset: navigation mesh\n"); // ADDED (evilengine): load progress
    currentMeshPos.FindAnyValidAutoY(frame->mat.pos, ePlayerJumpVolume, false);
    if (!currentMeshPos.Valid()) {
        zMeshPosition::GetClosestPosition(frame->mat.pos, currentMeshPos);
        frame->mat.pos = currentMeshPos.GetPoint();
    }

    validMeshPos = currentMeshPos;
    Set_onMesh(true);
    zAllGames_Trace("allgames:     player reset: helper AI\n"); // ADDED (evilengine): load progress
    helperAI.Reset();
    zAllGames_Trace("allgames:     player reset done\n"); // ADDED (evilengine): load progress
}

void zPlayer::BeginUpdate(F32 dt)
{
    if (dt < EPSILON) {
        return;
    }

    if (GetControlOff()) {
        if (GetControlOff() & CONTROL_OWNER_INTERACTION) {
            playerInput.Update(dt);
            bool interact = playerInput.on.interact;
            playerInput.Clear();
            playerInput.on.interact = interact;
        } else {
            playerInput.Clear();
        }
    } else {
        playerInput.Update(dt);
    }

    zEnt* ent = this;
    last_update_dt = update_dt;
    update_dt = dt;
    lastmat = ent->frame->mat;

#if DEBUG || RELEASE
    Update_SlowMotion(dt);
#endif

    Update_PlaySoundInIdleAnim(dt);
    Update_Prediction(dt);

    xEntBeginUpdate(ent, globals.sceneCur, dt);
}

namespace
{
    bool InheritVelocity(zPlayer* player, xEnt* ent_jumping_off_of)
    {
        xASSERT_L(1602, player != NULL && ent_jumping_off_of != NULL);

        if (ent_jumping_off_of->baseType == eBaseTypePlatform) {
            return true;
        }

        if (ent_jumping_off_of->baseType == eBaseTypeTrainCar) {
            return true;
        }

        return false;
    }
} // namespace

void zPlayer::UpdatePlayerDrive(F32 dt)
{
    xEntDrive* drv = GetDrive();

    if (drv->oldDriver && !(drv->oldDriver->chkby & k_XENT_COLLTYPE_PC)) {
        drv->influenceOfOldDriver = 0.0f;
    }

    if (drv->oldDriver) {
        if (drv->oldDriver->baseType == eBaseTypeNPC || drv->oldDriver->baseType == eBaseTypeBoulder ||
            drv->oldDriver->baseType == eBaseTypeTrainCar ||
            (drv->oldDriver->baseType != eBaseTypePlatform && (drv->oldDriver->moreFlags & k_MORE_FLAGS_ANIM_COLL))) {
            if (!drv->influenceOfOldDriver) {
                drv->oldDriver = NULL;
                drv->outroTime = 0.0f;
            }
        } else {
            xASSERT_L(1660, drv->oldDriver->baseType == eBaseTypePlatform);

            zPlatform* oplat = (zPlatform*)drv->oldDriver;
            if (!drv->influenceOfOldDriver) {
                drv->oldDriver = NULL;
                drv->outroTime = 0.0f;

                if (oplat->subType == ePlatformTypeBreakaway) {
                    zPlatform_Dismount(oplat);
                }

                if (oplat->plat_asset->flags & 0x1) {
                    zPlatform_Shake(oplat, dt);
                }
            }
        }
    }

    xEnt* floor_entity = GetFloorEntity();
    zPlatform* platform = (floor_entity && floor_entity->baseType == eBaseTypePlatform) ? (zPlatform*)floor_entity : NULL;

    if (!floor_entity) {
        if (drv->driver) {
            zEntEvent(drv->driver, eEventDismount);
            if (GetJump()) {
                if (InheritVelocity(this, drv->driver) == true) {
                    xASSERT_L(1706, drv->driver->frame != NULL);
                    frame->vel += drv->driver->frame->oldvel;
                    xEntDriveDismount(drv, 0.0f);
                } else {
                    xEntDriveDismount(drv, 1.0f);
                }
            } else {
                xEntDriveDismount(drv, 0.3f);
            }
        }
    } else {
        xSurface* surf = floor_entity->model ? floor_entity->model->Surf : NULL;
        if (surf && surf->state == 0 && zSurfaceGetDamageType(surf) != 0) {
            return;
        }

        if (floor_entity != drv->driver) {
            if (drv->driver) {
                zEntEvent(drv->driver, eEventDismount);
                xEntDriveDismount(drv, 0.3f);
            }

            if (floor_entity->baseType == eBaseTypeBoulder || (floor_entity->moreFlags & k_MORE_FLAGS_ANIM_COLL) ||
                floor_entity->baseType == eBaseTypeTrainCar) {
                xEntDriveMount(drv, floor_entity, 0.15f, NULL);
                return;
            }

            if (floor_entity->baseType != eBaseTypePlatform) {
                return;
            }

            platform = (zPlatform*)floor_entity;
            if (!(platform->plat_flags & 0x1)) {
                return;
            }

            if (platform->subType != ePlatformTypeSpringboard) {
                if (platform->subType == ePlatformTypeTeeter) {
                    xEntDriveMount(drv, platform, 0.5f, NULL);
                } else {
                    xEntDriveMount(drv, platform, -0.01f, NULL);
                }

                zEntEvent(platform, eEventMount);

                if (platform->subType == ePlatformTypeBreakaway) {
                    zPlatform_Mount(platform);
                }

                if (platform->plat_asset->flags & 0x1) {
                    zPlatform_Shake(platform, dt);
                }
            }
        } else {
            platform = (zPlatform*)drv->driver;
        }

        xASSERT_L(1796, platform);

        if (platform->subType == ePlatformTypeTeeter) {
            DECOMP_FORCEVREGS(platform);
        }
    }
}

void zPlayer::Update_Entity(F32 dt)
{
    Update_Teeter(dt);
}

void zPlayer::Update_Teeter(F32 dt)
{
    if (teeter) {
        teeter--;
    }

    if (!IsFalling()) {
        for (S32 i = 0; i < 4; i++) {
            if (floorDist[i] > 0.424264f) {
                if (floorTimer[i] >= 0.2f) {
                    floorTimer[i] = 0.2f;
                    teeter = 1;
                    return;
                }

                floorTimer[i] += dt;
            } else {
                floorTimer[i] = 0.0f;
            }
        }
    }
}

void zPlayer::EndUpdate(F32 dt)
{
    zEnt* ent = this;

#if DEBUG || RELEASE
    xMat4x3* pDebugCamMtx = NULL;
    zCamGetDebugMode(&pDebugCamMtx);
    if (pDebugCamMtx) {
        DECOMP_FORCEVREGS(0, 0);
        if (zPad::GetDebugPad()->Pressed(k_XPAD_L2 | k_XPAD_R2)) {
            xVec3 vCameraPos = pDebugCamMtx->pos, vDropPos;
            vDropPos.AddScale(vCameraPos, pDebugCamMtx->at, 6.0f);
            frame->mat.pos = vDropPos;
        }
    }
#endif

    xEntEndUpdate(ent, sc, dt);

    xVec3Sub(&lastDeltaPos, &frame->mat.pos, &ent->frame->oldmat.pos);
    if (gCheats.scaleHead) {
        HeadScaleBeforeRender();
    }

    mblur_update(dt);

#if DEBUG || RELEASE
    if (drawScreenBound) {
        xDrawSetColor(g_PIMP_GOLD);
        xVec3 pos = frame->mat.pos;
        pos.y += HALF_PLAYER_HEIGHT;
        xDrawSphere(&pos, PLAYER_SCREEN_RADIUS);
    }
#endif
}

void zPlayer::Update_Prediction(F32 dt)
{
    zEnt* ent = this;
    xVec3 lastDir;
    F32 newVel, newAngV;

    F32 pow = 1.0f - xpow(PREDICT_SMOOTH, dt);

    xVec3Copy(&lastDir, &predictCurrDir);

    xVec3Sub(&predictCurrDir, &ent->frame->mat.pos, &ent->frame->oldmat.pos);
    xVec3SMulBy(&predictCurrDir, 1.0f / last_update_dt);
    predictCurrDir.y = 0.0f;
    newVel = xVec3Length(&predictCurrDir);
    if (newVel < 0.05f)
        xVec3Copy(&predictCurrDir, &lastDir);
    else
        xVec3SMulBy(&predictCurrDir, 1.0f / newVel);

    F32 velDiff = pow * (newVel - predictCurrVel);
    predictCurrVel += velDiff;

    if (predictCurrVel > 0.05f) {
        xVec3 cross;
        xVec3Cross(&cross, &lastDir, &predictCurrDir);
        newAngV = xasin(cross.y);
        F32 velDot = xVec3Dot(&lastDir, &predictCurrDir);
        if (velDot < 0.0f) {
            if (newAngV > 0.0f) {
                newAngV = M_PI - newAngV;
            } else {
                newAngV = -M_PI - newAngV;
            }
        }

        newAngV /= dt;

        F32 angDiff = pow * (newAngV - predictAngV);
        predictAngV += angDiff;
    } else {
        xVec3Copy(&predictCurrDir, (xVec3*)&model->Mat->at);
        predictAngV -= predictAngV * pow;
    }

    if (predictAngV > 0.05f || predictAngV < -0.05f) {
        F32 r = predictCurrVel / predictAngV;
        xVec3Init(&predictRotate, -predictCurrDir.z, 0.0f, predictCurrDir.x);
        xVec3SMulBy(&predictRotate, r);
        xVec3Sub(&predictTranslate, (xVec3*)&ent->model->Mat->pos, &predictRotate);
    }

}

void zPlayer::Move(xScene*, F32 dt, xEntFrame*)
{
    if (GetJump()) {
        GetJump()->Update(dt);
    }
}

bool zPlayer::IsDoingNuke() const
{
    return false;
}

void zPlayer::RegisterDamage(S32 damage, zHitSource hitSource)
{
    switch (hitSource) {
    case zHS_THROW:
        playStats.rangeDamage += damage;
        break;
    case zHS_NUKE_MRI:
    case zHS_NUKE_FRO:
        playStats.finishingMoves += damage;
        break;
    case zHS_INCREDISLAM_LEVEL1:
    case zHS_INCREDISLAM_LEVEL2:
    case zHS_INCREDISLAM_LEVEL3:
    case zHS_ICE_GLIDE_LEVEL1:
    case zHS_ICE_GLIDE_LEVEL2:
    case zHS_ICE_GLIDE_LEVEL3:
    case zHS_INCREDISLAM_FALL_LEVEL1:
    case zHS_INCREDISLAM_FALL_LEVEL2:
    case zHS_INCREDISLAM_FALL_LEVEL3:
        playStats.airMeleeDamage += damage;
        break;
    case zHS_DODGE_ROLL_LEVEL1:
    case zHS_DODGE_ROLL_LEVEL2:
    case zHS_DODGE_ROLL_LEVEL3:
        playStats.dodgeDamage += damage;
        break;
    case zHS_PUNCH_MRI_1_LEVEL1:
    case zHS_PUNCH_MRI_1_LEVEL2:
    case zHS_PUNCH_MRI_1_LEVEL3:
    case zHS_PUNCH_MRI_2_LEVEL1:
    case zHS_PUNCH_MRI_2_LEVEL2:
    case zHS_PUNCH_MRI_2_LEVEL3:
    case zHS_PUNCH_MRI_3_LEVEL1:
    case zHS_PUNCH_MRI_3_LEVEL2:
    case zHS_PUNCH_MRI_3_LEVEL3:
    case zHS_PUNCH_MRI_4_LEVEL1:
    case zHS_PUNCH_MRI_4_LEVEL2:
    case zHS_PUNCH_MRI_4_LEVEL3:
    case zHS_PUNCH_FRO_1_LEVEL1:
    case zHS_PUNCH_FRO_1_LEVEL2:
    case zHS_PUNCH_FRO_1_LEVEL3:
    case zHS_PUNCH_FRO_2_LEVEL1:
    case zHS_PUNCH_FRO_2_LEVEL2:
    case zHS_PUNCH_FRO_2_LEVEL3:
    case zHS_PUNCH_FRO_3_LEVEL1:
    case zHS_PUNCH_FRO_3_LEVEL2:
    case zHS_PUNCH_FRO_3_LEVEL3:
    case zHS_PUNCH_FRO_4_LEVEL1:
    case zHS_PUNCH_FRO_4_LEVEL2:
    case zHS_PUNCH_FRO_4_LEVEL3:
        playStats.meleeDamage += damage;
        break;
    }
}

void zPlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventBlastDoorsOpening:
        TurnControlOff(CONTROL_OWNER_BLAST_DOORS);
        break;
    case eEventBlastDoorsOpened:
        TurnControlOn(CONTROL_OWNER_BLAST_DOORS);
        break;
    case eEventControlOff:
    {
        bool bPlayerControlWasOn = controlOff == 0 || controlOnEvent != 0;
        TurnControlOff(CONTROL_OWNER_EVENT);
        controlOnEvent = 0;
        controlOffTimer = 1.0f;
        xScrFxLetterbox(TRUE);

        S32 gamestate = zGameStateGet();
        if (gamestate != eGameState_Dead) {
            if (bPlayerControlWasOn) {
                zHud::hud_system::instance().hide();
            }
        }
        break;
    }
    case eEventSetLightKit:
    {
        xLightKit* kit = (xLightKit*)toParamWidget;
        xModelSetLightKit(model, kit, toParam[0]);
        break;
    }
    case eEventControlOn:
    {
        bool bPlayerControlWasOff = controlOff != 0 && controlOnEvent == 0;
        controlOnEvent = 1;
        xScrFxLetterbox(FALSE);

        if (bPlayerControlWasOff) {
            zHud::hud_system::instance().show();
        }
        break;
    }
    case eEventKill:
        if (!IsDead()) {
            Damage(zCombatDamageInfo(
                from, GetMaximumHitPoints(), zHS_EVENT, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 0));
        }
        break;
    case eEventHit:
    {
        S16 damage = toParam ? (0.0f != toParam[0] ? (S16)1 : (S16)toParam[0]) : (S16)1;
        xVec3 direction = { 0.0f, 1.0f, 0.0f };

        Damage(zCombatDamageInfo(from, damage, zHS_GENERAL, zHT_GENERAL, direction, xVec3::m_Null, xVec3::m_Null, 0));
        break;
    }
    case eEventDamagePlayer:
    {
        S32 amount = 1;
        zHitSource source = zHS_EVENT;
        if (toParam) {
            amount = toParam[0];
            source = (zHitSource)(S32)toParam[1];
        }

        xVec3 direction = { 0.0f, 1.0f, 0.0f };
        Damage(zCombatDamageInfo(NULL, amount, source, zHT_GENERAL, direction, xVec3::m_Null, xVec3::m_Null, 0));
        break;
    }
    case eEventPlayerDeath:
        ztalkbox::end_conversation_all();
        break;
    case eEventOutOfBounds:
        break;
    case eEventVisible:
    case eEventFastVisible:
        Set_visible(true);
        break;
    case eEventInvisible:
    case eEventFastInvisible:
        Set_visible(false);
        break;
    case eEventPlayerCameraFocusOff:
        Set_cameraOverrideFocus(true);
        break;
    case eEventPlayerCameraFocusOn:
        Set_cameraOverrideFocus(false);
        break;
    case eEventSceneBegin:
        if (globals.sceneCur->sceneID == IDTAG('A','1','0','1') || globals.sceneCur->sceneID == IDTAG('A','1','0','2') ||
            globals.sceneCur->sceneID == IDTAG('A','1','0','3') || globals.sceneCur->sceneID == IDTAG('A','2','0','1') ||
            globals.sceneCur->sceneID == IDTAG('A','2','0','2') || globals.sceneCur->sceneID == IDTAG('A','2','0','3') ||
            globals.sceneCur->sceneID == IDTAG('A','3','0','1') || globals.sceneCur->sceneID == IDTAG('A','3','0','2') ||
            globals.sceneCur->sceneID == IDTAG('A','3','0','3') || globals.sceneCur->sceneID == IDTAG('B','1','0','1') ||
            globals.sceneCur->sceneID == IDTAG('B','2','0','1') || globals.sceneCur->sceneID == IDTAG('B','3','0','1')) {
            ResetStats();
        }
        break;
    }
}

static F32 reactiveAnimSpeed;

F32 FOLLOW_SND_PITCH = 2.0f;
static const F32 CLOSEFOLLOW_SND_PITCH = 4.0f;
static const F32 GUARD_SND_PITCH = 0.0f;

void zPlayer::Update(F32 dt)
{
    F32 distance = frame->mat.pos.Distance(frame->oldmat.pos);

    if (gCheats.chronos) {
        mblur_activate(1.0f, 0.05f);
    }

    RoundRobinUpdate(dt);

    EnemyKilledComboUpdate(dt);

    bool bNearEnemy = Get_nearEnemy();
    bool bNearEnemyPrevious = Get_nearEnemyPrevious();
    if (bNearEnemy != bNearEnemyPrevious) {
        Set_nearEnemyPrevious(bNearEnemy);
    }

    if (xEntGetAnimFlags(this) & 0x2000000) {
        idleAnimationTimer += dt;
    } else {
        idleAnimationTimer = 0.0f;
    }

    Set_wasRendered(false);
    Set_wasUpdated(true);

    Update_Fall(dt);

    Update_Entity(dt);

    Update_BaseTimers(dt);

    xVec3 dpos;
    dpos.Sub(frame->mat.pos, frame->oldmat.pos);
    if (0.0f != dpos.x || 0.0f != dpos.y || 0.0f != dpos.z) {
        reactiveAnimSpeed = xsqrt(xsqr(dpos.x) + xsqr(dpos.y) + xsqr(dpos.z));
        reactiveAnimSpeed /= dt;
        if (reactiveAnimSpeed > 1.0f) {
            reactiveAnimSpeed = 0.7f * ((reactiveAnimSpeed - 1.0f) / 3.0f) + 0.3f;
            if (reactiveAnimSpeed > 1.0f) {
                reactiveAnimSpeed = 1.0f;
            }

            ReactiveAnimationCollision();
        }
    }

    if (reticleTarget) {
        reticleRot += 8.0f * dt;
        if (reticleRot > 2 * M_PI)
            reticleRot -= 2 * M_PI;
        reticleAlpha += 3.0f * dt;
        if (reticleAlpha > 1.0f) {
            reticleAlpha = 1.0f;
        }
    }

    currentIsNearLedgeValid = false;

    Update_MiscDamage(dt);

    VisuallyIdentifyUpdate(dt);

    if (playerInput.pressed.dpadUp && CURPLAYERS.size() > 1 && !zAllGames_PartyActive()) { // ADDED: the party switches
        if (IsSwitchPlayerValid()) {
            S32 count = CURPLAYERS.size();
            for (S32 i = (index + 1) % count; i != index; i = (i + 1) % count) {
                if (!CURPLAYERS[i]->Get_humanPlayer() && AsPlayer(CURPLAYERS[i])) { // ADDED (evilengine, --allgames)
                    zPad* humanPad = TakePad();
                    AsPlayer(CURPLAYERS[i])->MakeHumanPlayer(humanPad, true);
                    MakeAIPlayer();
                    if ((pUICustomHUDManager && pUICustomHUDManager->IsHUDOn())) {
                        if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDSwitchPlayers);
                    }
                    break;
                }
            }

            xSndMgrPlay(brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT ?
                            xSndMgrGetSoundGroup("COMMAND_SWITCH2FROZ_SND_GRP") :
                            xSndMgrGetSoundGroup("COMMAND_SWITCH2MRI_SND_GRP"),
                        0, NULL);
        }
    } else if (globals.enableHelperAI) {
        S32 i;
        zHelperAIState::eHelperAIState state = zHelperAIState::eHelperAIState_Follow;
        if (xTRCPadCount(TRC_PadActive) < 2 && (playerInput.on.dpadLeft || playerInput.on.dpadRight || playerInput.on.dpadDown)) {
            bool okToGuard = false;
            for (i = 0; i < CURPLAYERS.size(); i++) {
                if (AsPlayer(CURPLAYERS[i]) && !AsPlayer(CURPLAYERS[i])->IsHumanControlled()) { // ADDED (evilengine)
                    okToGuard = AsPlayer(CURPLAYERS[i])->helperAI.IsOkToGuard();
                    state = AsPlayer(CURPLAYERS[i])->helperAI.GetCurrentState();
                    if (CURPLAYERS[i]->Get_defeated()) {
                        return;
                    }
                    break;
                }
            }

            if (playerInput.on.dpadLeft) {
                if (playerInput.pressed.dpadLeft) {
                    zOneLinerSystemPlay(this, zOLT_AINatural);
                    xSndMgrPlay(xSndMgrGetSoundGroup("COMMAND_SND"), 0, NULL, NULL, NULL, NULL, &FOLLOW_SND_PITCH);
                }
                state = zHelperAIState::eHelperAIState_Follow;
            } else if (playerInput.on.dpadRight) {
                if (playerInput.pressed.dpadRight) {
                    zOneLinerSystemPlay(this, zOLT_AIFollow);
                    xSndMgrPlay(xSndMgrGetSoundGroup("COMMAND_SND"), 0, NULL, NULL, NULL, NULL, &CLOSEFOLLOW_SND_PITCH);
                }
                state = zHelperAIState::eHelperAIState_CloseFollow;
            } else if (playerInput.on.dpadDown && okToGuard) {
                if (playerInput.pressed.dpadDown) {
                    zOneLinerSystemPlay(this, zOLT_AIGuard);
                    xSndMgrPlay(xSndMgrGetSoundGroup("COMMAND_SND"), 0, NULL, NULL, NULL, NULL, &GUARD_SND_PITCH);
                }
                state = zHelperAIState::eHelperAIState_Guard;
            }

            if (i >= 0 && i < CURPLAYERS.size() && AsPlayer(CURPLAYERS[i])) { // ADDED (evilengine, --allgames)
                AsPlayer(CURPLAYERS[i])->helperAI.SetCurrentState(state);
            }
        }
    }

#if DEBUG || RELEASE
    AnimPhysicsDebugUpdate(dt);
#endif
}

#if DEBUG || RELEASE

#endif

void zPlayer::SetAIController()
{
    if (globals.enableHelperAI) {
        Set_cameraFocus(false);
        helperAI.SetPlayer(this);
        if (globals.enableHUD) {
            if (brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIFollow);
                if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                    if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Follow], eEventInvisible);
                }
            } else {
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROFollow);
                if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                    if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Follow], eEventInvisible);
                }
            }
        }

        playerInput.SetHumanControl(false, pad, &helperAI);
    }
}

void zPlayer::MakeAIPlayer()
{
    Set_humanPlayer(false);
    if (pad) {
        pad->ReleasePad();
        pad = NULL;
    }

    SetAIController();
}

void zPlayer::MakeHumanPlayer(zPad* newPad, bool checkOnScreen)
{
    VisuallyIdentify();

    if (newPad) {
        if (pad) {
            pad->ReleasePad();
        }

        pad = newPad;
    }

    if (globals.enableHUD) {
        if (brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
            if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Portrait], eEventInvisible);
            }
        } else {
            if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Portrait], eEventInvisible);
            }
        }
    }

    Set_humanPlayer(true);

    if (!checkOnScreen || (globals.cam->get_dist_in_front(frame->mat.pos) < GetEndFadeDistance() && in2::zPlayerIsOnScreen(frame->mat.pos))) { // ADDED (evilengine): in2::
        SetHumanController(pad);
    } else {
        Set_attemptTeleport(true);
    }
}

void zPlayer::MakeHumanPlayerPort(S32 port, bool checkOnScreen)
{
    if (pad) {
        pad->ReleasePad();
    }

    pad = zPad::CreatePadAtPort(port, false);
    MakeHumanPlayer(NULL, checkOnScreen);
}

void zPlayer::SetHumanController(zPad* newPad)
{
    pad = newPad;
    if (!Get_defeated()) {
        Set_cameraFocus(true);
    }

    if (globals.enableHelperAI) {
        helperAI.SetPlayer(NULL);
    }

    if (globals.enableHUD) {
        if (brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
            if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Portrait], eEventInvisible);
            }
        } else {
            if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Portrait], eEventInvisible);
            }
        }
    }

    playerInput.SetHumanControl(true, newPad, NULL);
}

bool zPlayer::IsUsingLeftHUD()
{
    S32 left = zConditional_Evaluate((zConditional*)zSceneFindObject(xStrHash("UI HUD MRI LEFT COND")));
    bool first = IsLeadPlayer(this); // ADDED (evilengine): was this == CURPLAYERS[0]
    return first == left;
}

bool zPlayer::IsOkToSwitchPlayers()
{
    U32 animFlags = xEntGetAnimFlags(this);
    return !((animFlags >> 8) & 0x1) && !Get_defeated() && !Get_walkingOn();
}

bool zPlayer::IsSwitchPlayerValid()
{
    if (pUICustomHUDManager && !pUICustomHUDManager->IsHUDOn()) {
        return false;
    }

    S32 count = CURPLAYERS.size();
    bool aiOk = false, humanOk = false;
    for (S32 i = (index + 1) % count; i != index; i = (i + 1) % count) {
        if (Get_humanPlayer() && !CURPLAYERS[i]->Get_humanPlayer()) {
            aiOk = AsPlayer(CURPLAYERS[i]) && AsPlayer(CURPLAYERS[i])->IsOkToSwitchPlayers(); // ADDED (evilengine)
            humanOk = IsOkToSwitchPlayers();
            break;
        }

        if (!Get_humanPlayer() && CURPLAYERS[i]->Get_humanPlayer()) {
            aiOk = IsOkToSwitchPlayers();
            humanOk = AsPlayer(CURPLAYERS[i]) && AsPlayer(CURPLAYERS[i])->IsOkToSwitchPlayers(); // ADDED (evilengine)
            break;
        }
    }

    return aiOk && humanOk;
}

void zPlayer::VisuallyIdentifyUpdate(F32 dt)
{
    if (visuallyIdentifyTimer > 0.0f) {
        visuallyIdentifyTimer -= dt;
        if (!Get_humanPlayer()) {
            visuallyIdentifyTimer = 0.0f;
        }
    }
}

bool zPlayer::IsHumanControlled()
{
    return playerInput.IsHumanControlled();
}

bool zPlayer::IsSinglePlayer()
{
    bool single = true;
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i]->GetPlayerInput().IsHumanControlled() && CURPLAYERS[i]->brain_id != brain_id) { // ADDED (evilengine)
            single = false;
        }
    }

    return single;
}

void zPlayer::VisuallyIdentifyRender()
{
    if (visuallyIdentifyTimer <= 0.0f) {
        return;
    }

    F32 intensity = 1.0f, size = 2.0f;
    F32 elapsed = 3.0f - visuallyIdentifyTimer;
    if (elapsed <= 1.0f) {
        intensity = elapsed;
    } else {
        size = 1.5f * visuallyIdentifyTimer / 2.0f + 0.5f;
        if (visuallyIdentifyTimer < 1.0f) {
            intensity = visuallyIdentifyTimer;
        }
    }

    visuallyIdentifyDecal.RenderOnJSPOrEnts((xMat4x3*)model->Mat, intensity, size);
}

void zPlayer::VisuallyIdentify()
{
    visuallyIdentifyTimer = 3.0f;
}

void zPlayer::Portaling(U32 portal)
{
    helperAI.Portaling(portal);
}

void zPlayer::Render_Reticle(xEnt*)
{
}

xAnimTable* zPlayer::CreateAnimTable()
{
    xAnimTable* table = xAnimTableNew("Player", 3);

    AddStates(table);
    AddTransitions(table);

    return table;
}

#if DEBUG || RELEASE
// ADDED (evilengine, --allgames): BUTTON_NAMES and BUTTON_DEFINITIONS are Ratatouille's zPlayer's (inherited)
#endif

S32 zPlayer::GetCollisionSpheres(const xSphere** sphereArray)
{
    xASSERT_L(2669, numExtraSpheres >= 0 || numExtraSpheres <= MAX_EXTRA_SPHERES);

    sphereArray[0] = &bound.sph;
    for (S32 i = 0; i < numExtraSpheres; i++) {
        sphereArray[i + 1] = &extraSpheres[i];
    }

    return numExtraSpheres + 1;
}

#if DEBUG
static xClumpCollBSPTriangle* debug_tris[20];
static S32 debug_tris_count;
static xVec3 lines[20][2];
static S32 lines_count;

static void ClearTri(); // UNUSED
static void AddLine(const xVec3& p0, const xVec3& p1); // UNUSED
static void AddTri(xClumpCollBSPTriangle* tri); // UNUSED

static bool ComputeSurface(xPlane& surface, const xVec3& pt0, const xVec3& pt1, const xVec3& pt2)
{
    xVec3 edge0, edge1;

    xVec3Sub(edge0, pt1, pt0);
    xVec3Sub(edge1, pt2, pt1);

    xVec3Cross(surface.norm, edge1, edge0);

    if (0.0f == normalize(surface.norm)) {
        return false;
    }

    surface.Init(pt0);

    return true;
}

static void RenderDebugTris()
{
    for (S32 i = 0; i < debug_tris_count; i++) {
        xClumpCollBSPTriangle* triangle = debug_tris[i];

        xVec3 p0, p1, p2;
        if (triangle->flags & 0x2) {
            p0 = *(xVec3*)&triangle->v.p[0];
            p1 = *(xVec3*)&triangle->v.p[1];
            p2 = *(xVec3*)&triangle->v.p[2];
        } else {
            p0 = *(xVec3*)&triangle->v.p[0];
            p1 = *(xVec3*)&triangle->v.p[2];
            p2 = *(xVec3*)&triangle->v.p[1];
        }

        xPlane surface;
        if (!ComputeSurface(surface, p0, p1, p2)) {
            return;
        }

        p0.AddScale(surface.norm, 0.01f);
        p1.AddScale(surface.norm, 0.01f);
        p2.AddScale(surface.norm, 0.01f);

        xDrawLine(&p0, &p1);
        xDrawLine(&p1, &p2);
        xDrawLine(&p2, &p0);
    }

    for (S32 j = 0; j < lines_count; j++) {
        xDrawLine(&lines[j][0], &lines[j][1]);
    }
}
#endif

void zPlayer::HandleCollision(xScene* sc, F32 dt, F32 settleRate)
{
    xFIX_NAN_VEC3_L(2809, frame->dpos);

    Collide(sc, dt, settleRate, HUGE, 0.9f);

    xVec3 newPos;
    xVec3Add(&newPos, &frame->mat.pos, &frame->dpos);

    currentMeshPos.UpdatePositionAutoY(newPos, ePlayerJumpVolume);
    if (currentMeshPos.Valid() == true) {
        Set_onMesh(true);
        validMeshPos = currentMeshPos;

        if (currentMeshPos.GetMesh() != meshCircle.mesh) {
            if (meshCircle.mesh) {
                meshCircle.mesh->RemoveCircle(&meshCircle);
            }
            currentMeshPos.GetMesh()->AddCircle(&meshCircle);
        }

        if (meshCircle.mesh) {
            meshCircle.SetPosition(newPos);
        }
        meshCircle.SetRadius(bound.sph.r);
    } else {
        Set_onMesh(false);
        if (meshCircle.mesh) {
            meshCircle.mesh->RemoveCircle(&meshCircle);
        }
    }
}

void zPlayer::Collide(xScene*, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold)
{
    if (!CollisionOn()) {
        Clear_floor_collision();
        return;
    }

    U32 animUserFlag = xEntGetAnimFlags(this);
    if (IsCheating())
        return;

    collisionFlags = 0;
    floor_distance = 0.0f;
    bool last_floor_collision = Get_floor_collision();
    Clear_floor_collision();
    floor_entity = NULL;
    floor_jsp = NULL;
    floor_bspTriangle = NULL;
    floor_oid = 0;
    floor_surface = &zSurfaceGetDefault();

    xSphere* player_spheres[6];
    S32 numCollisionSpheres = GetCollisionSpheres((const xSphere**)player_spheres);

    xVec3 initial_disp = { 0.0f, 0.0f, 0.0f };
    SweptSphereCollide((const xSphere**)player_spheres, numCollisionSpheres, initial_disp, frame->setDpos());

    if (!CollisionOn()) {
        return;
    }

#if DEBUG
    RenderDebugTris();
#endif

    xVec3 depenetration;
    ComputeDepenetration((const xSphere**)player_spheres, numCollisionSpheres, frame->getDpos(), depenetration);

    AdjustDepenetration(depenetration, dt);

    xFIX_NAN_VEC3_L(2874, frame->dpos);

#if DEBUG
    static bool debug_apply_depen = true;
    if (debug_apply_depen == true)
#endif
    {
        xVec3Add(frame->setDpos(), depenetration);
    }

    xFIX_NAN_VEC3_L(2885, frame->dpos);

    if (!CollisionOn()) {
        return;
    }

    CollideSettle(last_floor_collision, dt, settle_rate, max_settle_amount, ground_threshold);

    if (Get_floor_collision()) {
        floor_collision_timer = 0.05f;
        if (GetJump() && GetJump()->State()) {
            SetJump(NULL);
        }
    } else {
        floor_normal.assign(0.0f, 1.0f, 0.0f);
    }
}

void zPlayer::CollideSettle(bool on_ground_last_frame, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold)
{
    xVec3 start, end;

    start.Add(bound.sph.center, frame->getDpos());
    end.AddScale(start, frame->mat.up, -settle_rate * dt);

    xSweptSphere sws(start, end, bound.sph.r, 0);

    U32 collide_flags;
    if (!FindShortestCollision(sws, collide_flags, 0, false)) {
        return;
    }

    xSweptSphereGetResults(&sws);
    xASSERT_L(2944, sws.curdist >= 0.0f);
    if (sws.curdist < 0.0f) sws.curdist = 0.0f;

    if (sws.curdist < 0.001f && sws.worldNormal.y < 0.8f) {
        F32 radius_shrink = 0.5f * bound.sph.r;

        xVec3 small_start = start;
        small_start.y -= radius_shrink;
        xVec3 small_end = small_start;
        small_end.y -= 0.01f;
        xSweptSphere small_sws(small_start, small_end, bound.sph.r - radius_shrink, 0);

        U32 small_collide_flags;
        if (FindShortestCollision(small_sws, small_collide_flags, 0, false) == true) {
            xSweptSphereGetResults(&small_sws);

            sws.optr = small_sws.optr;
            sws.oid = small_sws.oid;
            sws.jsp = small_sws.jsp;
            sws.mptr = small_sws.mptr;
            sws.bspTriangle = small_sws.bspTriangle;
            sws.worldNormal = small_sws.worldNormal;
            sws.worldContact = small_sws.worldContact;
            collide_flags = small_collide_flags;
        }
    }

    if (!on_ground_last_frame && sws.curdist < 0.001f) {
        if (Get_collision_underneath()) {
            collision_underneath_time += dt;

            F32 delta_height = start.y - collision_underneath_height;
            collision_underneath_height = start.y;
            F32 down_vel = delta_height / dt;

            if (collision_underneath_time > 0.7f && down_vel >= 0.0f && down_vel < 0.1f) {
                Set_floor_collision();
                Clear_floor_interior();
                floor_entity = (xEnt*)sws.optr;
                if (floor_entity && (floor_entity->baseType == eBaseTypeNPC || floor_entity->baseType == eBaseTypePlayer)) {
                    Set_floor_is_npc();
                } else {
                    Clear_floor_is_npc();
                }

                floor_oid = sws.oid;
                floor_surface = zSurfaceGetSurface(&sws);
                floor_jsp = sws.jsp;
                floor_bspTriangle = sws.bspTriangle;
                floor_normal = sws.worldNormal;
                floor_pos = sws.worldContact;

                floor_distance = 0.0f;
            }
        } else {
            Set_collision_underneath();
            collision_underneath_height = start.y;
            collision_underneath_time = 0.0f;
        }
    } else {
        Clear_collision_underneath();
    }

    if ((on_ground_last_frame == true || sws.curdist < 0.001f) && StayOnGround() &&
        (IsSwimming() == true || sws.worldNormal.dot(frame->mat.up) > ground_threshold) && (collide_flags & 0xd)) {
        F32 settle_amount = MIN(sws.curdist, max_settle_amount);
        frame->setDpos().AddScale(frame->mat.up, -settle_amount);
        floor_distance = sws.curdist - settle_amount;
        Set_floor_collision();
        if (sws.type == exCOLLIDESPHEREHITTYPE_INTERIOR) {
            Set_floor_interior();
        } else {
            Clear_floor_interior();
        }

        floor_entity = (xEnt*)sws.optr;
        if (floor_entity && (floor_entity->baseType == eBaseTypeNPC || floor_entity->baseType == eBaseTypePlayer)) {
            Set_floor_is_npc();
        } else {
            Clear_floor_is_npc();
        }

        floor_oid = sws.oid;
        floor_surface = zSurfaceGetSurface(&sws);
        floor_jsp = sws.jsp;
        floor_bspTriangle = sws.bspTriangle;
        floor_normal = sws.worldNormal;
        floor_pos = sws.worldContact;
    }
}

bool zPlayer::StayOnGround()
{
    return !GetJump() && !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY);
}

void zPlayer::ComputeDepenetration(const xSphere** spheres, S32 num_spheres, const xVec3 initial_disp, xVec3& dpos)
{
    xVec3Init(dpos, 0.0f, 0.0f, 0.0f);

    S32 depth;
    xVec3 valid_dpen = { 0.0f, 0.0f, 0.0f };
    U32 done_env_depen[5];
    void* done_obj_depen[5];

    for (depth = 0; depth < 5; depth++) {
        collis->idx = 0;
        collis->env_sidx = collis->env_eidx = 0;
        collis->npc_sidx = collis->npc_eidx = 0;
        collis->dyn_sidx = collis->dyn_eidx = 0;
        collis->stat_sidx = collis->stat_eidx = 0;

        FindStaticCollisions(spheres, num_spheres, initial_disp, valid_dpen);

        if (num_spheres > 0 && Get_navMeshCollision()) {
            zMeshPosition position(currentMeshPos);
            currentMeshPos.UpdatePositionAutoY(spheres[0]->center, ePlayerJumpVolume);
            zMeshCollisionFindEdgePenetrations(position, spheres[0]->r, collis);
        }

        if (collis->idx == 0) {
            break;
        }

        bool tried_depenetrating = false;
        for (S32 i = 0; i < collis->idx; i++) {
            bool already_tried = false;
            for (S32 j = 0; j < depth; j++) {
                if (collis->colls[i].oid == done_env_depen[j] && done_obj_depen[j] == collis->colls[i].optr) {
                    already_tried = true;
                    break;
                }
            }

            if (already_tried == true) {
                continue;
            }

            done_env_depen[depth] = collis->colls[i].oid;
            done_obj_depen[depth] = collis->colls[i].optr;
            tried_depenetrating = true;

            xVec3 sphere_offset;
            xVec3Add(sphere_offset, initial_disp, valid_dpen);

            xVec3 new_depen = collis->colls[i].depen;
            xFIX_NAN_VEC3_L(3278, new_depen);
            SweptSphereCollide(spheres, num_spheres, sphere_offset, new_depen);
            xFIX_NAN_VEC3_L(3280, new_depen);

            xVec3Add(valid_dpen, new_depen);
            break;
        }

        if (!tried_depenetrating) {
            break;
        }
    }

    dpos = valid_dpen;
    xFIX_NAN_VEC3_L(3303, dpos);
}

static inline void UpdateSWSCollision(xSweptSphere& sws, U32 whichFlag, U32& collisionFlags, F32& last_hit_dist)
{
    xASSERT_ONCE_L(3308, sws.curdist >= 0.f);
    if (sws.curdist < 0.0f) sws.curdist = 0.0f;

    if (sws.curdist < last_hit_dist) {
        collisionFlags = whichFlag;
        last_hit_dist = sws.curdist;
    } else {
        collisionFlags |= whichFlag;
    }
}

bool zPlayer::FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby, bool meshCollide)
{
    bool hit = false;
    F32 last_hit_dist = sws.curdist;
    collisionFlags = 0;

    U8 collType = (Get_navMeshCollision() ? k_XENT_COLLTYPE_INHIBIT : 0) | k_XENT_COLLTYPE_PC;
    if (last_hit_dist > EPSILON && xSweptSphereToStatDyn(&sws, xglobals->sceneCur, this, collType, penby)) {
        hit = true;
        UpdateSWSCollision(sws, 0x4, collisionFlags, last_hit_dist);
    }

    if (last_hit_dist > EPSILON && xSweptSphereToEnv(&sws, xglobals->sceneCur->env)) {
        if (DRAW_JSP_POLY) {
            xDrawSetColor(g_WHITE);
            xDrawLine((xVec3*)&sws.bspTriangle->v.p[0], (xVec3*)&sws.bspTriangle->v.p[1]);
            xDrawLine((xVec3*)&sws.bspTriangle->v.p[1], (xVec3*)&sws.bspTriangle->v.p[2]);
            xDrawLine((xVec3*)&sws.bspTriangle->v.p[2], (xVec3*)&sws.bspTriangle->v.p[0]);
        }

        hit = true;
        UpdateSWSCollision(sws, 0x1, collisionFlags, last_hit_dist);
    }

    if (last_hit_dist > EPSILON && !Get_noStandFloorEnts() &&
        xSweptSphereToNPC(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
        hit = true;
        UpdateSWSCollision(sws, 0x2, collisionFlags, last_hit_dist);
    }

    if (last_hit_dist > EPSILON && !Get_noStandFloorEnts() &&
        xSweptSphereToPlayer(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
        hit = true;
        UpdateSWSCollision(sws, 0x20, collisionFlags, last_hit_dist);
    }

    if (meshCollide == true && last_hit_dist > EPSILON && Get_navMeshCollision() &&
        currentMeshPos.Valid() == true) {
        zSweptCircle circle;
        circle.Prepare(sws.start, sws.radius, sws.dir, sws.curdist);
        if (circle.curDist > EPSILON && zMeshCollisionSweptCircleToMesh(circle, currentMeshPos) == true) {
            circle.GetResults();
            hit = true;
            sws.curdist *= circle.curDist / circle.dist;
            sws.worldNormal.assign(circle.hitNormal.x, 0.0f, circle.hitNormal.y);
            sws.worldContact.x = circle.contactPoint.x;
            sws.worldContact.z = circle.contactPoint.y;
            sws.worldContact.y = sws.start.y + sws.dir.y * sws.curdist;
            sws.oid = circle.hitEdge;
            UpdateSWSCollision(sws, 0x40, collisionFlags, last_hit_dist);
        }
    }

    if (GetCameraFocus() && IsControlOn()) {
        if (last_hit_dist > EPSILON && !IsInteractioning() && zPlayerConstrainer::SweptSphereToCameraFarWall(sws)) {
            hit = true;
            UpdateSWSCollision(sws, 0x80, collisionFlags, last_hit_dist);
        }

        if (last_hit_dist > EPSILON && zPlayerConstrainer::SweptSphereToCameraNearWall(sws)) {
            hit = true;
            UpdateSWSCollision(sws, 0x100, collisionFlags, last_hit_dist);
        }

        if (last_hit_dist > EPSILON && zPlayerConstrainer::SweptSphereToCameraSideWalls(sws)) {
            hit = true;
            UpdateSWSCollision(sws, 0x200, collisionFlags, last_hit_dist);
        }
    }

    return hit;
}

bool zPlayer::FindShortestCollision(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, const xVec3& dir,
                                    F32 dist, SphereCollisionResults& results)
{
    results.tested_dir = dir;
    results.collisionFlags = 0;

    if (dist < 1e-6f) {
        return false;
    }

    for (S32 i = 0; i < num_spheres; i++) {
        xVec3 start;
        xVec3Add(start, spheres[i]->center, initial_disp);

        xSweptSphere best_sws;
        xSweptSpherePrepare(best_sws, start, dir, dist, spheres[i]->r, 0);

        U32 collisionFlags;
        S32 penby = (Get_navMeshCollision() ? k_XENT_COLLTYPE_INHIBIT : 0) | k_XENT_COLLTYPE_PC;
        if (!FindShortestCollision(best_sws, collisionFlags, penby, i == 0)) {
            continue;
        }

        results.sphereIndex = i;
        results.collidingSphereRadius = spheres[i]->r;
        dist = best_sws.curdist;

        for (i++; i < num_spheres && dist > 1e-6f; i++) {
            xVec3Add(start, spheres[i]->center, initial_disp);

            xSweptSphere new_sws;
            xSweptSpherePrepare(new_sws, start, dir, dist, spheres[i]->r, 0);

            U32 new_collisionFlags;
            if (!FindShortestCollision(new_sws, new_collisionFlags, k_XENT_COLLTYPE_PC, false)) {
                continue;
            }

            xMemoryCopyUpA32(&best_sws, &new_sws, sizeof(xSweptSphere));

            if (new_sws.curdist < dist) {
                collisionFlags = new_collisionFlags;
                results.sphereIndex = i;
            } else {
                xASSERT_L(3479, new_sws.dist == best_sws.curdist);
                collisionFlags |= new_collisionFlags;
            }

            dist = new_sws.curdist;
        }

        results.collisionFlags = collisionFlags;
        results.dist = dist;
        results.jsp = best_sws.jsp;
        results.bspTriangle = best_sws.bspTriangle;
        results.hitTriangleType = best_sws.type;
        results.triPlane = best_sws.tri_plane;
        results.collidingSphereRadius = spheres[results.sphereIndex]->r;

        xSweptSphereGetResults(&best_sws);
        results.contact = best_sws.worldContact;
        results.normal = best_sws.worldNormal;
        results.oid = best_sws.oid;
        results.optr = best_sws.optr;
        results.mptr = best_sws.mptr;

        return true;
    }

    return false;
}

void zPlayer::SweptSphereCollideCheckFloor(SphereCollisionResults& scene_collide)
{
    if (scene_collide.sphereIndex == 0 && scene_collide.normal.y > 0.7f) {
        floorNorm = scene_collide.normal;
        Set_floor_collision();
        floor_jsp = scene_collide.jsp;
        floor_bspTriangle = scene_collide.bspTriangle;

        if (scene_collide.hitTriangleType == exCOLLIDESPHEREHITTYPE_INTERIOR) {
            Set_floor_interior();
        } else {
            Clear_floor_interior();
        }

        floor_entity = (xEnt*)scene_collide.optr;
        if (floor_entity && (floor_entity->baseType == eBaseTypeNPC || floor_entity->baseType == eBaseTypePlayer)) {
            Set_floor_is_npc();
        } else {
            Clear_floor_is_npc();
        }

        floor_oid = scene_collide.oid;
        floor_surface = zSurfaceGetSurface(scene_collide.oid, scene_collide.optr, scene_collide.mptr);
        floor_normal = scene_collide.normal;

        floor_pos = scene_collide.contact;
    }
}

namespace
{
    inline bool combine_two_normals(const xVec3& n1, const xVec3& n2, const xVec3& orig, xVec3& result)
    {
        xVec3 cross;
        cross.cross(n1, n2);

        if (0.0f == normalize(cross)) {
            xVec3Init(result, 0.0f, 0.0f, 0.0f);
            return false;
        }

        xVec3SMul(result, cross, cross.dot(orig));
        return true;
    }

    inline bool CheckNaiveResponseWorks(S32 stuck_collisions, SphereCollisionResults* scene_collide, S32 depth, const xVec3& naive_response)
    {
        for (S32 i = 1; i < stuck_collisions; i++) {
            if (naive_response.dot(scene_collide[depth - i].normal) < 0.0f) {
                return false;
            }
        }

        return true;
    }

    inline bool CheckCombinationResponseWorks(S32 stuck_collisions, SphereCollisionResults* scene_collide, S32 depth, S32 partner_offset, const xVec3& combined_response)
    {
        S32 i;
        for (i = 1; i < partner_offset; i++) {
            if (combined_response.dot(scene_collide[depth - i].normal) < 0.0f) {
                return false;
            }
        }

        for (i = partner_offset + 1; i < stuck_collisions; i++) {
            if (combined_response.dot(scene_collide[depth - i].normal) < 0.0f) {
                return false;
            }
        }

        return true;
    }
}

bool zPlayer::CollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos)
{
    if (scene_collide.collisionFlags & 0x80) {
        zPlayerConstrainer::FarWallCollisionResponse(current_dir, scene_collide, response_dpos);
    } else {
        response_dpos.AddScale(scene_collide.normal, -response_dpos.dot(scene_collide.normal));
    }

    return true;
}

S32 zPlayer::IShouldMoveAwayFrom(zPlayer* other)
{
    if (!other) {
        return FALSE; // ADDED (evilengine, --allgames): one of Ratatouille's players
    }
    S32 idle = IsIdle();
    S32 defeated = Get_defeated();
    S32 otherFalling = other->IsFalling();
    S32 otherCollided = other->collis->idx;
    S32 otherIdle = other->IsIdle();

    if (((idle || defeated) && otherFalling && otherCollided) || (idle && otherIdle)) {
        return TRUE;
    }

    return FALSE;
}

namespace
{
    class depenetrate_callback
    {
        const xSphere* sphere;
        xCollis* coll;
        U8& index;
        U8& start_index;
        U8& end_index;
        bool check_inhibit;

    public:
        depenetrate_callback(const xSphere& sphere, xCollis* coll, U8& index, U8& start_index, U8& end_index, bool check_inhibit)
            : sphere(&sphere), coll(coll), index(index), start_index(start_index), end_index(end_index), check_inhibit(check_inhibit) {}

        bool operator()(xEnt& ent)
        {
            if (index >= k_XENT_MAX_COLL) {
                return false;
            }

            if (ent.baseType == eBaseTypePlayer) {
                return true;
            }

            if (!(ent.chkby & ent.penby & k_XENT_COLLTYPE_PC) &&
                (!check_inhibit || !(ent.chkby & ent.penby & k_XENT_COLLTYPE_INHIBIT))) {
                return true;
            }

            coll[index].flags = k_HIT_CALC_ALL;
            xSphereHitsBound(sphere, &ent.bound, &coll[index]);
            if (!(coll[index].flags & k_HIT_IT)) {
                return true;
            }

            if (ent.collLev == k_XENT_COLLLEV_MODEL) {
                coll[index].flags = k_HIT_CALC_ALL;

                xModelInstance* collmod = ent.collModel ? ent.collModel : ent.model;
                if (xModelIsPreinstanced(collmod)) {
                    xASSERT_DESIGN_L(3952, !xModelIsPreinstanced(collmod), "xSweptSphereToEnt: Entity is using pre-instanced model: %s", xSTAssetNameOrID(ent.id));
                    return false;
                }

                xSphereHitsModel(sphere, collmod, &coll[index]);
                if (!(coll[index].flags & k_HIT_IT)) {
                    return true;
                }
            }

            if (start_index == end_index) {
                start_index = index;
                end_index = index + 1;
            } else if (end_index == index) {
                end_index++;
            }

            index++;

            return true;
        }
    };
} // namespace

void zPlayer::FindStaticCollisions(const xSphere** spheres, S32 numSpheres, const xVec3& initialDisplacement, const xVec3& validDepenetration)
{
    S32 curSphere;
    U8 ncolls = 0;
    S32 i;

    xCollis* coll = &collis->colls[collis->idx];
    coll->flags = k_HIT_CALC_ALL;
    collis->env_sidx = collis->idx;

    for (curSphere = 0; curSphere < numSpheres; curSphere++) {
        xSphere envSphere;
        xVec3Add(envSphere.center, spheres[curSphere]->center, initialDisplacement);
        xVec3Add(envSphere.center, validDepenetration);
        envSphere.r = spheres[curSphere]->r;

        xEntCollis collisionRecords;
        collisionRecords = *collis;

        ncolls = xSphereHitsEnv3(&envSphere, xglobals->sceneCur->env, collisionRecords.colls, k_XENT_MAX_COLL - collis->idx, M_PI_4);

        for (i = 0; i < ncolls; i++) {
            collis->colls[collis->idx + i] = collisionRecords.colls[i];
        }
        collis->idx = collis->idx + ncolls;

        xASSERT_FMT_L(4038, collis->idx <= k_XENT_MAX_COLL, "The collision index is off, which could potentially cause a bad array access. Please fix this immediately!");
    }

    collis->env_eidx = collis->idx;

    for (curSphere = 0; curSphere < numSpheres; curSphere++) {
        xSphere staticObjSphere;
        xVec3Add(staticObjSphere.center, spheres[curSphere]->center, initialDisplacement);
        xVec3Add(staticObjSphere.center, validDepenetration);
        staticObjSphere.r = spheres[curSphere]->r;

        xBound tempBound;
        memset(&tempBound, 0, sizeof(xBound));
        tempBound.type = k_XBOUNDTYPE_SPHERE;
        xQuickCullForSphere(&tempBound.qcd, &staticObjSphere);
        tempBound.sph.center = staticObjSphere.center;
        tempBound.sph.r = staticObjSphere.r;

        depenetrate_callback static_callback(staticObjSphere, collis->colls, collis->idx, collis->stat_sidx, collis->stat_eidx, Get_navMeshCollision());

        xGridCheckBound(colls_grid, tempBound, tempBound.qcd, static_callback);
        xGridCheckBound(colls_oso_grid, tempBound, tempBound.qcd, static_callback);
        xASSERT_FMT_L(4067, collis->idx <= k_XENT_MAX_COLL, "The collision index is off, which could potentially cause a bad array access. Please fix this immediately!");
    }

    if (!IsPunching() && !IsInteractioning()) {
    for (curSphere = 0; curSphere < numSpheres; curSphere++) {
        xSphere npcObjSphere;
        xVec3Add(npcObjSphere.center, spheres[curSphere]->center, initialDisplacement);
        xVec3Add(npcObjSphere.center, validDepenetration);
        npcObjSphere.r = spheres[curSphere]->r;

        xBound tempBound;
        memset(&tempBound, 0, sizeof(xBound));
        tempBound.type = k_XBOUNDTYPE_SPHERE;
        xQuickCullForSphere(&tempBound.qcd, &npcObjSphere);
        tempBound.sph.center = npcObjSphere.center;
        tempBound.sph.r = npcObjSphere.r;

        depenetrate_callback npc_callback(npcObjSphere, collis->colls, collis->idx, collis->npc_sidx, collis->npc_eidx, false);

        xGridCheckBound(npcs_grid, tempBound, tempBound.qcd, npc_callback);
        xASSERT_FMT_L(4089, collis->idx <= k_XENT_MAX_COLL, "The collision index is off, which could potentially cause a bad array access. Please fix this immediately!");
    }
    }

    if (IsInteractioning()) {
        return;
    }

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i] == this || !IShouldMoveAwayFrom(AsPlayer(CURPLAYERS[i]))) { // ADDED (evilengine): AsPlayer
            continue;
        }

        xSphere* extraSpheres[MAX_EXTRA_SPHERES];
        S32 numOtherPlayerSpheres = CURPLAYERS[i]->GetCollisionSpheres((const xSphere**)extraSpheres);

        for (curSphere = 0; curSphere < numSpheres; curSphere++) {
            xSphere sphere;
            xVec3Add(sphere.center, spheres[curSphere]->center, initialDisplacement);
            xVec3Add(sphere.center, validDepenetration);
            sphere.r = spheres[curSphere]->r;
            if (IShouldMoveAwayFrom(AsPlayer(CURPLAYERS[i]))) { // ADDED (evilengine, --allgames): AsPlayer
                sphere.r *= 1.7f;
            }

            for (S32 j = 0; j < numOtherPlayerSpheres && collis->idx < k_XENT_MAX_COLL; j++) {
                collis->colls[collis->idx].flags = k_HIT_CALC_ALL;
                xSphereHitsSphere(&sphere, extraSpheres[j], &collis->colls[collis->idx]);
                if (collis->colls[collis->idx].flags & k_HIT_IT)
                    collis->idx++;
            }

            xASSERT_FMT_L(4125, collis->idx <= k_XENT_MAX_COLL, "The collision index is off, which could potentially cause a bad array access. Please fix this immediately!");
        }
    }
}

void zPlayer::mblur_update(F32)
{

    if (mblur->blur.active()) {
        if (!mblur->blur.visible()) {
            mblur->blur.deactivate();
            return;
        }

        xVec3 center;
        mblur_get_center(center);

        if (lorezModel && model != lorezModel) {
            lorezModel->animBound = model->animBound;
            lorezModel->combinedAnimBound = model->combinedAnimBound;
        }

        mblur->blur.move(center);
    }
}

void zPlayer::EnemyKilled(zNPC::zNPCCommon* npc)
{
    S32 deathType = -1;

    playStats.enemiesDefeated++;

    switch (npc->GetNPCType()) {
    case eNPCType_Humanoid:
    case eNPCType_Driller:
    case eNPCType_Shooter:
    case eNPCType_Bomber:
    case eNPCType_RobotTank:
    case eNPCType_Enforcer:
        deathType = ((zNPC::npc_death*)npc->manager.getDeathBehavior())->GetDeathType();
        break;
    }

    switch (deathType) {
    case 4:
        return;
    default:
    if (enemyKilledComboTimer > 0.0f) {
        enemyKilledCombo++;
    } else {
        enemyKilledCombo = 1;
    }

    enemyKilledComboTimer = 2.0f;

        break;
    }
}

bool zPlayer::JumpCheck() const
{
    if (currentJump) {
        return currentJump->JumpCheck();
    }

    return playerInput.pressed.jump;
}

#if RAT || DEBUG || RELEASE

#endif

// ADDED (evilengine, --allgames): Ratatouille's walkingOn bit (17; Rise of the Underminer's is 18)
void zPlayer::Set_walkingOn(bool bSet)
{
    if (bSet) {
        zPlayerFlags |= (1 << 17);
        helperAI.WalkOnScreen(&playerInput);
    } else {
        zPlayerFlags &= ~(1 << 17);
    }
}

// UNUSED: needed to match (speculative code)
void zJump::InitBlur()
{
    char buffer[112];

    sprintf(buffer, "%sJumpBlurLife", name);
    player->GetParameter(buffer, &blurLife, 0.0f);
    sprintf(buffer, "%sJumpBlurAlpha", name);
    player->GetParameter(buffer, &blurAlpha, 0.0f);
    sprintf(buffer, "%sJumpBlurFadeInTime", name);
    player->GetParameter(buffer, &blurFadeInTime, 0.0f);
    sprintf(buffer, "%sJumpBlurFadeOutTime", name);
    player->GetParameter(buffer, &blurFadeOutTime, 0.0f);
}

void zJump::StartBlur()
{
    if (blurLife <= 0.0f || blurAlpha <= 0.0f) {
        return;
    }

    if (player->mblur_active() || player->mblur_activate(0.0f, 0.0f)) {
        player->mblur_set_lifetime(blurLife, blurFadeInTime);
        player->mblur_set_alpha(blurAlpha, blurFadeInTime);
    }
}

void zJump::StopBlur()
{
    if (player->mblur_active()) {
        player->mblur_set_lifetime(0.0f, blurFadeOutTime);
        player->mblur_set_alpha(0.0f, blurFadeOutTime);
    }
}

bool zJump::GetCameraTrack() const
{
    return camera_track;
}

void zPlayerJump::Init(zPlayer* p, const char* n)
{
    char buffer[112];

    name = n;
    player = p;

    sprintf(buffer, "%sJumpHeight", name);
    player->GetParameter(buffer, &height, 4.0f);
    sprintf(buffer, "%sJumpTimeToApex", name);
    player->GetParameter(buffer, &time_to_apex, 0.25f);
    sprintf(buffer, "%sJumpNeedButton", name);
    player->GetParameter(buffer, &need_button, true);
    sprintf(buffer, "%sJumpFallStartTime", name);
    player->GetParameter(buffer, &fall_start_time, 0.35f);
    sprintf(buffer, "%sJumpFallGravity", name);
    player->GetParameter(buffer, &fall_gravity, 70.0f);
    sprintf(buffer, "%sJumpFallGravityBlendTime", name);
    player->GetParameter(buffer, &fall_gravity_blend_time, 0.4f);
    sprintf(buffer, "%sJumpFallGravityFinal", name);
    player->GetParameter(buffer, &fall_gravity_final, 10.0f);
    sprintf(buffer, "%sJumpAccelUpTime", name);
    player->GetParameter(buffer, &accelerate_up_time, 0.1f);
    sprintf(buffer, "%sJumpAccelSlowTime", name);
    player->GetParameter(buffer, &slow_time, 0.1f);
    sprintf(buffer, "%sJumpMinimumTime", name);
    player->GetParameter(buffer, &minimum_time, 0.0f);
    sprintf(buffer, "%sJumpCameraTrack", name);
    player->GetParameter(buffer, &camera_track, false);
}

void zPlayerJump::Update(F32 dt)
{
    time += dt;
    last_y = y;

    if (State() == 3 || State() == 2) {
        if (time > time_to_apex + fall_gravity_blend_time) {
            gravity_velocity.y -= dt * fall_gravity_final;
        } else {
            F32 gravity = (time - time_to_apex) * ((fall_gravity_final - fall_gravity) / fall_gravity_blend_time) + fall_gravity;
            gravity_velocity.y -= dt * gravity;
        }

        gravity_velocity.y = MAX(-19.0f, gravity_velocity.y);

        player->frame->setDpos().AddScale(gravity_velocity, dt);
        player->frame->mode |= k_XENT_SET_DPOS;
    } else {
        bool can_stop = time >= minimum_time && need_button;
        bool stop = false;

        if ((can_stop && !player->GetPlayerInput().on.jump && time < time_to_apex) || stop_button) {
            stop_button = false;
            stop = true;
        }

        F32 speed = height / (time_to_apex - 0.5f * (accelerate_up_time + slow_time));

        if (time < accelerate_up_time && time > 0.0f) {
            velocity = time * (speed / accelerate_up_time);
        } else if (time > time_to_apex - slow_time) {
            velocity = speed - (speed / slow_time) * (slow_time + (time - time_to_apex));
        } else if (time > 0.0f) {
            velocity = speed;
        } else {
            velocity = 0.0f;
        }

        y += velocity * dt;

        if (player->frame->mode & k_XENT_SET_DPOS) {
            player->frame->setDpos().AddScale(direction, y - last_y);
        } else {
            player->frame->setDpos().Scale(direction, y - last_y);
            player->frame->mode |= k_XENT_SET_DPOS;
        }

        player->frame->vel.y = 0.0f;
        player->frame->mode |= k_XENT_SET_VEL;

        if (stop) {
            F32 stop_time = 0.0001f + time_to_apex - slow_time;
            time = MAX(time, stop_time);
        }
    }
}

S32 zPlayerJump::State()
{
    if (time < time_to_apex) {
        return 0;
    }

    if (time < time_to_apex) {
        return 1;
    }

    if (time < time_to_apex + fall_start_time) {
        return 2;
    }

    return 3;
}

bool zPlayerJump::JumpCheck() const
{
    return player->GetPlayerInput().pressed.jump;
}

void zPlayerJump::Begin()
{
    direction = player->frame->mat.up;
    time = 0.0f;
    y = 0.0f;
    velocity = 0.0f;
    gravity_velocity = 0.0f;
    stop_button = false;
    player->Set_navMeshCollision(false);
}

void zPlayerJump::End()
{
    player->Set_navMeshCollision(true);
}

void zHelperAIJump::Init(zPlayer* p, const char* n)
{
    player = p;
    name = n;
    active = false;
}

void zHelperAIJump::Configure(const xVec3& from, const xVec3& to, F32 g, F32 h)
{
    start = from;
    end = to;
    gravity = g;
    height = h;
    direction.Sub(end, start);
    direction.safe_normalize(player->frame->mat.at);
}

void zHelperAIJump::Begin()
{
    xVec3 delta;
    delta.Sub(end, start);
    xsqrt(xsqr(delta.x) + xsqr(delta.z));

    F32 fall = height;
    if (start.y >= end.y) {
        fall += start.y - end.y;
    } else {
        fall += end.y - start.y;
    }

    apex_time = xsqrt(2.0f * height / gravity);
    velocity = apex_time * gravity;
    total_time = apex_time + xsqrt(2.0f * fall / gravity);
    time = 0.0f;
    angle = xacos(xVec3Dot(&direction, &g_X3));
    TurnToFace(0.0f);
    active = true;
    player->Set_navMeshCollision(false);
}

void zHelperAIJump::End()
{
    player->GetPlayerInput().Clear();
    player->Set_navMeshCollision(true);
}

void zHelperAIJump::TurnToFace(F32 dt)
{
    F32 curAngle = xClampAngle0_2PI(xatan2(player->frame->mat.at.z, player->frame->mat.at.x));
    F32 diffAngle = xClampAnglePI_PI(angle - curAngle);

    if (diffAngle < -0.001f) {
        F32 max = -5.0f * dt;
        player->frame->drot.angle = -(diffAngle < max ? max : diffAngle);
        player->frame->mode |= k_XENT_SET_DROT;
        turning = true;
    } else if (diffAngle > 0.001f) {
        F32 max = 5.0f * dt;
        player->frame->drot.angle = -(diffAngle > max ? max : diffAngle);
        player->frame->mode |= k_XENT_SET_DROT;
        turning = true;
    } else {
        turning = false;
        player->SetJump(NULL);
    }

    player->GetPlayerInput().pressed.jump = !turning;
}

void zHelperAIJump::Update(F32 dt)
{
    time += dt;

    F32 t = time / total_time;

    if (time > total_time) {
        active = false;
        time = total_time;
        player->SetJump(NULL);
    } else {
        position.Lerp(start, end, t);

        F32 g;
        if (time < apex_time) {
            g = gravity;
        } else {
            g = gravity + (time - (total_time - apex_time)) * (((3.0f + gravity) - gravity) / 0.5f);
        }

        position.y = start.y + (-0.5f * g * time * time + velocity * time);

        if (player->frame->mode & k_XENT_SET_DPOS) {
            player->frame->setDpos().AddSub(position, player->frame->mat.pos);
        } else {
            player->frame->setDpos().AddSub(position, player->frame->mat.pos);
            player->frame->mode |= k_XENT_SET_DPOS;
        }

        player->frame->vel.y = 0.0f;
        player->frame->mode |= k_XENT_SET_VEL;
    }
}

S32 zHelperAIJump::State()
{
    if (active && time < apex_time) {
        return 0;
    }

    if (active && time >= apex_time) {
        return 2;
    }

    if (!active) {
        player->SetJump(NULL);
    }

    return 3;
}

bool zHelperAIJump::JumpCheck() const
{
    return active;
}

zPlayer* AsPlayer(::zPlayer* player)
{
    if (player && (player->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT || player->brain_id == PLAYER_TYPE_FROZONE)) {
        return static_cast<zPlayer*>(player);
    }
    return NULL;
}

zPlayer* GetPartner(const ::zPlayer* player)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zPlayer* other = AsPlayer(CURPLAYERS[i]);
        if (other && other != player) {
            return other;
        }
    }
    return NULL;
}

bool IsLeadPlayer(const ::zPlayer* player)
{
    // ADDED (evilengine): in a party, its leader (the scene's first player until the party starts)
    if (zAllGames_PartyActive()) {
        return zAllGames_IsPartyLeader(player);
    }
    if (zAllGames_PartyWanted()) {
        return player->brain_id == globals.firstPlayerBrainID;
    }
    if (globals.firstPlayerBrainID == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT || globals.firstPlayerBrainID == PLAYER_TYPE_FROZONE) {
        return player->brain_id == globals.firstPlayerBrainID;
    }
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (AsPlayer(CURPLAYERS[i])) {
            return CURPLAYERS[i] == player;
        }
    }
    return false;
}

zPlayer* zPlayer::GetOtherPlayer() const
{
    // ADDED (evilengine): the party's leader when it's one of the layer's players, otherwise the other of the layer's
    // players (was CURPLAYERS[index == 0])
    if (zAllGames_PartyActive()) {
        zPlayer* leader = AsPlayer(zAllGames_PartyLeader());
        if (leader && leader != this) {
            return leader;
        }
    }
    return GetPartner(this);
}

// ADDED (evilengine): the party brings a straggler back to its leader
void zPlayer::AllGamesTeleportTo(const xVec3& pos)
{
    frame->mat.pos = pos;
    xMat4x3Copy(&frame->oldmat, &frame->mat);
    xMat4x3Copy((xMat4x3*)model->Mat, &frame->mat);
    currentMeshPos.FindAnyValidAutoY(pos, ePlayerJumpVolume, false);
    if (currentMeshPos.Valid()) {
        validMeshPos = currentMeshPos;
    }
    helperAI.Reset();
}

} // namespace in2

#endif
