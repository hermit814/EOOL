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
#if RAT
#include "zINPC.h"
#include "zPickup.h"
#else
#include "zUIIncredibles.h"
#endif
#if INCREDIBLES
#include "xJaw.h"
#if !IN_JUL19
#include "xSpacePartitionTree.h"
#endif
#include "xutil.h"
#include "zCamPlayer.h"
#include "zDashPlayer.h"
#include "zHudBossMeter.h"
#include "zHudFamilyMeter.h"
#include "zHudIncredimeter.h"
#if IN_JUL19
#include "zSlideTrack.h"
#endif
#endif
#if ROTU
#include "xTRC.h"
#include "zConditional.h"
#include "zFrozonePlayer.h"
#include "zHudExperiencePointMeter.h"
#include "zHudHealthMeter.h"
#include "zHudSuperMoveVials.h"
#include "zMeshCollision.h"
#include "zMrIncrediblePlayer.h"
#include "zNPCBehavior.h"
#include "zNPCTypes.h"
#include "zOneLinerSystem.h"
#include "zUI.h"
#include "zUICustomHUD.h"
#endif

#include "decomp.h"

#if CRASH_SUPPORT
#include "crash/zGoolCollide.h"
#endif
#if ALLGAMES_SUPPORT
#include "allgames/zAllGames.h" // ADDED (evilengine, --allgames)
#endif
#line 94

#include <stdio.h>
#include <string.h>

#define MAX_COLLISION_DEPTH 8 // GUESSED NAME

#if ROTU
S32 zPlayer::galleryPickupPoints;
#elif INCREDIBLES
TalkData zPlayer::playerTalkData;
#endif

xTWEAKABLE F32 PREDICT_SMOOTH = 0.1f;
xTWEAKABLE F32 TERMINAL_VELOCITY = 19.0f;
xTWEAKABLE F32 PLAYER_SCREEN_RADIUS = 1.0f;
xTWEAKABLE F32 HALF_PLAYER_HEIGHT = 1.0f;

namespace
{
    xTWEAKABLE F32 EXTRA_START_FADE_DIST = 0.0f;
    xTWEAKABLE F32 EXTRA_END_FADE_DIST = 10.0f;
#if RAT
    xTWEAKABLE F32 LEVITATE_RATE = 1.56f;
    xTWEAKABLE F32 SOME_MOVE_CONSTANT = 7.0f;
#endif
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
#if RAT || ROTU
            xTWEAKABLE F32 zbias = 0.0f;
#elif IN_JUL19
            xTWEAKABLE F32 zbias = 500.0f;
#else
            xTWEAKABLE F32 zbias = 50.0f;
#endif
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

#if ROTU
    void BeforeAnimMatricesWrapper(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone)
    {
        ((zPlayer*)play->Object)->BeforeAnimMatrices(play, quat, tran, bone);
    }
#endif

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

#if !ROTU && !IN_JUL19
    void ScaleHeadAnimMatrices(xAnimPlay*, xQuat*, xVec3* tran, S32)
    {
#if RAT
        const S32* bones = CURPLAYERS[0]->GetHeadBones();
#else
        const S32* bones = ZPLAYER->GetHeadBones();
#endif
        if (gCheats.scaleHead && bones) {
            F32 scale = zCheatGetHeadScale();
            for (S32 i = 1; bones[i] != -1; i++) {
                xVec3ScaleC(tran[bones[i]], scale);
            }
        }
    }
#endif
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

#if ROTU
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
        CURPLAYERS[i]->SwitchNavMesh();
        CURPLAYERS[i]->helperAI.SwitchNavMesh(CURPLAYERS[i]->bound.sph.r);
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
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Portrait], eEventInvisible);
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
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Portrait], eEventInvisible);
            }
        }
    }

    playerInput.SetHumanControl(true, pad, NULL);
    Set_cameraFocus(true);
    Set_humanPlayer(true);
}
#endif

struct xEntPlayerAsset
{
    U32 lightKitID;
};

fire_trail::config chronos_effect_config;

void zPlayer::Init(xEntAsset* asset)
{
#if RAT
    zPlayerFlags = 0;

#if ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): in a party, only the scene's first player takes the pad; the others start out
    // following it (zAllGames_PartyStart sorts out the rest)
    if (zAllGames_PartyWanted() && brain_id != globals.firstPlayerBrainID) {
        pad = NULL;
        playerInput.SetHumanControl(false, NULL, NULL);
        Set_cameraFocus(false);
        Set_humanPlayer(false);
    } else {
#endif
#line 328
    pad = zPad::GetUnusedPad(false);
    if (pad)
        playerInput.SetPad(pad);
    Set_cameraFocus(true);
    Set_humanPlayer(true);
#if ALLGAMES_SUPPORT
    }
#endif
#elif ROTU
#line 334
    meshCircle.Reset();
    zPlayerFlags = 0;

    if (globals.enableHelperAI && xTRCPadCountWereActiveTotal() != 2) {
        if (brain_id == globals.firstPlayerBrainID) {
            SetupHumanPlayer(true);
        } else {
            pad = zPad::GetUnusedPad(true);
            helperAI.SetPlayer(this);
            if (globals.enableHUD) {
                if (brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
                    if (!pUICustomHUDManager->IsPlayerHUDInState(eEventUIHUDPlayerMRIFollow)) {
                        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIFollow);
                    }
                } else if (!pUICustomHUDManager->IsPlayerHUDInState(eEventUIHUDPlayerFROFollow)) {
                    zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROFollow);
                }
            }

            playerInput.SetHumanControl(false, pad, &helperAI);
        }

        helperAI.EnableAttackState(globals.enableHelperAIAttack);
    } else {
        SetupHumanPlayer(false);
    }
#endif
#line 361

#if IN_JUL19
    wasRendered = false;
    wasUpdated = false;
#else
    Set_wasRendered(false);
    Set_wasUpdated(false);
    Clear_cutsceneReady();
#endif

    zEntInit(this, asset, 'PLYR');

#if RAT || ROTU
    chkby |= k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
#else
    chkby |= k_XENT_COLLTYPE_DYN;
#endif

#if IN_JUL19
    reflect = false;
    refract = false;

    chronosTimer = 0.0f;
#else
    Set_refract(false);
    Set_reflect(false);

    idleAnimationTimer = 0.0f;
#if INCREDIBLES
    DASH_LEVEL = 0;
#endif
#endif

    fire_trail::setup();
    chronos_effect_config = fire_trail::default_config;

    parameters = zEntGetModelParams(asset->modelInfoID, &parametersSize);

#if INCREDIBLES
    zPlayerFlags = 0;
#endif

    ParseIni();

    entShadow = &entShadow_embedded;
    simpShadow = &simpShadow_embedded;

    xShadowSimple_CacheInit(simpShadow, this);
    xVec3Copy(&entShadow->pos, &asset->pos);
    xVec3Init(&entShadow->vec, 0.0f, 1.0f, 0.0f);
    entShadow->shadowModel = NULL;

    xEntPlayerAsset* plyrAsset = (xEntPlayerAsset*)((xLinkAsset*)(asset + 1) + linkCount);
    if (plyrAsset->lightKitID) {
        xLightKit* pLightKit = (xLightKit*)xSTFindAsset(plyrAsset->lightKitID);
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

#if INCREDIBLES
        lightKit = pLightKit;
#endif
    }

    for (xModelInstance* m = model; m; m = m->Next)
        m->Flags |= ModelInstance_Render | ModelInstance_Eval;

    hirezModel = model;
    if (!lorezModelID)
        lorezModel = hirezModel;
    else {
        RpAtomic* file = (RpAtomic*)xSTFindAsset(lorezModelID);
        xASSERT_L(327, file != NULL);
        lorezModel = xEntLoadModel(NULL, file);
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
#if IN_JUL19
    visible = TRUE;
#else
    Set_visible(true);
#endif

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

#if ROTU
    pHealthMeter = xMEMNEW(eMemMgrTag_HUD) zHud::HealthMeter();
    pSuperMoveVials = xMEMNEW(eMemMgrTag_HUD) zHud::SuperMoveVials();
    pExperiencePointMeter = xMEMNEW(eMemMgrTag_HUD) zHud::ExperiencePointMeter();
#elif INCREDIBLES
    pIncredimeter = xMEMNEW(eMemMgrTag_HUD) zHud::Incredimeter;
#endif

    reticleTarget = NULL;
    reticleRot = 0.0f;
    reticleAlpha = 0.0f;
    reticleModel = (RpAtomic*)xSTFindAsset(HASH_target_reticle);

#if ROTU
    zHud::hud_system::instance().add(pHealthMeter);
    zHud::hud_system::instance().add(pSuperMoveVials);
    zHud::hud_system::instance().add(pExperiencePointMeter);
#elif INCREDIBLES
    pOneLinerSys = xMEMNEW(eMemMgrTag_HUD) xOneLinerManager;
    pOneLinerSys->Init(eOL_EVENT_SIZE);

    zHud::hud_system::instance().add(pIncredimeter);

    if (zSceneFindObject(xStrHash("BossHealth"))) {
        pBossMeter = xMEMNEW(eMemMgrTag_HUD) zHud::BossMeter;
        zHud::hud_system::instance().add(pBossMeter);
    }

    if (zSceneFindObject(xStrHash("FamilyHealth"))) {
        pFamilyMeter = xMEMNEW(eMemMgrTag_HUD) zHud::FamilyMeter;
        zHud::hud_system::instance().add(pFamilyMeter);
    }
#endif

    mblur_setup();
#if RAT
    if (model->Anim)
        model->Anim->BeforeAnimMatrices = ScaleHeadAnimMatrices;
#elif ROTU
    model->Anim->BeforeAnimMatrices = BeforeAnimMatricesWrapper;
    visuallyIdentifyTimer = 0.0f;
#elif !IN_JUL19
    model->Anim->BeforeAnimMatrices = ScaleHeadAnimMatrices;
#endif
}

#if ROTU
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
#endif

#if RAT || ROTU
void zPlayer::SceneSetup()
{
#if DEBUG || RELEASE
    SetupTweaks();
#endif
}

void zPlayer::SceneEnter(zScene* scene)
{
#if ROTU
    if (globals.enableHelperAI) {
        helperAI.SceneEnter(scene);
    }

    floor_entity = NULL;
#endif
}

void zPlayer::SceneExit(zScene* scene)
{
#if ROTU
    if (globals.enableHelperAI) {
        helperAI.SceneExit(scene);
    }

    floor_entity = NULL;
#endif
}
#else
void zPlayer::SpeakStart(xSndGroupHandle hSoundGroup, S32 anim)
{
    SpeakStop();

    playerTalkData.data = xJaw_FindData(xSndMgrGetSoundId(hSoundGroup, 0));
    if (playerTalkData.data) {
        playerTalkData.anim = (anim == -1) ? (xrand_RandomInt32() >> 13) & 0x3 : anim;
        playerTalkData.sndid = hSoundGroup;
        playerTalkData.time = 0.0f;
    }
}
#endif

#if !IN_JUL19
void zPlayer::SetEnemyIsNear(bool isit)
{
    Set_nearEnemy(isit);
}
#endif

#if INCREDIBLES
void zPlayer::SpeakStop()
{
    playerTalkData.anim = -1;
    model->Anim->Single->BilinearLerp[0] = 0.0f;
}

void zPlayer::SpeakUpdate(F32 dt)
{
    if (playerTalkData.anim != -1) {
        if (playerTalkData.time < 0.2f || xSndMgrIsPlaying(playerTalkData.sndid)) {
            playerTalkData.time += dt;
            model->Anim->Single->BilinearLerp[0] = xJaw_EvalData(playerTalkData.data, playerTalkData.time);
        } else {
            SpeakStop();
        }
    }
}
#endif

#if DEBUG || RELEASE
void zPlayer::SetupTweaks()
{
#if RAT
    actionManager.AddTweaks();
#endif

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
#if RAT || ROTU
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_JUMP, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_ACTION_MOVE, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_OTHER_MOVE, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_CONTEXT_MOVE, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
#endif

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

void zPlayer::UseLorezModel(bool useLorez)
{
    xModelInstance* target = useLorez ? lorezModel : hirezModel;
    if (model != target) {
        target->LightKit = model->LightKit;
        model = target;
        target->Anim->ModelInst = target;
        target->Scale = model->Scale;
        iModelAnimBoundWorld(&target->animBound, &target->combinedAnimBound, target->Data, target->Mat, &target->Mat[1]);
    }
}

void zPlayer::zPlayerEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    ((zPlayer*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

bool zPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
#if RAT || ROTU
    playStats.damageTaken += damageInfo.damage;
#else
    stats::add("Damage Taken", damageInfo.damage);
#endif

    if (IsDead()) {
        if (driver) {
            if (driver)
                driver->driving_count--;
            driver = NULL;
            xVec3Copy(&frame->vel, &g_O3);
            xVec3Copy(&frame->oldvel, &g_O3);
        }

        zEntEvent(NULL, this, eEventPlayerDeath, NULL, NULL, 0);
#if RAT || ROTU
        if (damageInfo.from) {
            zEntEvent(damageInfo.from, eEventNPCKillsPlayer);
        }
#endif
    }
#if !ROTU && !IN_JUL19
    else {
        zHitSource hitSource = damageInfo.source;
        S32 damage = damageInfo.damage;

        switch (hitSource) {
#if RAT
        case zHS_EVENT:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_GENERAL:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_EXPLOSION:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_MELEE_HIGH:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_MELEE_MID:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_MELEE_LOW:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_MELEE_BACK:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_MELEE_DIZZY:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_MELEE_MRI:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_MELEE_FRO:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_MELEE_NPC:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_THROW:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_PROJECTILE:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_NUKE_MRI:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_NUKE_FRO:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_INCREDISLAM_LEVEL1:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_INCREDISLAM_LEVEL2:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_INCREDISLAM_LEVEL3:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_ICE_GLIDE_LEVEL1:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_ICE_GLIDE_LEVEL2:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_ICE_GLIDE_LEVEL3:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_DODGE_ROLL_LEVEL1:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_DODGE_ROLL_LEVEL2:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_DODGE_ROLL_LEVEL3:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_GOO:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_FIRE:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_LASERBEAM:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_LEDGE_UP:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_MELEE_UP:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_LASER:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_ENERGY:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_SURFACE:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_WATER:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_DEATHPLANE:
            DECOMP_FORCEVREGS(0);
            break;
        case zHS_KNOCKBACK:
            DECOMP_FORCEVREGS(0);
            break;
#else
        case zHS_GENERAL:
        case zHS_KNOCKBACK:
            pOneLinerSys->Inform(eOL_HIT, damage, -1.0f);
            break;
        case zHS_MELEE_HIGH:
        case zHS_MELEE_MID:
        case zHS_MELEE_LOW:
            pOneLinerSys->Inform(eOL_HIT_BY_ENEMIES, damageInfo.from, -1.0f);
            break;
        case zHS_LASER:
        case zHS_LASERBEAM:
            pOneLinerSys->Inform(eOL_ZAPPED, damage, -1.0f);
            break;
        case zHS_EXPLOSION:
            pOneLinerSys->Inform(eOL_BOOMED, damage, -1.0f);
            break;
        case zHS_FIRE:
            pOneLinerSys->Inform(eOL_BURNT, damage, -1.0f);
            break;
#endif
        }
    }
#endif
    return true;
}

#if INCREDIBLES
static inline bool xRayHitsPlaneX(const xVec3& start, const xVec3& end, F32 plane, F32& y, F32& z)
{
    F32 x_total = end.x - start.x;
    if (x_total < EPSILON && x_total > -EPSILON) {
        return false;
    }

    F32 percent = (plane - start.x) / x_total;
    y = percent * (end.y - start.y) + start.y;
    z = percent * (end.z - start.z) + start.z;
    return true;
}

static inline bool xRayHitsPlaneY(const xVec3& start, const xVec3& end, F32 plane, F32& x, F32& z)
{
    F32 y_total = end.y - start.y;
    if (y_total < EPSILON && y_total > -EPSILON) {
        return false;
    }

    F32 percent = (plane - start.y) / y_total;
    x = percent * (end.x - start.x) + start.x;
    z = percent * (end.z - start.z) + start.z;
    return true;
}

static inline bool xRayHitsPlaneZ(const xVec3& start, const xVec3& end, F32 plane, F32& x, F32& y)
{
    F32 z_total = end.z - start.z;
    if (z_total < EPSILON && z_total > -EPSILON) {
        return false;
    }

    F32 percent = (plane - start.z) / z_total;
    x = percent * (end.x - start.x) + start.x;
    y = percent * (end.y - start.y) + start.y;
    return true;
}

static bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xBox& b, bool& end_inside)
{
    end_inside = end.x <= b.upper.x && end.x >= b.lower.x && end.y <= b.upper.y && end.y >= b.lower.y && end.z <= b.upper.z && end.z >= b.lower.z;

    if (end_inside == true) {
        return true;
    }

    if (start.x <= b.upper.x && start.x >= b.lower.x && start.y <= b.upper.y && start.y >= b.lower.y && start.z <= b.upper.z && start.z >= b.lower.z) {
        return true;
    }

    if ((start.x < b.lower.x && end.x < b.lower.x) || (start.x > b.upper.x && end.x > b.upper.x) ||
        (start.y < b.lower.y && end.y < b.lower.y) || (start.y > b.upper.y && end.y > b.upper.y) ||
        (start.z < b.lower.z && end.z < b.lower.z) || (start.z > b.upper.z && end.z > b.upper.z)) {
        return false;
    }

    F32 hit_x, hit_y, hit_z;

    if (start.x < b.lower.x && xRayHitsPlaneX(start, end, b.lower.x, hit_y, hit_z) && hit_y >= b.lower.y && hit_y <= b.upper.y && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.x > b.upper.x && xRayHitsPlaneX(start, end, b.upper.x, hit_y, hit_z) && hit_y >= b.lower.y && hit_y <= b.upper.y && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.y < b.lower.y && xRayHitsPlaneY(start, end, b.lower.y, hit_x, hit_z) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.y > b.upper.y && xRayHitsPlaneY(start, end, b.upper.y, hit_x, hit_z) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.z < b.lower.z && xRayHitsPlaneZ(start, end, b.lower.z, hit_x, hit_y) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_y >= b.lower.y && hit_y <= b.upper.y) {
        return true;
    }

    if (start.z > b.upper.z && xRayHitsPlaneZ(start, end, b.upper.z, hit_x, hit_y) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_y >= b.lower.y && hit_y <= b.upper.y) {
        return true;
    }

    return false;
}

static bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xVec3& dir, F32, const xSphere& s, bool& end_inside)
{
    F32 radius_squ = s.r * s.r;

    xVec3 end_to_sphere;
    xVec3Sub(end_to_sphere, s.center, end);

    end_inside = end_to_sphere.length2() <= radius_squ;

    if (end_inside == true) {
        return true;
    }

    xVec3 start_to_sphere;
    xVec3Sub(start_to_sphere, s.center, start);

    if (start_to_sphere.length2() <= radius_squ) {
        return true;
    }

    if (start_to_sphere.dot(dir) < 0.0f || end_to_sphere.dot(dir) > 0.0f) {
        return false;
    }

    xVec3 out_vec;
    xVec3AddScaled(out_vec, start_to_sphere, dir, -start_to_sphere.dot(dir));

    return out_vec.length2() <= radius_squ;
}
#endif

#if !IN_JUL19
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
#if RAT
    if (!CollisionOn()) {
        return;
    }
#endif

    xSphere* spheres[MAX_EXTRA_SPHERES + 1];
    S32 spheres_size = GetCollisionSpheres((const xSphere**)spheres);
    xASSERT_L(650, spheres_size <= ARRAY_LENGTH(spheres));
    xASSERT_L(651, spheres_size > 0);

    xBox box;
    box_from_spheres(box, (const xSphere**)spheres, spheres_size);

    zTransient::damage_result hits[32];
    S32 hits_found = zTransient::check_damage(hits, box, 32, k_XENT_COLLTYPE_PC,
                                              k_ZTRANSIENT_TYPE_ALL);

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

#if RAT || ROTU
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
#else
        const xVec3& hitcenter = *xBoundCenter(&hit->bound);
        xVec3 hitdir = { 0.0f, 0.0f, 0.0f };
        xVec3SubMacro(&hitdir, &(*o)->center, &hitcenter);
        hitdir.up_normalize();

        zCombatDamageInfo info;
#endif
        info.from = NULL;
        info.damage = hit->damage;
        info.source = hit->source;
        info.target = zHT_GENERAL;
#if RAT || ROTU
        info.knockback.x = hit->knockbackDir.x * hit->knockbackAmt;
        info.knockback.y = hit->knockbackDir.y * hit->knockbackAmt;
        info.knockback.z = hit->knockbackDir.z * hit->knockbackAmt;
        info.hitLocation.x = (*o)->center.x - hit->knockbackDir.x * (*o)->r;
        info.hitLocation.y = (*o)->center.y - hit->knockbackDir.y * (*o)->r;
        info.hitLocation.z = (*o)->center.z - hit->knockbackDir.z * (*o)->r;
#else
        info.knockback.x = hitdir.x * hit->knockback;
        info.knockback.y = hitdir.y * hit->knockback;
        info.knockback.z = hitdir.z * hit->knockback;
        info.hitLocation.x = (*o)->center.x - hitdir.x * (*o)->r;
        info.hitLocation.y = (*o)->center.y - hitdir.y * (*o)->r;
        info.hitLocation.z = (*o)->center.z - hitdir.z * (*o)->r;
#endif
        Damage(info);
    }
}
#endif

void zPlayer::CollideTrigger(xScene* sc)
{
    xASSERT_L(722, sc);

#if DEBUG || RELEASE
    zEntTriggerDMDrawthem();
#endif

#if RAT || ROTU
    if (Get_walkingOn()) {
        return;
    }
#endif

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

#if !ROTU && !IN_JUL19
    if (IsDead() == true) {
        return;
    }
#endif

#if RAT || ROTU
    xEnt** triggers[2] = { sc->trigs, sc->specialTriggers };
    S32 numTriggers[2] = { sc->numTrigs, sc->numSpecialTriggers };
    S32 triggerTypes;
    U32 playerMask;
    switch (brain_id) {
#if RAT
    case eBrainType_Player_Remy:
#else
    case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
#endif
        playerMask = 0x8;
        break;
#if ROTU
    case PLAYER_TYPE_FROZONE:
        playerMask = 0x10;
        break;
#endif
    default:
        playerMask = 0x1;
    }

    for (triggerTypes = 0; triggerTypes < ARRAY_LENGTH(triggers); triggerTypes++) {
        for (S32 i = 0; i < numTriggers[triggerTypes]; i++) {
            zEntTrigger* trig = (zEntTrigger*)triggers[triggerTypes][i];
#else
        for (S32 i = 0; i < sc->numTrigs; i++) {
            zEntTrigger* trig = (zEntTrigger*)sc->trigs[i];
#endif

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

#if RAT || ROTU
            bool start_inside = (trig->entered & playerMask & 0x18) ? true : false;
#else
            bool start_inside = (trig->entered & 0x1) ? true : false;
#endif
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
                collide = xRayHitsTrigger(start_pos, end_pos, frame_dir, frame_dist, sphere,
                                          end_inside);
                break;
            }

            if ((collide && !start_inside && !end_inside) || (!start_inside && end_inside)) {
#if RAT || ROTU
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
#else
                if (tasset->flags & eDirectionalTrigger) {
                    if (xVec3Dot(&tasset->direction, &ray.dir) <= 0.0f) {
                        zEntEvent(trig, eEventEnterPlayer);
                    }
                } else {
                    zEntEvent(trig, eEventEnterPlayer);
                }

                trig->entered |= 0x1;
#endif
            }

            if ((collide && !start_inside && !end_inside) || (!end_inside && start_inside)) {
#if RAT || ROTU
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
#else
                if (tasset->flags & eDirectionalTrigger) {
                    if (xVec3Dot(&tasset->direction, &((xMat4x3*)model->Mat)->at) <= 0.0f) {
                        zEntEvent(trig, eEventExitPlayer);
                    }
                } else {
                    zEntEvent(trig, eEventExitPlayer);
                }

                trig->entered &= ~0x1;
#endif
            }

#if !RAT && !ROTU
            if (start_inside || end_inside || collide) {
                if (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_B)) {
                    zEntEvent(trig, eEventButtonPressAction);
                }
            }
#endif
        }

#if RAT || ROTU
        gThisPlayer = 0;
    }
#endif
}

F32 zPlayer::GetStartFadeDistance()
{
    return zPlayerConstrainer::GetFarWall() + EXTRA_START_FADE_DIST;
}

#if RAT || ROTU
F32 zPlayer::GetEndFadeDistance()
{
    return zPlayerConstrainer::GetFarWall() + EXTRA_END_FADE_DIST;
}

void zPlayer::LoadCheckPoint()
{
    frame->mat.pos = checkPoint.position;
    frame->rot.angle = checkPoint.rotation;
    frame->rot.axis = xVec3::m_UnitAxisY;
    xMat3x3Euler(&frame->mat, frame->rot.angle, 0.0f, 0.0f);
    *(xMat4x3*)model->Mat = frame->mat;
    xMat4x3Copy(&frame->oldmat, &frame->mat);

    Set_floor_collision();

    xVec3Copy(&floor_pos, &frame->mat.pos);
}
void zPlayer::LoadCheckPointB(xVec3 pos, F32 ang)
{
    frame->mat.pos = pos;
    frame->rot.angle = ang;
    frame->rot.axis = xVec3::m_UnitAxisY;
    xMat3x3Euler(&frame->mat, frame->rot.angle, 0.0f, 0.0f);
    *(xMat4x3*)model->Mat = frame->mat;
    xMat4x3Copy(&frame->oldmat, &frame->mat);

    Set_floor_collision();

    xVec3Copy(&floor_pos, &frame->mat.pos);
}

void zPlayer::StoreCheckPoint(const zPlayerCheckPoint& theCheckPoint)
{
    checkPoint = theCheckPoint;
}
#endif

#if DEBUG || RELEASE
void zPlayer::Update_SlowMotion(F32)
{
    if (xDebugModeGet() == 2 || xDebugModeGet() == 1) {
        return;
    }

#if RAT || ROTU
    if (zPad::GetDebugPad()->Pressed(k_XPAD_DOWN)) {
        if (++globals.slowdown > 6) {
            globals.slowdown = 0;
        }
        iprintf("Frame speed set to 1/%d (%.6f)\n", 1 << globals.slowdown, 1.0f / (1 << globals.slowdown));
    }

    if (zPad::GetDebugPad()->Pressed(k_XPAD_UP)) {
        globals.slowdown = 0;
        iprintf("Frame speed set to 1/%d (%.6f)\n", 1 << globals.slowdown,
                1.0f / (1 << globals.slowdown));
    }

    if (zPad::GetDebugPad()->Pressed(k_XPAD_LEFT)) {
        iprintf("Enabling Motion Blur with slowdown %d\n", globals.slowdown);
        iCameraMotionBlurActivate(globals.slowdown);
    }

    if (zPad::GetDebugPad()->Pressed(k_XPAD_RIGHT)) {
        iprintf("Disabling Motion Blur");
        iCameraMotionBlurActivate(0);
    }
#endif
}
#endif

#if INCREDIBLES
void jump::Init(zPlayer* p, const char* n)
{
    char temp[100];

    name = (char*)n;
    player = p;
    kButtonJump = k_XPAD_A;

    sprintf(temp, "%sJumpHeight", name);
    player->GetParameter(temp, &height, 4.0f);
    sprintf(temp, "%sJumpTimeToApex", name);
    player->GetParameter(temp, &time_to_apex, 0.25f);
    sprintf(temp, "%sJumpNeedButton", name);
    player->GetParameter(temp, &need_button, true);
    sprintf(temp, "%sJumpFallStartTime", name);
    player->GetParameter(temp, &fall_start_time, 0.35f);
    sprintf(temp, "%sJumpFallGravity", name);
    player->GetParameter(temp, &fall_gravity, 70.0f);
    sprintf(temp, "%sJumpFallGravityBlendTime", name);
    player->GetParameter(temp, &fall_gravity_blend_time, 0.4f);
    sprintf(temp, "%sJumpFallGravityFinal", name);
    player->GetParameter(temp, &fall_gravity_final, 10.0f);
    sprintf(temp, "%sJumpAccelUpTime", name);
    player->GetParameter(temp, &accelerate_up_time, 0.1f);
    sprintf(temp, "%sJumpAccelSlowTime", name);
    player->GetParameter(temp, &slow_time, 0.1f);
    sprintf(temp, "%sJumpMinimumTime", name);
    player->GetParameter(temp, &minimum_time, 0.0f);
    sprintf(temp, "%sJumpCameraTrack", name);
    player->GetParameter(temp, &camera_track, false);
    sprintf(temp, "%sJumpBlurLife", name);
    player->GetParameter(temp, &blurLife, 0.0f);
    sprintf(temp, "%sJumpBlurAlpha", name);
    player->GetParameter(temp, &blurAlpha, 0.0f);
    sprintf(temp, "%sJumpBlurFadeInTime", name);
    player->GetParameter(temp, &blurFadeInTime, 0.1f);
    sprintf(temp, "%sJumpBlurFadeOutTime", name);
    player->GetParameter(temp, &blurFadeOutTime, 0.1f);
}

#if IN_JUL19
void jump::SetButton(U32 button)
{
    kButtonJump = button;
}
#endif

void jump::StopInfluence()
{
    stop_button = true;
}

void jump::Update(F32 dt)
{
    stats::add("AirTime", dt);

    time += dt;
    last_y = y;

    if (State() == FALL || State() == FALL_START) {
        if (time > time_to_apex + fall_gravity_blend_time) {
            gravity_velocity.y -= dt * fall_gravity_final;
        } else {
            gravity_velocity.y -= dt * ((time - time_to_apex) * ((fall_gravity_final - fall_gravity) / fall_gravity_blend_time) + fall_gravity);
        }

        gravity_velocity.y = MAX(-19.0f, gravity_velocity.y);

        player->frame->setDpos() += gravity_velocity * dt;
        player->frame->mode |= k_XENT_SET_DPOS;
    } else {
        bool can_stop = time >= minimum_time && need_button;
        bool finish_after_this_frame = false;

        if ((can_stop && !(!globals.player.ControlOff && (globals.pad0->on & kButtonJump)) && time < time_to_apex) || stop_button) {
            stop_button = false;
            finish_after_this_frame = true;
        }

        F32 up_velocity = height / (time_to_apex - 0.5f * (accelerate_up_time + slow_time));

        if (time < accelerate_up_time && time > 0.0f) {
            velocity = time * (up_velocity / accelerate_up_time);
        } else if (time > time_to_apex - slow_time) {
            velocity = up_velocity - (up_velocity / slow_time) * (slow_time + (time - time_to_apex));
        } else if (time > 0.0f) {
            velocity = up_velocity;
        } else {
            velocity = 0.0f;
        }

        y += velocity * dt;

        if (player->frame->mode & k_XENT_SET_DPOS) {
            player->frame->setDpos() += direction * (y - last_y);
        } else {
            player->frame->setDpos() = direction * (y - last_y);
            player->frame->mode |= k_XENT_SET_DPOS;
        }

        player->frame->vel.y = 0.0f;
        player->frame->mode |= k_XENT_SET_VEL;

        if (finish_after_this_frame) {
            time = MAX(time, 0.0001f + time_to_apex - slow_time);
        }
    }
}

jump_state jump::State()
{
    if (time < time_to_apex) {
        return UP;
    }

    if (time < time_to_apex) {
        return HOLD;
    }

    if (time < time_to_apex + fall_start_time) {
        return FALL_START;
    }

    return FALL;
}

bool jump::Check()
{
    if (!globals.player.ControlOff && (globals.pad0->pressed & kButtonJump)) {
        return true;
    }

    return false;
}

void jump::Begin()
{
    direction = player->frame->mat.up;
    time = 0.0f;
    y = 0.0f;
    velocity = 0.0f;
    gravity_velocity = 0.0f;
    stop_button = false;
}

void jump::StartBlur()
{
    if (blurLife <= 0.0f || blurAlpha <= 0.0f) {
        return;
    }

    if (player->mblur_active() || player->mblur_activate(0.0f, 0.0f)) {
        player->mblur_set_lifetime(blurLife, blurFadeInTime);
        player->mblur_set_alpha(blurAlpha, blurFadeInTime);
    }
}

void jump::StopBlur()
{
    if (player->mblur_active()) {
        player->mblur_set_lifetime(0.0f, blurFadeOutTime);
        player->mblur_set_alpha(0.0f, blurFadeOutTime);
    }
}
#endif

zPlayer::zPlayer()
{
    loaded_assetid = 0;

    lorezModelID = 0;
    depenetration_velocity = -1.0f;
    fallingTime = 0.0f;
#if ROTU
    meshCircle.ownerEntity = this;
#endif
}

xVec3 zPlayer::get_bone_world_position(S32 bone)
{
    xVec3 position = *(xVec3*)&model->Mat[bone + 1].pos;
    xMat3x3RMulVec(&position, (xMat3x3*)model->Mat, &position);
    xVec3 model_position = *(xVec3*)&model->Mat->pos;
    xVec3Add(&position, &position, &model_position);

    return position;
}

#if !RAT
#if ROTU
void zPlayer::SetJump(zJump* new_jump)
#else
void zPlayer::SetJump(jump* new_jump)
#endif
{
#if ROTU
    zCamTrackGround(!new_jump || !new_jump->GetCameraTrack());
#else
    if (!new_jump || !new_jump->camera_track) {
        zCamGetDefault()->track_ground();
    } else {
        zCamGetDefault()->track_target();
    }
#endif

    if (currentJump) {
        currentJump->StopBlur();
#if ROTU
        currentJump->End();
#endif
    }

    if (new_jump) {
        new_jump->StartBlur();
    }

    if (new_jump && new_jump != currentJump) {
        new_jump->Begin();
    }

    currentJump = new_jump;
}

#if ROTU
zJump* zPlayer::GetJump() const
#else
jump* zPlayer::GetJump() const
#endif
{
    return currentJump;
}
#endif

void zPlayer::GetParameter(const char* name, U8* value, U8 default_value)
{
    *value = default_value;
    *value = zParamGetInt(parameters, parametersSize, name, *value);
}

void zPlayer::GetParameter(const char* name, S32* value, S32 default_value)
{
    *value = default_value;
    *value = zParamGetInt(parameters, parametersSize, name, *value);
}

void zPlayer::GetParameter(const char* name, S16* value, S16 default_value)
{
    *value = default_value;
    *value = zParamGetInt(parameters, parametersSize, name, *value);
}

void zPlayer::GetParameter(const char* name, bool* value, bool default_value)
{
    *value = default_value;
    *value = zParamGetInt(parameters, parametersSize, name, *value) != 0;
}

void zPlayer::GetParameter(const char* name, F32* value, F32 default_value)
{
    *value = default_value;
    *value = zParamGetFloat(parameters, parametersSize, name, *value);
}

void zPlayer::GetParameter(const char* name, xVec3* value, xVec3 default_value)
{
    *value = default_value;
    zParamGetVector(parameters, parametersSize, name, *value, value);
}

void zPlayer::GetParameterList(const char* name, F32* value, S32 count, const F32* default_value)
{
    for (S32 i = 0; i < count; i++)
        value[i] = default_value[i];

    const char* strValue = zParamGetString(parameters, parametersSize, name);
    if (strValue)
        xStrParseFloatList(value, strValue, count);
}

#if !IN_JUL19
void zPlayer::HeadScaleBeforeRender()
{
    const S32* bones = GetHeadBones();
    F32 scale = zCheatGetHeadScale();
    xMat3x3 scaleMat;
    xMat3x3ScaleC(&scaleMat, scale, scale, scale);
    if (bones) {
        for (xModelInstance* atomic = model; atomic; atomic = atomic->Next) {
            for (S32 i = 0; bones[i] != -1; i++) {
                xMat3x3* headMat = (xMat3x3*)(atomic->Mat + bones[i] + 1);
                xMat3x3Mul(headMat, &scaleMat, headMat);
            }
        }
    }
}
#endif

#if RAT || ROTU
void zPlayer::RenderEffects()
{
#if ROTU
    VisuallyIdentifyRender();
#endif
}
#endif

void zPlayer::Render()
{
#if IN_JUL19
    if (!visible || !wasUpdated) {
        return;
    }

    wasRendered = true;
    wasUpdated = false;
#else
    flags |= k_XENT_NO_SHADOW;

#if RAT || ROTU
    if (!Get_visible()) {
        return;
    }
#else
    if (!Get_visible() || !Get_wasUpdated()) {
        return;
    }
#endif

    flags &= (U8)~k_XENT_NO_SHADOW;

    Set_wasRendered(true);
    Set_wasUpdated(false);
#endif

    zEnt* ent = this;

    ReticleOrder order = GetReticleOrder(ent);
    if (order == ROR_First) {
        Render_Reticle(ent);
    }

#if DEBUG || RELEASE
    UseLorezModel(drawLorez);
#endif
    xEntRender(this);

#if RAT
    actionManager.Render();
#endif

    if (order == ROR_Last)
        Render_Reticle(ent);
}

void zPlayer::RenderTransparent(F32 alpha)
{
    UseLorezModel(drawLorez);

    if (xModelCullGroup(model)) {
        return;
    }

    S32 int_alpha = 255.0f * alpha;
    if (int_alpha < 0) int_alpha = 0; else if (int_alpha > 255) int_alpha = 255;

    U8 player_trans = int_alpha;

    iDrawSetFBMSK(0xFFFFFFFF, 0xFFFFFF);
    xModelRender(model);
    iDrawSetFBMSK(0, 0xFFFFFF);

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLFRONT);
    xModelInstance* minst = model;
    while (minst) {
        if (minst->Flags & ModelInstance_Render) {
            iModelSetMaterialAlpha(minst->Data, player_trans);
            iModelRender(minst->Data, minst->Mat);
        }
        minst = minst->Next;
    }

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
    minst = model;
    while (minst) {
        if (minst->Flags & ModelInstance_Render) {
#if RAT || ROTU
            xLightAddLocal(minst);
#endif
            iModelSetMaterialAlpha(minst->Data, player_trans);
            iModelRender(minst->Data, minst->Mat);
            iModelResetMaterial(minst->Data);
#if RAT || ROTU
            xLightRemoveLocal(minst);
#endif
        }
        minst = minst->Next;
    }
}

void zPlayer::Reset()
{
#if ROTU
    floor_entity = NULL;
#endif
#if RAT || ROTU
    floor_surface = &zSurfaceGetDefault();
#endif
#if IN_JUL19
    chronosTimer = 0.0f;
    wasRendered = false;
    wasUpdated = false;
#else
    Clear_cutsceneReady();
    Set_wasRendered(false);
    Set_wasUpdated(false);
#endif
#if RAT
    Set_settlePass(true);
#elif INCREDIBLES
    deathTimer = 0.0f;
#endif
#if IN_JUL19
    visible = TRUE;
#else
    Set_visible(true);
#endif
#if RAT || ROTU
    Set_defeated(false);
#if RAT
    Set_useBaseSphere(true);
#endif
    Set_navMeshCollision(true);
#endif
    oldSlidePen = 0;
#if !IN_JUL19
    Clear_floor_collision();
#endif
#if ROTU
    visuallyIdentifyDecal.Reset();

    if (xTRCPadCountWereActiveTotal() != 2 && brain_id == globals.firstPlayerBrainID && !Get_humanPlayer()) {
        zPlayer* other = CURPLAYERS[index == 0];
        MakeHumanPlayer(other->TakePad(), false);
        other->MakeAIPlayer();
    }
#endif

#if RAT || ROTU
    for (S32 i = 0; i < ezNPCAT_Total; i++) {
        npcAttacker[i].npcAttackerTotal = 0;
        npcAttacker[i].npcAttackerTotalLastFrame = 0;
    }
    roundRobinMelee = NULL;
    roundRobinTimeOut = 0.0f;
    enemyKilledComboTimer = 0.0f;
    enemyKilledCombo = 0;
#endif

    trigLastFramePos.x = HUGE;
    trigLastFramePos.y = 0.0f;
    trigLastFramePos.z = 0.0f;

    Set_collisionOn();
#if INCREDIBLES
    Clear_started_death_screen_fade();
#endif
#if !RAT
    SetJump(NULL);
#endif

    xVec3Init(&predictCurrDir, 0.0f, 1.0f, 0.0f);
    predictCurrVel = 0.0f;

    update = zPlayerUpdate;
    move = zPlayerMove;
    render = (xEntRenderCallback)zPlayerRender;

#if INCREDIBLES
    playerTalkData.anim = -1;
#endif

    if (zGameModeGet() == eGameMode_Game && (zGameStateGet() == eGameState_SceneSwitch || zGameStateGet() == eGameState_Play || zGameStateGet() == eGameState_GameStats)) {
    } else if (zGameModeGet() == eGameMode_Game && zGameStateGet() == eGameState_LoseChance) {
        ResetHealth();
    } else {
        ResetHealth();
    }

#if RAT || ROTU
    controlOff = 0;
    controlOnEvent = 0;
#if ROTU
    teeter = 0;
#endif
    slide = 0;
    slideTimer = 0.0f;
    controlOffTimer = 0.0f;
    controlOnTime = 0.0f;
    cheatMode = false;
#else
    globals.player.ControlOff = 0;
    globals.player.ControlOnEvent = 0;
    globals.player.Teeter = 0;
    globals.player.Slide = 0;
    globals.player.SlideTimer = 0.0f;
    globals.player.Stepping = 0;
    globals.player.ControlOffTimer = 0.0f;
#if !IN_JUL19
    globals.player.ControlOnTime = 0.0f;
#endif
    globals.player.bCheatMode = false;
    globals.player.bHasBeenHit = false;
    globals.player.Grapple = NULL;
#endif

    floorNorm = g_Y3;

    collis->chk = k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV;

    xEntReset(this);
#if IN_JUL19
    zCamReset(*xEntGetFrame(this));
#endif

    xVec3Copy(&frame->rot.axis, &g_Y3);
    frame->rot.angle = asset->ang.x;

    xEntDriveInit(GetDrive(), this);
    GetDrive()->flags = 1;

    xEntBeginCollide(this, globals.sceneCur, 0.0f);

    xMat4x3Identity(&reticleMat);
    reticleTarget = NULL;

    model = hirezModel;

#if RAT
    if (model->Anim) {
#endif
        xAnimState* firstState = model->Anim->Table->StateList;
        xAnimSingle* single = model->Anim->Single;

        xAnimPlaySetState(single, firstState);

#if !IN_JUL19
        if (firstState->BeforeEnter) {
            firstState->BeforeEnter(single->Play, firstState, single->Play->Object);
        }
#endif
#if RAT
    }
#endif

    if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
#if RAT || ROTU
        TurnControlOff(CONTROL_OWNER_EVENT);
        controlOnEvent = 0;
#else
        globals.firstStartPressed = false;
        globals.pad0 = &mPad[0];
        globals.currentActivePad = 0;
        zPlayerControlOff(CONTROL_OWNER_EVENT);
        globals.player.ControlOnEvent = 0;
#endif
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
#if ROTU
    visuallyIdentifyTimer = 0.0f;
#elif IN_JUL19
    zSlideTrack::ResetSlideTracks();
#endif

#if DEBUG || RELEASE
    AnimPhysicsDebugReset();
#endif

#if ROTU
    currentMeshPos.FindAnyValidAutoY(frame->mat.pos, ePlayerJumpVolume, false);
    if (!currentMeshPos.Valid()) {
        zMeshPosition::GetClosestPosition(frame->mat.pos, currentMeshPos);
        frame->mat.pos = currentMeshPos.GetPoint();
    }

    validMeshPos = currentMeshPos;
    Set_onMesh(true);
    helperAI.Reset();
#endif
}

#if RAT || ROTU
bool zPlayer::CanSayOneLiner()
{
    return !Get_defeated() && zPlayerIsOnScreen(frame->mat.pos);
}
#endif

bool zPlayer::IsDead() const
{
    if (!GetCombat()) {
        return false;
    }

    if (GetCurrentHitPoints() <= 0) {
        return true;
    }

    return false;
}

void zPlayer::ParseIni()
{
}

#if RAT
void zPlayer::BeginUpdate(F32 dt)
{
    actionManager.BeginUpdate(dt);
}

void zPlayer::DefaultBeginUpdate(F32 dt)
#else
void zPlayer::BeginUpdate(F32 dt)
#endif
{
    if (dt < EPSILON) {
        return;
    }
#if RAT || ROTU
    if (GetControlOff()) {
#if RAT
        playerInput.Clear();
#else
        if (GetControlOff() & CONTROL_OWNER_INTERACTION) {
            playerInput.Update(dt);
            bool interact = playerInput.on.interact;
            playerInput.Clear();
            playerInput.on.interact = interact;
        } else {
            playerInput.Clear();
        }
#endif
    } else {
        playerInput.Update(dt);
    }
#endif

    zEnt* ent = this;
    last_update_dt = update_dt;
    update_dt = dt;
    lastmat = ent->frame->mat;

#if DEBUG || RELEASE
    Update_SlowMotion(dt);
#endif

    Update_PlaySoundInIdleAnim(dt);
    Update_Prediction(dt);
#if INCREDIBLES
    Update_PlayerDeathState(dt);
#endif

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

#if RAT || ROTU
    xEnt* floor_entity = GetFloorEntity();
#else
    xEnt* floor_entity = get_floor_entity();
#endif
    zPlatform* platform = (floor_entity && floor_entity->baseType == eBaseTypePlatform) ? (zPlatform*)floor_entity : NULL;

    if (!floor_entity) {
        if (drv->driver) {
            zEntEvent(drv->driver, eEventDismount);
#if RAT
            if (!IsJumping()) {
#else
            if (GetJump()) {
#endif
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

#if !RAT
void zPlayer::Update_Entity(F32 dt)
{
    Update_Teeter(dt);
}

void zPlayer::Update_Teeter(F32 dt)
{
#if ROTU
    if (teeter) {
        teeter--;
    }
#else
    if (globals.player.Teeter) {
        globals.player.Teeter--;
    }
#endif

    if (!IsFalling()) {
        for (S32 i = 0; i < 4; i++) {
            if (floorDist[i] > 0.424264f) {
                if (floorTimer[i] >= 0.2f) {
                    floorTimer[i] = 0.2f;
#if ROTU
                    teeter = 1;
#else
                    globals.player.Teeter = 1;
#endif
                    return;
                }

                floorTimer[i] += dt;
            } else {
                floorTimer[i] = 0.0f;
            }
        }
    }
}
#endif

#if RAT
void zPlayer::EndUpdate(F32 dt)
{
    actionManager.EndUpdate(dt);
}

void zPlayer::DefaultEndUpdate(F32 dt)
#else
void zPlayer::EndUpdate(F32 dt)
#endif
{
    zEnt* ent = this;

#if DEBUG || RELEASE
    xMat4x3* pDebugCamMtx = NULL;
    zCamGetDebugMode(&pDebugCamMtx);
    if (pDebugCamMtx) {
        DECOMP_FORCEVREGS(0, 0);
#if RAT || ROTU
        if (zPad::GetDebugPad()->Pressed(k_XPAD_L2 | k_XPAD_R2)) {
            xVec3 vCameraPos = pDebugCamMtx->pos, vDropPos;
            vDropPos.AddScale(vCameraPos, pDebugCamMtx->at, 6.0f);
            frame->mat.pos = vDropPos;
        }
#endif
    }
#endif

    xEntEndUpdate(ent, sc, dt);

    xVec3Sub(&lastDeltaPos, &frame->mat.pos, &ent->frame->oldmat.pos);
#if !IN_JUL19
    if (gCheats.scaleHead) {
        HeadScaleBeforeRender();
    }
#endif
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

#if RAT
void zPlayer::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    actionManager.Move(s, dt, frame);
}
#endif

void zPlayer::Update_BaseTimers(F32 dt)
{
#if RAT || ROTU
    if (controlOffTimer > 0.0f) {
        controlOffTimer -= dt;
        if (controlOffTimer < 0.0f)
            controlOffTimer = 0.0f;
    }
    if (!controlOff) {
        controlOnTime += dt;
    }
#elif !IN_JUL19
    if (globals.player.ControlOffTimer > 0.0f) {
        globals.player.ControlOffTimer -= dt;
        if (globals.player.ControlOffTimer < 0.0f)
            globals.player.ControlOffTimer = 0.0f;
    }

    if (!globals.player.ControlOff) {
        globals.player.ControlOnTime += dt;
    }
#endif
}

void zPlayer::Update_PlaySoundInIdleAnim(F32 dt)
{
    zEnt* ent = this;
    if (ent->model->Anim->Single->State && (ent->model->Anim->Single->State->UserFlags & 0x2000000)) {
        if (ent->model->Anim->Single->State->ID == HASH_Idle01) {
            idleSoundTimer -= dt;
            if (idleSoundTimer < 0.0f) {
                char idle_sound_number = '0' + (5.0f * xurand() + 0.99f);
                char idle_sound_name[10];
                strcpy(idle_sound_name, "MRI_idle");
                idle_sound_name[8] = idle_sound_number;
                idle_sound_name[9] = '\0';
                xSndGroupHandle sound_id = xSndMgrGetSoundGroup(idle_sound_name);

                xSndMgrPlay(sound_id, xSnd_UNIQUE, NULL);

                idleSoundTimer = 5.0f * xurand() + 5.0f;
            }
        }
    } else {
        idleSoundTimer = 1.0f + xurand();
    }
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

#if DEBUG || RELEASE
#if !ROTU
    if (drawPrediction) {
        xVec3 futurePos;

        xDrawSetColor(g_BLUE);
        Predict(&futurePos, 1.0f, 0.0f, true);
        xDrawSphere(&futurePos, 0.1f);
        Predict(&futurePos, 1.0f, 0.25f, true);
        xDrawSphere(&futurePos, 0.1f);
        Predict(&futurePos, 1.0f, 0.5f, true);
        xDrawSphere(&futurePos, 0.1f);
        Predict(&futurePos, 1.0f, 0.75f, true);
        xDrawSphere(&futurePos, 0.1f);
        Predict(&futurePos, 1.0f, 1.0f, true);
        xDrawSphere(&futurePos, 0.1f);

        xDrawSetColor(g_RED);
        Predict(&futurePos, 1.0f, 0.0f, false);
        xDrawSphere(&futurePos, 0.1f);
        Predict(&futurePos, 1.0f, 0.25f, false);
        xDrawSphere(&futurePos, 0.1f);
        Predict(&futurePos, 1.0f, 0.5f, false);
        xDrawSphere(&futurePos, 0.1f);
        Predict(&futurePos, 1.0f, 0.75f, false);
        xDrawSphere(&futurePos, 0.1f);
        Predict(&futurePos, 1.0f, 1.0f, false);
        xDrawSphere(&futurePos, 0.1f);
    }
#endif
#endif
}

#if !ROTU
#if RAT
void zPlayer::Predict(xVec3* pos, F32 timeIntoFuture, F32 leadFactor, bool useTurn, bool useY)
#else
void zPlayer::Predict(xVec3* pos, F32 timeIntoFuture, F32 leadFactor, bool useTurn)
#endif
{
    F32 useVel = predictCurrVel * leadFactor;
    F32 useAngV = predictAngV;
    F32 checkTime = timeIntoFuture * leadFactor;
    if (useTurn && (useAngV > 0.05f || useAngV < -0.05f)) {
        xMat3x3 rotMat;
#if RAT
        xMat3x3RotY(&rotMat, useAngV * checkTime);
#else
        xMat3x3RotY(&rotMat, leadFactor * (timeIntoFuture * useAngV));
#endif
        xMat3x3RMulVec(pos, &rotMat, &predictRotate);
        xVec3AddTo(pos, &predictTranslate);
    } else {
#if RAT
        xVec3Copy(pos, (xVec3*)&model->Mat->pos);
#else
        xVec3Copy(pos, (xVec3*)&ZPLAYER->model->Mat->pos);
#endif

        if (useVel > 0.05f) {
            xVEC3ADDSCALED(pos, &predictCurrDir, timeIntoFuture * useVel);
        }
    }
#if RAT
    if (useY) {
        pos->y = PredictY(checkTime);
    }
#endif
}
#endif

#if RAT
F32 zPlayer::PredictY(F32 time) const
{
    F32 y = frame->vel.y * time + frame->mat.pos.y;
    if (!Get_gravityDisabled()) {
        return y + 0.5f * globals.sceneCur->gravity * xsqr(time);
    }

    return y;
}
#endif

void zPlayer::Update_Fall(F32 dt)
{
    if (!Get_floor_collision()) {
        fallingTime += dt;
    } else {
        fallingTime = 0.0f;
    }
}

#if INCREDIBLES
void zPlayer::Update_PlayerDeathState(F32 dt)
{
    if (!IsDead()) {
        deathTimer = 0.0f;
        Clear_started_death_screen_fade();
        globals.draw_player_after_fx = false;
        return;
    }

#if IN_JUL19
    xAnimSingle* single = model->Anim->Single;
    if (deathTimer <= 0.0f && !(single->State->UserFlags & 0x200)) {
        return;
    }

    deathTimer += dt;
    F32 duration = single->State->Data->Duration;
    F32 remaining = duration - deathTimer;
    if (remaining < 0.0f) {
        remaining = 0.0f;
    }

    if (!Get_started_death_screen_fade() && deathTimer > 0.0f) {
        xScrFxFade(&g_CLEAR, &g_BLACK, 0.5f * duration, 1);
        globals.draw_player_after_fx = true;
        Set_started_death_screen_fade();
    }

    if (remaining <= 0.0f) {
        zGameStateSwitch(eGameState_LoseChance);
    }
#else
    if (model->Anim->Single->Time > ZPLAYER->StartScreenFadeAt() && !Get_started_death_screen_fade()) {
        xScrFxFade(&g_CLEAR, &g_BLACK, ZPLAYER->GetScreenFadeTime(), 1);
        globals.draw_player_after_fx = true;
        Set_started_death_screen_fade();
        deathStartedAnim = false;
    }

    xAnimSingle* single = model->Anim->Single;
    deathTimer += dt;

    if (!deathStartedAnim && (single->State->UserFlags & 0x200)) {
        deathStartedAnim = true;
        deathTimer = single->Time;
    }

    if (deathStartedAnim == true) {
        if (deathTimer >= single->State->Data->Duration) {
            zGameStateSwitch(eGameState_LoseChance);
        }
    } else if (deathTimer > 3.0f) {
        zGameStateSwitch(eGameState_LoseChance);
    }
#endif
}
#endif

#if !RAT
void zPlayer::Move(xScene*, F32 dt, xEntFrame*)
{
#if IN_JUL19
    if (GetJump() && !(globals.player.SlideTrackSliding & 0x2)) {
        GetJump()->Update(dt);
    }
#else
    if (GetJump()) {
        GetJump()->Update(dt);
    }
#endif
}
#endif

void zPlayer::Exit()
{
    xASSERT_L(2077, this);
    xASSERT_L(2078, this->model);

    zIncrediSlamMgr::Remove();
#if RAT || ROTU
    if (pad) {
        pad->ReleasePad();
        pad = NULL;
        playerInput.Release();
    }
#endif
}

#if IN_JUL19
void zPlayer::CollisionOnOff(bool off)
{
    if (off) {
        oldSlidePen = collis->pen;
        collis->pen = 0;
    } else {
        collis->pen = oldSlidePen;
    }
}
#endif

#if ROTU
bool zPlayer::IsDoingNuke() const
{
    return false;
}
#endif

xVec3 zPlayer::get_target()
{
    return *xBoundCenter(&bound);
}

#if RAT || ROTU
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
#if RAT
    default:
#else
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
#endif
        playStats.meleeDamage += damage;
        break;
    }
}
#endif

void zPlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    switch (toEvent) {
#if RAT || ROTU
    case eEventBlastDoorsOpening:
        TurnControlOff(CONTROL_OWNER_BLAST_DOORS);
        break;
    case eEventBlastDoorsOpened:
        TurnControlOn(CONTROL_OWNER_BLAST_DOORS);
        break;
#endif
    case eEventControlOff:
#if RAT
    case eEventControlOffNoLetterbox:
#endif
    {
#if RAT || ROTU
        bool bPlayerControlWasOn = controlOff == 0 || controlOnEvent != 0;
        TurnControlOff(CONTROL_OWNER_EVENT);
        controlOnEvent = 0;
        controlOffTimer = 1.0f;
#else
        bool bPlayerControlWasOn = globals.player.ControlOff == 0 || globals.player.ControlOnEvent != 0;
        zPlayerControlOff(CONTROL_OWNER_EVENT);
        globals.player.ControlOnEvent = 0;
        globals.player.ControlOffTimer = 1.0f;
#endif
#if RAT
        if (toEvent == eEventControlOff) {
            xScrFxLetterbox(TRUE);
        }
#else
        xScrFxLetterbox(TRUE);
#endif

        S32 gamestate = zGameStateGet();
        if (gamestate != eGameState_Dead) {
#if IN_JUL19
            zHud::hud_system::instance().hide();
#else
            if (bPlayerControlWasOn) {
                zHud::hud_system::instance().hide();
            }
#endif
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
#if RAT || ROTU
        bool bPlayerControlWasOff = controlOff != 0 && controlOnEvent == 0;
        controlOnEvent = 1;
#else
        bool bPlayerControlWasOff = globals.player.ControlOff != 0 && globals.player.ControlOnEvent == 0;
        globals.player.ControlOnEvent = 1;
#endif
        xScrFxLetterbox(FALSE);

#if IN_JUL19
        zHud::hud_system::instance().show();
#else
        if (bPlayerControlWasOff) {
            zHud::hud_system::instance().show();
        }
#endif
        break;
    }
    case eEventKill:
        if (!IsDead()) {
#if RAT
            Damage(zCombatDamageInfo(from, GetMaximumHitPoints(), zHS_EXPLOSION, zHT_GENERAL,
                                     xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
#elif ROTU
            Damage(zCombatDamageInfo(
                from, GetMaximumHitPoints(), zHS_EVENT, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
#else
            Damage(zCombatDamageInfo(
                from, GetCurrentHitPoints(), zHS_EXPLOSION, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
#endif
        }
        break;
    case eEventHit:
    {
        S16 damage = toParam ? (0.0f != toParam[0] ? (S16)1 : (S16)toParam[0]) : (S16)1;
        xVec3 direction = { 0.0f, 1.0f, 0.0f };

        Damage(zCombatDamageInfo(from, damage, zHS_GENERAL, zHT_GENERAL, direction, xVec3::m_Null,
                                 xVec3::m_Null));
        break;
    }
#if !IN_JUL19
    case eEventDamagePlayer:
    {
        S32 amount = 1;
        zHitSource source = zHS_EVENT;
        if (toParam) {
            amount = toParam[0];
            source = (zHitSource)(S32)toParam[1];
        }

        xVec3 direction = { 0.0f, 1.0f, 0.0f };
        Damage(zCombatDamageInfo(NULL, amount, source, zHT_GENERAL, direction, xVec3::m_Null,
                                 xVec3::m_Null));
        break;
    }
#endif
    case eEventPlayerDeath:
#if !IN_JUL19
        ztalkbox::end_conversation_all();
#endif
        break;
    case eEventOutOfBounds:
        break;
    case eEventVisible:
    case eEventFastVisible:
#if IN_JUL19
        visible = TRUE;
#else
        Set_visible(true);
#endif
        break;
    case eEventInvisible:
    case eEventFastInvisible:
#if IN_JUL19
        visible = FALSE;
#else
        Set_visible(false);
#endif
        break;
#if RAT || ROTU
    case eEventPlayerCameraFocusOff:
        Set_cameraOverrideFocus(true);
        break;
    case eEventPlayerCameraFocusOn:
        Set_cameraOverrideFocus(false);
        break;
#endif
#if ROTU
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
#endif
    }
}

static F32 reactiveAnimSpeed;

#if ROTU
F32 FOLLOW_SND_PITCH = 2.0f;
static const F32 CLOSEFOLLOW_SND_PITCH = 4.0f;
static const F32 GUARD_SND_PITCH = 0.0f;
#endif

#if RAT
void zPlayer::Update_Control()
{
    if (controlOnEvent) {
        TurnControlOn(CONTROL_OWNER_EVENT);
        controlOnEvent = 0;
    }
}
#endif

#if RAT
void zPlayer::Update(F32 dt)
{
    actionManager.Update(dt);
}

void zPlayer::DefaultUpdate(F32 dt)
#else
void zPlayer::Update(F32 dt)
#endif
{
#if RAT || ROTU
    F32 distance = frame->mat.pos.Distance(frame->oldmat.pos);
#else
    stats::add("Time", dt);
    F32 distance = (frame->mat.pos - frame->oldmat.pos).length();
    stats::add("Distance", distance);
    stats::add("Calories", distance * dt);
#endif

#if IN_JUL19
    chronosTimer -= dt;
    if (chronosTimer > 0.0f) {
        mblur_activate(1.0f, 0.05f);
    }
#else
    if (gCheats.chronos) {
        mblur_activate(1.0f, 0.05f);
    }
#endif

#if RAT || ROTU
    RoundRobinUpdate(dt);

    EnemyKilledComboUpdate(dt);
#endif

#if IN_JUL19
    wasRendered = false;
    wasUpdated = true;
#else
    bool bNearEnemy = Get_nearEnemy();
    bool bNearEnemyPrevious = Get_nearEnemyPrevious();
    if (bNearEnemy != bNearEnemyPrevious) {
#if INCREDIBLES
        if (bNearEnemy) {
            pOneLinerSys->Inform(eOL_ENEMY_IN_RANGE, (void*)NULL, -1.0f);
        } else {
            pOneLinerSys->Inform(eOL_ENEMY_OUT_OF_RANGE, (void*)NULL, -1.0f);
        }
#endif

        Set_nearEnemyPrevious(bNearEnemy);
    }

    if (xEntGetAnimFlags(this) & 0x2000000) {
        idleAnimationTimer += dt;
    } else {
        idleAnimationTimer = 0.0f;
    }

#if INCREDIBLES
    pOneLinerSys->Inform(eOL_IDLE, idleAnimationTimer > 0.0f, -1.0f);
#endif

    Set_wasRendered(false);
    Set_wasUpdated(true);
#endif

    Update_Fall(dt);

#if INCREDIBLES
    SpeakUpdate(dt);
#endif

#if !RAT
    Update_Entity(dt);
#endif

    Update_BaseTimers(dt);
#if RAT || ROTU
    xVec3 dpos;
    dpos.Sub(frame->mat.pos, frame->oldmat.pos);
#else
    xVec3 dpos = frame->mat.pos - frame->oldmat.pos;
#endif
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

#if IN_JUL19
    if (!xSndMgrIsDialogPlaying()) {
        pOneLinerSys->PlayAudio();
    }
#elif INCREDIBLES
    if (!pOneLinerSys->SystemIsDisabled()) {
        pOneLinerSys->PlayAudio();
    }
#endif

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

#if !IN_JUL19
    Update_MiscDamage(dt);
#endif

#if ROTU
    VisuallyIdentifyUpdate(dt);

    if (playerInput.pressed.dpadUp && CURPLAYERS.size() > 1) {
        if (IsSwitchPlayerValid()) {
            S32 count = CURPLAYERS.size();
            for (S32 i = (index + 1) % count; i != index; i = (i + 1) % count) {
                if (!CURPLAYERS[i]->Get_humanPlayer()) {
                    zPad* humanPad = TakePad();
                    CURPLAYERS[i]->MakeHumanPlayer(humanPad, true);
                    MakeAIPlayer();
                    if (pUICustomHUDManager->IsHUDOn()) {
                        zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDSwitchPlayers);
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
                if (!CURPLAYERS[i]->IsHumanControlled()) {
                    okToGuard = CURPLAYERS[i]->helperAI.IsOkToGuard();
                    state = CURPLAYERS[i]->helperAI.GetCurrentState();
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

            if (i >= 0 && i < CURPLAYERS.size()) {
                CURPLAYERS[i]->helperAI.SetCurrentState(state);
            }
        }
    }
#endif

#if DEBUG || RELEASE
    AnimPhysicsDebugUpdate(dt);
#endif
}

#if DEBUG || RELEASE
void zPlayer::AnimPhysicsDebugReset()
{
    physicsDebug.debugging = false;
    physicsDebug.posCount = 0;
}

void zPlayer::AnimPhysicsDebugUpdate(F32)
{
    bool prevDebugging = physicsDebug.debugging;
    physicsDebug.debugging = (xEntGetAnimFlags(this) >> 24) & 0x1;
    if (!prevDebugging && physicsDebug.debugging) {
        physicsDebug.startPos = frame->mat.pos;
        xAnimPhysicsData* data = (xAnimPhysicsData*)((iAnimSKBHeader*)model->Anim->Single->State->Data->RawData[0])->ExtractedData;
        xMat4x3ToWorld(&physicsDebug.endPos, &frame->mat, &data->tranTable[data->tranCount - 1]);
        physicsDebug.posCount = 0;
    }
    if (physicsDebug.debugging) {
        xASSERT_DESIGN_L(2426, physicsDebug.posCount < physicsDebug.POS_COUNT_MAX,
                         "Sorry, you are trying to collect too much physics data. Increase the size of the array or don't play in slow motion or something");
        if (physicsDebug.posCount < physicsDebug.POS_COUNT_MAX) {
            xASSERT_FMT_L(2429, xfeq0( frame->dpos.x ) && xfeq0( frame->dpos.y ) && xfeq0( frame->dpos.z ),
                          "Dpos being applied in a wierd place.... It will probably get lost");
            physicsDebug.positions[physicsDebug.posCount] = frame->mat.pos;
            physicsDebug.posCount++;
        }
    }

    if (drawDebugAnim) {
        if (physicsDebug.posCount > 0) {
            xDrawSetColor(g_GREEN);
            xDrawLine(&physicsDebug.startPos, &physicsDebug.endPos);
            xDrawMarker(&physicsDebug.endPos, 0.5f, 1);
            xDrawSetColor(g_BLUE);
            for (S32 i = 1; i < physicsDebug.posCount; i++) {
                xDrawLine(physicsDebug.positions + i - 1, physicsDebug.positions + i);
            }
        }
    }
}
#endif

#if ROTU
void zPlayer::SetAIController()
{
    if (globals.enableHelperAI) {
        Set_cameraFocus(false);
        helperAI.SetPlayer(this);
        if (globals.enableHUD) {
            if (brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
                zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIFollow);
                if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                    zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Follow], eEventInvisible);
                }
            } else {
                zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROFollow);
                if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                    zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Follow], eEventInvisible);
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
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Portrait], eEventInvisible);
            }
        } else {
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Portrait], eEventInvisible);
            }
        }
    }

    Set_humanPlayer(true);

    if (!checkOnScreen || (globals.cam->get_dist_in_front(frame->mat.pos) < GetEndFadeDistance() && zPlayerIsOnScreen(frame->mat.pos))) {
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
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerMRIActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                zEntEvent(pUICustomHUDManager->iconsMRI[eHUDIcon_Portrait], eEventInvisible);
            }
        } else {
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPlayerFROActive);
            if (zUIIncrediblesGetPauseType() == PAUSE_MAINMENU) {
                zEntEvent(pUICustomHUDManager->iconsFRO[eHUDIcon_Portrait], eEventInvisible);
            }
        }
    }

    playerInput.SetHumanControl(true, newPad, NULL);
}

bool zPlayer::IsUsingLeftHUD()
{
    S32 left = zConditional_Evaluate((zConditional*)zSceneFindObject(xStrHash("UI HUD MRI LEFT COND")));
    bool first = this == CURPLAYERS[0];
    return first == left;
}

bool zPlayer::IsOkToSwitchPlayers()
{
    U32 animFlags = xEntGetAnimFlags(this);
    return !((animFlags >> 8) & 0x1) && !Get_defeated() && !Get_walkingOn();
}

bool zPlayer::IsSwitchPlayerValid()
{
    if (!pUICustomHUDManager->IsHUDOn()) {
        return false;
    }

    S32 count = CURPLAYERS.size();
    bool aiOk = false, humanOk = false;
    for (S32 i = (index + 1) % count; i != index; i = (i + 1) % count) {
        if (Get_humanPlayer() && !CURPLAYERS[i]->Get_humanPlayer()) {
            aiOk = CURPLAYERS[i]->IsOkToSwitchPlayers();
            humanOk = IsOkToSwitchPlayers();
            break;
        }

        if (!Get_humanPlayer() && CURPLAYERS[i]->Get_humanPlayer()) {
            aiOk = IsOkToSwitchPlayers();
            humanOk = CURPLAYERS[i]->IsOkToSwitchPlayers();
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
        if (CURPLAYERS[i]->IsHumanControlled() && CURPLAYERS[i]->brain_id != brain_id) {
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
#endif

void zPlayer::ReactiveAnimationCollision()
{
    zEntSimpleObj* hits[8];
    xSphere sphere;
    sphere.center = bound.sph.center;
    sphere.r = 1.0f;
    S32 hits_size = zReactiveHitTestSphere(hits, 8, sphere);
    bool react = false;
    for (S32 i = 0; i < hits_size; i++) {
#if !IN_JUL19
        if (gCheats.firePlants) {
            zReactiveDamage(*hits[i], zHS_FIRE, 1000.0f);
        }
#endif
        react |= zReactiveMoveThrough(*hits[i], reactiveAnimSpeed);
    }
    if (react) {
        ReactiveAnimationCollided();
    }
}

ReticleOrder zPlayer::GetReticleOrder(xEnt* ent) const
{
    if (reticleTarget) {
        xVec3 plyr2cam;
        xVec3Sub(&plyr2cam, &globals.cam->mat.pos, (xVec3*)&ent->model->Mat->pos);

        xVec3 plyr2ret;
        xVec3Sub(&plyr2ret, (xVec3*)&reticleTarget->model->Mat->pos, (xVec3*)&ent->model->Mat->pos);

        return xVec3Dot(&plyr2cam, &plyr2ret) <= 0.0f ? ROR_First : ROR_Last;
    }
    return ROR_None;
}

void zPlayer::Render_Reticle(xEnt*)
{
#if !ROTU
    if (reticleTarget && reticleModel) {
        iModelSetMaterialAlpha(reticleModel, 255.0f * reticleAlpha);

        F32 size = 4.0f * (1.0f - reticleAlpha) + 1.0f;
        xVec3 disp;
        xVec3Sub(&disp, (xVec3*)&reticleTarget->model->Mat->pos, &globals.cam->mat.pos);

        F32 dist = xVec3Length(&disp);
        size *= 0.2f * dist;
        if (size < 1.0f) size = 1.0f;
        F32 sn = size * isin(reticleRot);
        F32 cs = size * icos(reticleRot);
        reticleMat.up.y = size;
        reticleMat.right.x = cs;
        reticleMat.right.z = -sn;
        reticleMat.at.x = sn;
        reticleMat.at.z = cs;
        xVec3Copy(&reticleMat.pos, (xVec3*)&reticleTarget->model->Mat->pos);
        reticleMat.pos.y += reticleTarget->model->Data->boundingSphere.center.y;
        reticleMat.pos.y += reticleTarget->model->Data->boundingSphere.radius;

        if (!xModelSphereCull(iModelWorldBoundSphere(reticleModel, (RwMatrix*)&reticleMat))) {
            reticleMat.pos.y += 0.25f * size;
            iModelRender(reticleModel, (RwMatrix*)&reticleMat);
            reticleMat.pos.y -= 0.25f * size;
            reticleMat.up.y *= 1.25f;
            reticleMat.right.x *= 1.25f; reticleMat.right.z *= 1.25f;
            reticleMat.at.x *= 1.25f; reticleMat.at.z *= 1.25f;
            iModelSetMaterialAlpha(reticleModel, 127.0f * reticleAlpha);
            iModelRender(reticleModel, (RwMatrix*)&reticleMat);
            reticleMat.up.y *= 0.8f;
            reticleMat.right.x *= 0.8f; reticleMat.right.z *= 0.8f;
            reticleMat.at.x *= 0.8f; reticleMat.at.z *= 0.8f;
            iModelSetMaterialAlpha(reticleModel, 255.0f * reticleAlpha);
        }

        reticleMat.up.y = -size;
        reticleMat.right.x = -reticleMat.right.x;
        reticleMat.at.x = -reticleMat.at.x;
        reticleMat.pos.y -= 2.0f * reticleTarget->model->Data->boundingSphere.radius;

        if (!xModelSphereCull(iModelWorldBoundSphere(reticleModel, (RwMatrix*)&reticleMat))) {
            reticleMat.pos.y -= 0.25f * size;
            iModelRender(reticleModel, (RwMatrix*)&reticleMat);
            reticleMat.pos.y += 0.25f * size;
            reticleMat.up.y *= 1.25f;
            reticleMat.right.x *= 1.25f; reticleMat.right.z *= 1.25f;
            reticleMat.at.x *= 1.25f; reticleMat.at.z *= 1.25f;
            iModelSetMaterialAlpha(reticleModel, 127.0f * reticleAlpha);
            iModelRender(reticleModel, (RwMatrix*)&reticleMat);
            reticleMat.up.y *= 0.8f;
        }
        reticleMat.up.y = 1.0f;
    }
#endif
}

// UNUSED (reconstruction)
U32 zPlayer::DepenQuery(xEnt* p, xEnt*, xScene*, F32, xCollis* coll)
{
    if (((zPlayer*)p)->CanTakeDamage()) {
        xSurface* surf = zSurfaceGetSurface(coll);
        if (surf && surf->state == 0) {
            zSurfaceProps* prop = (zSurfaceProps*)surf->moprops;
            if (prop && prop->asset) {
                switch (prop->asset->game_damage_type) {
                case 0:
                    return 1;
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                    if (prop->asset->game_damage_flags & 0x1) {
                        return 0;
                    }
                    break;
                }
            }
        }
    }

    return 1;
}

void zPlayer::CalcAnimSpeed(F32 mag, F32* animspeeds)
{
    if (!animspeeds[0])
        return;
    mag /= animspeeds[0];
    if (mag < animspeeds[1]) mag = animspeeds[1];
    else if (mag > animspeeds[2]) mag = animspeeds[2];
    model->Anim->Single->CurrentSpeed = mag * model->Anim->Single->State->Speed;
}

void zPlayer::InitHitSoundsMap()
{
    U32 assetID = asset->modelInfoID;
    hitSoundsMap = (U32*)xMEMALLOC_L(zHS_COUNT * sizeof(U32), 0, eMemMgrTag_Audio, 0, 2607);

    for (S32 i = 0; i < zHS_COUNT; i++)
        hitSoundsMap[i] = 0;

    U16 size;
    xModelAssetParam* param = zEntGetModelParams(assetID, &size);
    while (param) {
        S32 idx = getSourceCCIdx(param->HashID);
        if (idx > -1) {
            hitSoundsMap[idx] = xStrHash((char*)param->String);
        }
        param = zParamGetNext(param, &size);
    }
}

xAnimTable* zPlayer::CreateAnimTable()
{
    xAnimTable* table = xAnimTableNew("Player", 3);

    AddStates(table);
#if RAT
    actionManager.AddTransitions(table);
#else
    AddTransitions(table);
#endif

    return table;
}

#if DEBUG || RELEASE
const char* zPlayer::BUTTON_NAMES[BUTTON_COUNT] = {
    "{i:text_button_small_01}",
    "{i:text_button_small_04}",
    "{i:text_button_small_03}",
    "{i:text_button_small_02}",
    "L1",
    "L2",
    "R1",
    "R2",
    "D-Pad Up",
    "D-Pad Down",
    "D-Pad Left",
    "D-Pad Right"
};

U32 zPlayer::BUTTON_DEFINITIONS[BUTTON_COUNT] = {
    k_XPAD_A,
    k_XPAD_B,
    k_XPAD_C,
    k_XPAD_D,
    k_XPAD_L1,
    k_XPAD_L2,
    k_XPAD_R1,
    k_XPAD_R2,
    k_XPAD_UP,
    k_XPAD_DOWN,
    k_XPAD_LEFT,
    k_XPAD_RIGHT
};
#endif

S32 zPlayer::GetCollisionSpheres(const xSphere** sphereArray)
{
    xASSERT_L(2669, numExtraSpheres >= 0 || numExtraSpheres <= MAX_EXTRA_SPHERES);

#if RAT
    S32 sphereCount = 0;
    if (Get_useBaseSphere()) {
        sphereArray[sphereCount] = &bound.sph;
        sphereCount++;
    }

    for (S32 i = 0; i < numExtraSpheres; i++, sphereCount++) {
        sphereArray[sphereCount] = &extraSpheres[i];
    }
    return sphereCount;
#else
    sphereArray[0] = &bound.sph;
#if INCREDIBLES
    if (xEntGetAnimFlags(this) & 0x200) {
        return 1;
    }
#endif

    for (S32 i = 0; i < numExtraSpheres; i++) {
        sphereArray[i + 1] = &extraSpheres[i];
    }

    return numExtraSpheres + 1;
#endif
}

void zPlayer::QuickCullMergeExtraSpheres()
{
    xQCData qcd;

    for (S32 i = 0; i < numExtraSpheres; i++) {
        xQuickCullForSphere(&qcd, &extraSpheres[i]);
        xQuickCullMerge(&bound.qcd, &bound.qcd, &qcd);
    }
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

#if ROTU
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
#endif
}

void zPlayer::Collide(xScene*, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold)
{
    if (!CollisionOn()) {
        Clear_floor_collision();
        return;
    }

    U32 animUserFlag = xEntGetAnimFlags(this);
#if RAT || ROTU
    if (IsCheating())
        return;
#else
    if (globals.player.bCheatMode)
        return;
#endif
    collisionFlags = 0;
    floor_distance = 0.0f;
    bool last_floor_collision = Get_floor_collision();
    Clear_floor_collision();
    floor_entity = NULL;
    floor_jsp = NULL;
    floor_bspTriangle = NULL;
    floor_oid = 0;
    floor_surface = &zSurfaceGetDefault();

    xSphere* player_spheres[MAX_EXTRA_SPHERES + 1];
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
#if IN_JUL19
    ComputeDepenetration((const xSphere**)player_spheres, numCollisionSpheres, dt, frame->getDpos(), depenetration);
#else
    ComputeDepenetration((const xSphere**)player_spheres, numCollisionSpheres, frame->getDpos(),
                         depenetration);
#endif

    AdjustDepenetration(depenetration, dt);

    xFIX_NAN_VEC3_L(2874, frame->dpos);

#if RAT || ROTU
#if DEBUG
    static bool debug_apply_depen = true;
    if (debug_apply_depen == true)
#endif
    {
        xVec3Add(frame->setDpos(), depenetration);
    }
#else
#if IN_JUL19
    static bool apply_depen = true;
#else
    static bool debug_apply_depen = true;
    bool apply_depen = debug_apply_depen;
    if (model->Anim->Single->State->ID == HASH_SwimReach01 || model->Anim->Single->State->ID == HASH_SwimPullUp01) {
        apply_depen = false;
    }
#endif

    if (apply_depen == true) {
        xVec3Add(frame->setDpos(), depenetration);
    }
#endif

    xFIX_NAN_VEC3_L(2885, frame->dpos);

    if (!CollisionOn()) {
        return;
    }

#if RAT
    if (Get_settlePass()) {
        CollideSettle(last_floor_collision, dt, settle_rate, max_settle_amount, ground_threshold);
    }
#else
    CollideSettle(last_floor_collision, dt, settle_rate, max_settle_amount, ground_threshold);
#endif

    if (Get_floor_collision()) {
        floor_collision_timer = 0.05f;
#if !RAT
        if (GetJump() && GetJump()->State()) {
            SetJump(NULL);
        }
#endif
    } else {
        floor_normal.assign(0.0f, 1.0f, 0.0f);
    }
}

void zPlayer::CollideSettle(bool on_ground_last_frame, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold)
{
#if RAT || ROTU
    xVec3 start, end;

    start.Add(bound.sph.center, frame->getDpos());
    end.AddScale(start, frame->mat.up, -settle_rate * dt);

    xSweptSphere sws(start, end, bound.sph.r, 0);

    U32 collide_flags;
    if (!FindShortestCollision(sws, collide_flags, 0, false)) {
        return;
    }
#else
    xVec3 start = bound.sph.center + frame->getDpos();
    xVec3 end = start - frame->mat.up * settle_rate * dt;

    xSweptSphere sws(start, end, bound.sph.r);

    U32 collide_flags;
    if (!FindShortestCollision(sws, collide_flags, 0)) {
        return;
    }
#endif

    xSweptSphereGetResults(&sws);
    xASSERT_L(2944, sws.curdist >= 0.0f);
    if (sws.curdist < 0.0f) sws.curdist = 0.0f;

    if (sws.curdist < 0.001f && sws.worldNormal.y < 0.8f) {
        F32 radius_shrink = 0.5f * bound.sph.r;

        xVec3 small_start = start;
        small_start.y -= radius_shrink;
        xVec3 small_end = small_start;
        small_end.y -= 0.01f;
#if RAT || ROTU
        xSweptSphere small_sws(small_start, small_end, bound.sph.r - radius_shrink, 0);

        U32 small_collide_flags;
        if (FindShortestCollision(small_sws, small_collide_flags, 0, false) == true) {
#else
        xSweptSphere small_sws(small_start, small_end, bound.sph.r - radius_shrink);

        U32 small_collide_flags;
        if (FindShortestCollision(small_sws, small_collide_flags, 0) == true) {
#endif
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
#if !IN_JUL19
#if RAT
                if (floor_entity && ((zINPC::IsNPCEntity(floor_entity) && zINPC::PushOffPlayer(floor_entity)) ||
                                     floor_entity->baseType == eBaseTypePlayer)) {
#elif ROTU
                if (floor_entity && (floor_entity->baseType == eBaseTypeNPC || floor_entity->baseType == eBaseTypePlayer)) {
#else
                if (floor_entity && floor_entity->baseType == eBaseTypeNPC) {
#endif
                    Set_floor_is_npc();
                } else {
                    Clear_floor_is_npc();
                }
#endif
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
#if RAT || ROTU
        frame->setDpos().AddScale(frame->mat.up, -settle_amount);
#else
        frame->setDpos() -= frame->mat.up * settle_amount;
#endif
        floor_distance = sws.curdist - settle_amount;
        Set_floor_collision();
        if (sws.type == exCOLLIDESPHEREHITTYPE_INTERIOR) {
            Set_floor_interior();
        } else {
            Clear_floor_interior();
        }
        floor_entity = (xEnt*)sws.optr;
#if !IN_JUL19
#if RAT
        if (floor_entity && ((zINPC::IsNPCEntity(floor_entity) && zINPC::PushOffPlayer(floor_entity)) ||
                             floor_entity->baseType == eBaseTypePlayer)) {
#elif ROTU
        if (floor_entity && (floor_entity->baseType == eBaseTypeNPC || floor_entity->baseType == eBaseTypePlayer)) {
#else
        if (floor_entity && floor_entity->baseType == eBaseTypeNPC) {
#endif
            Set_floor_is_npc();
        } else {
            Clear_floor_is_npc();
        }
#endif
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
#if RAT
    return !IsJumping() && !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY);
#else
    return !GetJump() && !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY);
#endif
}

F32 zPlayer::InitialDepenetrationVelocity()
{
    if (drv.driver) {
        return 10.0f;
    }

    return 2.0f;
}

void zPlayer::AdjustDepenetration(xVec3& depenetration, F32 dt)
{
    F32 wanted_depen_magnitude = normalize(depenetration);

    if (0.0f == wanted_depen_magnitude) {
        depenetration_velocity = -1.0f;
        return;
    }

    if (-1.0f == depenetration_velocity) {
        depenetration_velocity = InitialDepenetrationVelocity();
    }

#if RAT || ROTU || IN_JUL19
    F32 max_depenetration = 0.5f * (dt * (0.5f * dt)) + depenetration_velocity * dt;
#else
    F32 max_depenetration = HUGE;
#endif

    if (max_depenetration >= wanted_depen_magnitude) {
        xVec3ScaleC(depenetration, wanted_depen_magnitude);
        depenetration_velocity = -1.0f;
        return;
    }

    depenetration_velocity += 0.5f * dt;
    xVec3ScaleC(depenetration, max_depenetration);
    xFIX_NAN_VEC3_L(3180, depenetration);
}

#if IN_JUL19
void zPlayer::ComputeDepenetration(const xSphere** spheres, S32 num_spheres, F32, const xVec3 initial_disp, xVec3& dpos)
#else
void zPlayer::ComputeDepenetration(const xSphere** spheres, S32 num_spheres, const xVec3 initial_disp, xVec3& dpos)
#endif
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

#if RAT || ROTU
        FindStaticCollisions(spheres, num_spheres, initial_disp, valid_dpen);
#else
        for (S32 cur_sphere = 0; cur_sphere < num_spheres; cur_sphere++) {
            xSphere sphere;
            xVec3Add(sphere.center, spheres[cur_sphere]->center, initial_disp);
            xVec3Add(sphere.center, valid_dpen);
            sphere.r = spheres[cur_sphere]->r;
            FindStaticCollisions(sphere);
        }
#endif

#if ROTU
        if (num_spheres > 0 && Get_navMeshCollision()) {
            zMeshPosition position(currentMeshPos);
            currentMeshPos.UpdatePositionAutoY(spheres[0]->center, ePlayerJumpVolume);
            zMeshCollisionFindEdgePenetrations(position, spheres[0]->r, collis);
        }
#endif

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

#if RAT || ROTU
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

#if CRASH_SUPPORT
    // Crash Bandicoot scenery is environment too
    gGoolCollideEntity = (xEnt*)this; // Crash scenery and GOOL objects
    if (last_hit_dist > EPSILON && zGoolSweptSphereToScenery(&sws)) {
        hit = true;
        UpdateSWSCollision(sws, 0x1, collisionFlags, last_hit_dist);
    }
    gGoolCollideEntity = NULL;
#endif

#if RAT
#line 3989
    if (last_hit_dist > EPSILON && CollideWithNPC() &&
        xSweptSphereToNPC(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
#else
    if (last_hit_dist > EPSILON && !Get_noStandFloorEnts() &&
        xSweptSphereToNPC(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
#endif
#line 3995
        hit = true;
        UpdateSWSCollision(sws, 0x2, collisionFlags, last_hit_dist);
    }

#if RAT
    if (last_hit_dist > EPSILON && xSweptSphereToPlayer(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
#else
    if (last_hit_dist > EPSILON && !Get_noStandFloorEnts() &&
        xSweptSphereToPlayer(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
#endif
        hit = true;
        UpdateSWSCollision(sws, 0x20, collisionFlags, last_hit_dist);
    }

#if ROTU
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
#endif

    return hit;
}
#else
bool zPlayer::FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby)
{
    bool hit = false;
    F32 last_hit_dist = sws.curdist;
    collisionFlags = 0;

    if (last_hit_dist > EPSILON && xSweptSphereToStatDyn(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
        hit = true;
        if (sws.curdist < 0.0f) sws.curdist = 0.0f;
        last_hit_dist = sws.curdist;
        collisionFlags = zPLAYER_COLLISION_STATDYN;
    }

    if (last_hit_dist > EPSILON && xSweptSphereToEnv(&sws, xglobals->sceneCur->env)) {
        hit = true;
        if (sws.curdist < last_hit_dist) {
            collisionFlags = zPLAYER_COLLISION_ENV;
            last_hit_dist = sws.curdist;
        } else {
            collisionFlags |= zPLAYER_COLLISION_ENV;
        }
    }

    if (last_hit_dist > EPSILON && xSweptSphereToNPC(&sws, xglobals->sceneCur, this, k_XENT_COLLTYPE_PC, penby)) {
        hit = true;
        if (sws.curdist < 0.0f) sws.curdist = 0.0f;
        if (sws.curdist < last_hit_dist) {
            collisionFlags = zPLAYER_COLLISION_NPC;
        } else {
            collisionFlags |= zPLAYER_COLLISION_NPC;
        }
    }

    return hit;
}
#endif
#line 4084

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
#if RAT || ROTU
        xSweptSpherePrepare(best_sws, start, dir, dist, spheres[i]->r, 0);

        U32 collisionFlags;
        S32 penby = (Get_navMeshCollision() ? k_XENT_COLLTYPE_INHIBIT : 0) | k_XENT_COLLTYPE_PC;
        if (!FindShortestCollision(best_sws, collisionFlags, penby, i == 0)) {
            continue;
        }
#else
        xSweptSpherePrepare(best_sws, start, dir, dist, spheres[i]->r);

        U32 collisionFlags;
#if IN_JUL19
        if (!FindShortestCollision(best_sws, collisionFlags, 0)) {
            continue;
        }
#else
        if (!FindShortestCollision(best_sws, collisionFlags, k_XENT_COLLTYPE_PC)) {
            continue;
        }
#endif
#endif

        results.sphereIndex = i;
        results.collidingSphereRadius = spheres[i]->r;
        dist = best_sws.curdist;

        for (i++; i < num_spheres && dist > 1e-6f; i++) {
            xVec3Add(start, spheres[i]->center, initial_disp);

            xSweptSphere new_sws;
#if RAT || ROTU
            xSweptSpherePrepare(new_sws, start, dir, dist, spheres[i]->r, 0);

            U32 new_collisionFlags;
            if (!FindShortestCollision(new_sws, new_collisionFlags, k_XENT_COLLTYPE_PC, false)) {
                continue;
            }
#else
            xSweptSpherePrepare(new_sws, start, dir, dist, spheres[i]->r);

            U32 new_collisionFlags;
#if IN_JUL19
            if (!FindShortestCollision(new_sws, new_collisionFlags, 0)) {
                continue;
            }
#else
            if (!FindShortestCollision(new_sws, new_collisionFlags, k_XENT_COLLTYPE_PC)) {
                continue;
            }
#endif
#endif

            xMemoryCopyUpA32(&best_sws, &new_sws, sizeof(xSweptSphere));

            if (new_sws.curdist < dist) {
                collisionFlags = new_collisionFlags;
#if INCREDIBLES
                xMemoryCopyUpA32(&best_sws, &new_sws, sizeof(xSweptSphere));
#endif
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
#if RAT || ROTU
    if (scene_collide.sphereIndex == 0 && scene_collide.normal.y > 0.7f) {
#else
    if (scene_collide.normal.y > 0.7f) {
#endif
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
#if !IN_JUL19
#if RAT
        if (floor_entity && ((zINPC::IsNPCEntity(floor_entity) && zINPC::PushOffPlayer(floor_entity)) ||
                             floor_entity->baseType == eBaseTypePlayer)) {
#elif ROTU
        if (floor_entity && (floor_entity->baseType == eBaseTypeNPC || floor_entity->baseType == eBaseTypePlayer)) {
#else
        if (floor_entity && floor_entity->baseType == eBaseTypeNPC) {
#endif
            Set_floor_is_npc();
        } else {
            Clear_floor_is_npc();
        }
#endif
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
} // namespace

void zPlayer::SweptSphereCollideComputeResponse(S32 stuck_collisions, SphereCollisionResults* scene_collide, S32 depth, const xVec3& current_dir, xVec3& remaining_dpos)
{
    xASSERT_L(3643, remaining_dpos.length2() < 1e8f);

    xVec3 naive_response = remaining_dpos;
    S32 partner_offset;
    xVec3 combination;
#if RAT || ROTU
    CollisionResponse(current_dir, scene_collide[depth], naive_response);
#else
    if (!CollisionResponse(current_dir, scene_collide[depth], naive_response)) {
        Clear_collisionOn();
        return;
    }
#endif

    Set_collisionOn();

    if (stuck_collisions == 1) {
        xASSERT_L(3659, naive_response.length2() < 1e8f);
        remaining_dpos = naive_response;
        return;
    }

    if (CheckNaiveResponseWorks(stuck_collisions, scene_collide, depth, naive_response) == true) {
        xASSERT_L(3713, naive_response.length2() < 1e8f);
        remaining_dpos = naive_response;
        return;
    }

    if (stuck_collisions == 2) {
        combine_two_normals(scene_collide[depth].normal, scene_collide[depth - 1].normal, remaining_dpos, remaining_dpos);
        xASSERT_L(3725, remaining_dpos.length2() < 1e8f);
        return;
    }

    for (partner_offset = 1; partner_offset < stuck_collisions; partner_offset++)
        if (combine_two_normals(scene_collide[depth].normal, scene_collide[depth - partner_offset].normal, remaining_dpos, combination)) {
            if (CheckCombinationResponseWorks(stuck_collisions, scene_collide, depth, partner_offset, combination) == true) {
                xASSERT_L(3745, combination.length2() < 1e8f);
                remaining_dpos = combination;
                return;
            }
        }

    xVec3Init(remaining_dpos, 0.0f, 0.0f, 0.0f);

#if DEBUG
    if (0) {
        for (S32 i = 0; i < depth; i++) {
            xVec3Add(&combination, &scene_collide[i].contact, &scene_collide[i].normal);
            xDrawLine(&scene_collide[i].contact, &combination);
            xDrawLine(&scene_collide[i].contact, &scene_collide[depth].contact);
        }
    }
#endif
}

void zPlayer::SweptSphereCollide(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, xVec3& dpos)
{
    xFIX_NAN_VEC3_L(3775, dpos);

    xVec3 valid_dpos = { 0.0f, 0.0f, 0.0f };

    xVec3 full_initial_disp = initial_disp;

    xVec3 originalDpos = dpos;

    xVec3 original_desired_dir = dpos;
    F32 remaining_dist = normalize(original_desired_dir);

    xVec3 current_dir = original_desired_dir;
    F32 current_dist = remaining_dist;

    SphereCollisionResults scene_collide[MAX_COLLISION_DEPTH];

    S32 stuck_collisions = 0;

    S32 depth = 0;
    while (current_dist > 0.0001f &&
           FindShortestCollision(spheres, num_spheres, full_initial_disp, current_dir, current_dist, scene_collide[depth]) == true) {
        xFIX_NAN_ELEM_L(3814, scene_collide[depth].dist);

        if (scene_collide[depth].dist < 0.0f) scene_collide[depth].dist = 0.0f; else if (scene_collide[depth].dist > current_dist) scene_collide[depth].dist = current_dist;

        SweptSphereCollideCheckFloor(scene_collide[depth]);

#if RAT || ROTU
        valid_dpos.AddScale(current_dir, scene_collide[depth].dist);
#else
        xVec3AddScaled(valid_dpos, current_dir, scene_collide[depth].dist);
#endif
        xFIX_NAN_VEC3_L(3825, valid_dpos);

        if (depth >= MAX_COLLISION_DEPTH - 1) {
            dpos = valid_dpos;
            return;
        }

        remaining_dist *= 1.0f - scene_collide[depth].dist / current_dist;

        xVec3 remaining_dpos;
        xVec3SMul(remaining_dpos, original_desired_dir, remaining_dist);

        if (scene_collide[depth].dist > 0.0001f) {
            stuck_collisions = 1;
        } else {
            stuck_collisions++;
        }

        SweptSphereCollideComputeResponse(stuck_collisions, scene_collide, depth, current_dir, remaining_dpos);
        xFIX_NAN_VEC3_L(3859, remaining_dpos);

        current_dir = remaining_dpos;
        current_dist = normalize(current_dir);
        xASSERT_FMT_L(3864, current_dist < 1000.0f, "current_dist is too large. This probably means there has been an error. Possibly an unnormalized normal caused this");

        collisionFlags |= scene_collide[depth].collisionFlags;

        RegisterCollision(scene_collide[depth]);

        xVec3Add(full_initial_disp, initial_disp, valid_dpos);

        if (!CollisionOn()) {
            break;
        }

        depth++;
    }

    xFIX_NAN_VEC3_L(3887, dpos);
    xFIX_NAN_VEC3_L(3888, valid_dpos);
    xFIX_NAN_VEC3_L(3889, current_dir);
    xFIX_NAN_ELEM_L(3890, current_dist);
    xVEC3ADDSCALEDFN(dpos, valid_dpos, current_dir, current_dist);
    xFIX_NAN_VEC3_L(3892, dpos);
}

#if RAT
bool zPlayer::CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos)
{
    return actionManager.CollisionResponse(currentDir, sceneCollide, responseDpos);
}

bool zPlayer::DefaultCollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos)
#else
bool zPlayer::CollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos)
#endif
{
#if RAT || ROTU
    if (scene_collide.collisionFlags & 0x80) {
        zPlayerConstrainer::FarWallCollisionResponse(current_dir, scene_collide, response_dpos);
    } else {
        response_dpos.AddScale(scene_collide.normal, -response_dpos.dot(scene_collide.normal));
    }
#else
    xVec3AddScaled(response_dpos, scene_collide.normal, -response_dpos.dot(scene_collide.normal));
#endif
    return true;
}

#if ROTU
S32 zPlayer::IShouldMoveAwayFrom(zPlayer* other)
{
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
#endif

namespace
{
    class depenetrate_callback
    {
        const xSphere* sphere;
        xCollis* coll;
        U8& index;
        U8& start_index;
        U8& end_index;
#if RAT || ROTU
        bool check_inhibit;
#endif

    public:
#if RAT || ROTU
        depenetrate_callback(const xSphere& sphere, xCollis* coll, U8& index, U8& start_index, U8& end_index, bool check_inhibit)
            : sphere(&sphere), coll(coll), index(index), start_index(start_index), end_index(end_index), check_inhibit(check_inhibit) {}
#else
        depenetrate_callback(const xSphere& sphere, xCollis* coll, U8& index, U8& start_index, U8& end_index)
            : sphere(&sphere), coll(coll), index(index), start_index(start_index), end_index(end_index) {}
#endif

        bool operator()(xEnt& ent)
        {
            if (index >= k_XENT_MAX_COLL) {
                return false;
            }
#if RAT || ROTU
            if (ent.baseType == eBaseTypePlayer) {
                return true;
            }
            if (!(ent.chkby & ent.penby & k_XENT_COLLTYPE_PC) &&
                (!check_inhibit || !(ent.chkby & ent.penby & k_XENT_COLLTYPE_INHIBIT))) {
                return true;
            }
#else
            if (ent.baseType == eBaseTypePlayer || !(ent.chkby & ent.penby & k_XENT_COLLTYPE_PC)) {
                return true;
            }
#endif

            coll[index].flags = k_HIT_CALC_ALL;
            xSphereHitsBound(sphere, &ent.bound, &coll[index]);
            if (!(coll[index].flags & k_HIT_IT)) {
                return true;
            }
            if (ent.collLev == k_XENT_COLLLEV_MODEL) {
                coll[index].flags = k_HIT_CALC_ALL;

#if IN_JUL19
                xSphereHitsModel(sphere, ent.model, &coll[index]);
#else
                xModelInstance* collmod = ent.collModel ? ent.collModel : ent.model;
#if RAT || ROTU
                if (xModelIsPreinstanced(collmod)) {
                    xASSERT_DESIGN_L(3952, !xModelIsPreinstanced(collmod),
                                     "xSweptSphereToEnt: Entity is using pre-instanced model: %s", xSTAssetNameOrID(ent.id));
                    return false;
                }
#endif

                xSphereHitsModel(sphere, collmod, &coll[index]);
#endif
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

#if RAT || ROTU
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

        ncolls = xSphereHitsEnv3(&envSphere, xglobals->sceneCur->env, collisionRecords.colls,
                                 k_XENT_MAX_COLL - collis->idx, M_PI_4);

        for (i = 0; i < ncolls; i++) {
            collis->colls[collis->idx + i] = collisionRecords.colls[i];
        }
        collis->idx = collis->idx + ncolls;

#if CRASH_SUPPORT
        // Crash Bandicoot scenery the sphere is inside of
        if (collis->idx < k_XENT_MAX_COLL) {
            gGoolCollideEntity = (xEnt*)this;
            collis->idx += zGoolCollideSphere(&envSphere, NULL, &collis->colls[collis->idx], k_XENT_MAX_COLL - collis->idx);
            gGoolCollideEntity = NULL;
        }
#endif
#line 4563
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

#if ROTU
    if (!IsPunching() && !IsInteractioning()) {
#endif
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
#if ROTU
    }
#endif

#if RAT
    if (Get_defeated()) {
#else
    if (IsInteractioning()) {
#endif
        return;
    }
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
#if RAT
        if (CURPLAYERS[i] == this) {
#else
        if (CURPLAYERS[i] == this || !IShouldMoveAwayFrom(CURPLAYERS[i])) {
#endif
            continue;
        }

        xSphere* extraSpheres[MAX_EXTRA_SPHERES];
        S32 numOtherPlayerSpheres = CURPLAYERS[i]->GetCollisionSpheres((const xSphere**)extraSpheres);

        for (curSphere = 0; curSphere < numSpheres; curSphere++) {
            xSphere sphere;
            xVec3Add(sphere.center, spheres[curSphere]->center, initialDisplacement);
            xVec3Add(sphere.center, validDepenetration);
            sphere.r = spheres[curSphere]->r;
#if ROTU
            if (IShouldMoveAwayFrom(CURPLAYERS[i])) {
                sphere.r *= 1.7f;
            }
#endif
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
#else
void zPlayer::FindStaticCollisions(const xSphere& sphere)
{
    xCollis* coll = &collis->colls[collis->idx];
    coll->flags = k_HIT_CALC_ALL;

    U8 ncolls = xSphereHitsEnv3(&sphere, xglobals->sceneCur->env, coll, k_XENT_MAX_COLL - collis->idx, M_PI_4);
    collis->env_sidx = collis->idx;
    collis->env_eidx = collis->idx = collis->idx + ncolls;

    xBound tempBound;
    tempBound.type = k_XBOUNDTYPE_SPHERE;
    xQuickCullForSphere(&tempBound.qcd, &sphere);
    tempBound.sph = sphere;

    depenetrate_callback static_callback(sphere, collis->colls, collis->idx, collis->stat_sidx, collis->stat_eidx);

    xGridCheckBound(colls_grid, tempBound, tempBound.qcd, static_callback);
    xGridCheckBound(colls_oso_grid, tempBound, tempBound.qcd, static_callback);

    depenetrate_callback npc_callback(sphere, collis->colls, collis->idx, collis->npc_sidx, collis->npc_eidx);

    xGridCheckBound(npcs_grid, tempBound, tempBound.qcd, npc_callback);
}
#endif
#line 4677

bool zPlayer::IsNearLedgeNow() const
{
    if (!IsFloorColliding()) {
        return false;
    }

    xVec3 pos = frame->mat.pos;
    pos.y += LEDGE_UP_BIAS;

    xVec3 dir = frame->mat.at;
    xVec3SMul(&dir, &dir, LEDGE_FORWARD_BIAS);
    xVec3Add(&pos, &pos, &dir);

    xRay3 ray;
    ray.origin = pos;
    ray.dir.assign(0.0f, -1.0f, 0.0f);
    ray.max_t = LEDGE_UP_BIAS + LEDGE_DOWN_BIAS;
    ray.min_t = 0.0f;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

    xCollis ctc;
    ctc.flags = 0;
    xRayHitsScene(xglobals->sceneCur, &ray, &ctc);
    return (ctc.flags & k_HIT_IT) == 0;
}

#if INCREDIBLES
void zPlayer::TranslateMovement()
{
    if (globals.pad0->on & k_XPAD_LEFT) {
        globals.pad0->analog1.x = -globals.player.g.AnalogMax;
    } else if (globals.pad0->on & k_XPAD_RIGHT) {
        globals.pad0->analog1.x = globals.player.g.AnalogMax;
    }

    if (globals.pad0->on & k_XPAD_UP) {
        globals.pad0->analog1.y = -globals.player.g.AnalogMax;
    } else if (globals.pad0->on & k_XPAD_DOWN) {
        globals.pad0->analog1.y = globals.player.g.AnalogMax;
    }
}
#endif

void zPlayer::mblur_setup()
{
    mblur = xMEMNEW(eMemMgrTag_MotionBlur) mblur_data;
    mblur->blur.create();
    mblur_set_default_config();
}

void zPlayer::mblur_reset()
{
    mblur->blur.deactivate();
}

bool zPlayer::mblur_active() const
{
    return mblur->blur.active();
}

bool zPlayer::mblur_activate(F32 lifetime, F32 alpha)
{
    if (tweak::blur::override)
        return false;
    xModelInstance* blur_model = GetLorezModel();
#if !IN_JUL19
    xModelSetLightKit(blur_model, GetHirezModel()->LightKit, 0.0f);
#endif
    if (blur_model == NULL)
        blur_model = model;
    return mblur->blur.activate(lifetime, alpha, mblur->cfg, blur_model);
}

void zPlayer::mblur_deactivate()
{
    if (!tweak::blur::override)
        mblur->blur.deactivate();
}

void zPlayer::mblur_update(F32)
{
#if RAT
    if (tweak::blur::override) {
        mblur_refresh_test();
    }
#endif
    if (mblur->blur.active()) {
        if (!mblur->blur.visible()) {
            mblur->blur.deactivate();
            return;
        }

        xVec3 center;
#if RAT || ROTU
        mblur_get_center(center);
#else
        zCombat* combat = zCombatGetFrom(this);
        if (combat)
            center = combat->bounds.nodes[0].sphere.center;
        else
            center = *xEntGetCenter(this);
#endif

        if (lorezModel && model != lorezModel) {
            lorezModel->animBound = model->animBound;
            lorezModel->combinedAnimBound = model->combinedAnimBound;
        }

        mblur->blur.move(center);
    }
}

void zPlayer::mblur_get_center(xVec3& center)
{
    zCombat* combat = zCombatGetFrom(this);
    if (combat)
        center = combat->bounds.nodes[0].sphere.center;
    else
        center = *xEntGetCenter(this);
}

void zPlayer::mblur_set_default_config()
{
    mblur->cfg.flags = 0;
    mblur->cfg.radius = tweak::blur::radius;
    mblur->cfg.color_red = tweak::blur::color_red;
    mblur->cfg.color_green = tweak::blur::color_green;
    mblur->cfg.color_blue = tweak::blur::color_blue;
    mblur->cfg.color_alpha = tweak::blur::color_alpha;
    mblur->cfg.card_dist = tweak::blur::card_dist;
    mblur->cfg.zbias = tweak::blur::zbias;
    mblur->cfg.max_card_renders = tweak::blur::max_card_renders;
    if (mblur->blur.active())
        mblur->blur.set_config(mblur->cfg);
}

#if !ROTU
void zPlayer::mblur_set_config(F32 radius, F32 color_red, F32 color_green, F32 color_blue, F32 color_alpha, F32 card_dist,
                               F32 zbias, S32 max_card_renders)
{
    if (tweak::blur::override) {
        return;
    }
    mblur->cfg.flags = 0;
    mblur->cfg.radius = radius;
    mblur->cfg.color_red = color_red;
    mblur->cfg.color_green = color_green;
    mblur->cfg.color_blue = color_blue;
    mblur->cfg.color_alpha = color_alpha;
    mblur->cfg.card_dist = card_dist;
    mblur->cfg.zbias = zbias;
    mblur->cfg.max_card_renders = max_card_renders;
    if (mblur->blur.active())
        mblur->blur.set_config(mblur->cfg);
}
#endif

void zPlayer::mblur_set_lifetime(F32 value, F32 time)
{
    if (!tweak::blur::override)
        mblur->blur.set_lifetime(value, time);
}

F32 zPlayer::mblur_get_lifetime_goal() const
{
    return mblur->blur.get_lifetime_goal();
}

void zPlayer::mblur_set_alpha(F32 value, F32 time)
{
    if (!tweak::blur::override)
        mblur->blur.set_alpha(value, time);
}

F32 zPlayer::mblur_get_alpha_goal() const
{
    return mblur->blur.get_alpha_goal();
}

#if RAT
void zPlayer::mblur_refresh_test()
{
#if DEBUG || RELEASE
    if (tweak::blur::active && !mblur->blur.active()) {
        xModelInstance* blur_model = GetLorezModel();
        if (!blur_model)
            blur_model = model;
        mblur->blur.activate(tweak::blur::lifetime, 1.0f, mblur->cfg, blur_model);
    } else if (!tweak::blur::active && mblur->blur.active()) {
        mblur->blur.deactivate();
    } else if (tweak::blur::active) {
        mblur->blur.set_lifetime(tweak::blur::lifetime, 0.0f);
    }

    mblur_set_default_config();
#endif
}
#endif

#if RAT || ROTU
void zPlayer::NPCAttackerAddPrvt(zNPC::zNPCCommon* addAttacker, S32 listIdx)
{
    xASSERT_L(4359, npcAttacker[ listIdx ].npcAttackerTotal < zPLAYER_MAX_ATTACKERS);

    S32 idx = npcAttacker[listIdx].npcAttackerTotal;
    npcAttacker[listIdx].npcAttackerTotal++;
    npcAttacker[listIdx].npcAttacker[idx] = addAttacker;
}

zNPC::zNPCCommon* zPlayer::NPCAttackerGet(ezNPCAttackerType inType, S32 idx)
{
    xASSERT(idx >= 0 && idx < npcAttacker[ inType ].npcAttackerTotal);

    return npcAttacker[inType].npcAttacker[idx];
}

void zPlayer::NPCAttackerAdd(zNPC::zNPCCommon* addAttacker)
{
    if (addAttacker->HasRangeWeapon()) {
        NPCAttackerAddPrvt(addAttacker, ezNPCAT_Range);
    } else {
        NPCAttackerAddPrvt(addAttacker, ezNPCAT_Melee);
    }

    NPCAttackerAddPrvt(addAttacker, ezNPCAT_All);
}

void zPlayer::NPCAttackerReset()
{
    for (S32 i = 0; i < ezNPCAT_Total; i++) {
        npcAttacker[i].npcAttackerTotalLastFrame = npcAttacker[i].npcAttackerTotal;
        npcAttacker[i].npcAttackerTotal = 0;
    }
}

S32 zPlayer::NPCAttackerGetTotal(ezNPCAttackerType inType)
{
    return npcAttacker[inType].npcAttackerTotal;
}

S32 zPlayer::NPCAttackerGetTotalForAll(ezNPCAttackerType inType)
{
    S32 total = 0;
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        total += CURPLAYERS[i]->NPCAttackerGetTotal(inType);
    }

    return total;
}

void zPlayer::EnemyKilled(zNPC::zNPCCommon* npc)
{
#if ROTU
    S32 deathType = -1;
#endif

    playStats.enemiesDefeated++;
#if ROTU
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
#endif
    if (enemyKilledComboTimer > 0.0f) {
        enemyKilledCombo++;
    } else {
        enemyKilledCombo = 1;
    }

    enemyKilledComboTimer = 2.0f;

#if RAT
    xVec3 loc = { npc->frame->mat.pos.x, npc->frame->mat.pos.y, npc->frame->mat.pos.z };
    globals.economics->GiveComboPoints(enemyKilledCombo, this, loc);
#else
        break;
    }
#endif
}

void zPlayer::EnemyKilledComboUpdate(F32 dt)
{
    enemyKilledComboTimer -= dt;
    if (enemyKilledComboTimer <= 0.0f) {
        enemyKilledComboTimer = 0.0f;
        enemyKilledCombo = 0;
    }
}

bool zPlayer::RoundRobinIsValid()
{
    S32 attackTotal = NPCAttackerGetTotal(ezNPCAT_Melee);
    return attackTotal > 1;
}

bool zPlayer::RoundRobinIsNPC(zNPC::zNPCCommon* isNPC)
{
    zNPC::zNPCCommon* rr = RoundRobinGet();
    if (rr && rr->id == isNPC->id) {
        return true;
    }

    return false;
}

zNPC::zNPCCommon* zPlayer::RoundRobinGet()
{
    if (!roundRobinMelee && npcAttacker[ezNPCAT_Melee].npcAttackerTotal > 0) {
        roundRobinMelee = npcAttacker[ezNPCAT_Melee].npcAttacker[0];
    }

    return roundRobinMelee;
}

void zPlayer::RoundRobinAttacking()
{
    if (roundRobinMelee) {
        if (npcAttacker[ezNPCAT_Melee].npcAttackerTotal > 0) {
            S32 foundIdx = 0;
            for (S32 i = 0; i < npcAttacker[ezNPCAT_Melee].npcAttackerTotal; i++) {
                if (roundRobinMelee == npcAttacker[ezNPCAT_Melee].npcAttacker[i]) {
                    foundIdx = i;
                    break;
                }
            }

            if (++foundIdx >= npcAttacker[ezNPCAT_Melee].npcAttackerTotal) {
                foundIdx = 0;
            }

            roundRobinMelee = npcAttacker[ezNPCAT_Melee].npcAttacker[foundIdx];

            xASSERT_L(4534, roundRobinMelee);
        }
    }
}

void zPlayer::RoundRobinUpdate(F32 dt)
{
    roundRobinTimeOut -= dt;
    if (roundRobinTimeOut <= 0.0f) {
        RoundRobinAttacking();
        roundRobinTimeOut = zNPCLevelSpecificGetRoundRobinTimeOut();
    }
}

#if ROTU
bool zPlayer::JumpCheck() const
{
    if (currentJump) {
        return currentJump->JumpCheck();
    }

    return playerInput.pressed.jump;
}
#endif

bool zPlayer::AllControlOff()
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i]->IsControlOn()) {
            return false;
        }
    }
    return true;
}

#if RAT || DEBUG || RELEASE
bool zPlayer::IsAnyCheating()
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i]->IsCheating()) {
            return true;
        }
    }
    return false;
}
#endif

#if ROTU
void zPlayer::Set_walkingOn(bool bSet)
{
    if (bSet) {
        zPlayerFlags |= (1 << 18);
        helperAI.WalkOnScreen(&playerInput);
    } else {
        zPlayerFlags &= ~(1 << 18);
    }
}
#endif

S32 zPlayer::GetCameraFocus()
{
    return (Get_cameraFocus() || (!Get_humanPlayer() && globals.cameraAIFocus)) && !Get_cameraOverrideFocus();
}
#endif

#if RAT
void zPlayer::AddStates(xAnimTable* table)
{
    InitActions();

    actionManager.AddStates(table);
}

bool zPlayer::HandleFlyCheat(xScene*, F32 dt, xEntFrame* frame)
{
    if (IsCheating() && GetPad()) {
        F32 x = GetPlayerInput().stick1.x;
        F32 z = GetPlayerInput().stick1.y;

        F32 angle = xatan2(x, z);

        xMat4x3 playerAbsMat;
        xMat4x3Copy(&playerAbsMat, &zCamGetMatrix());
        F32 camAngle = xatan2(playerAbsMat.right.z, playerAbsMat.right.x);
        angle -= camAngle;
        angle = xClampAngle0_2PI(angle);

        F32 mag = MAX(xabs(x), xabs(z));

        mag *= dt;

        mag *= 3.0f;
        if (GetPad() && GetPad()->On(k_XPAD_L1 | k_XPAD_L2 | k_XPAD_R1 | k_XPAD_R2)) {
            mag *= 4.0f;
        }

        F32 sinAngle = isin(angle);
        frame->setDpos().x = sinAngle * mag;
        F32 cosAngle = icos(angle);
        frame->setDpos().z = cosAngle * mag;

        frame->mode |= k_XENT_SET_DPOS;
        if (GetPad()->On(k_XPAD_C))
            frame->setDpos().y += LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
        else if (GetPad()->On(k_XPAD_D))
            frame->setDpos().y -= LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
    }
    return IsCheating();
}
#endif

#if ROTU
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
#endif
