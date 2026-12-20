#include "xCommon.h"
#include "zScene.h"

#include "i2dQuadBuffer.h"
#include "iCamera.h"
#include "iDebug.h"
#include "iFMV.h"
#include "iModel.h"
#include "iScrFx.h"
#include "iSystem.h"
#include "iTRC.h"
#include "iWater.h"
#include "xCamTransition.h"
#include "xCM.h"
#include "xCounter.h"
#include "xDebugGraph.h"
#include "xDebugLink.h"
#include "xDraw.h"
#include "xEntBoulder.h"
#include "xFFX.h"
#include "xFog.h"
#include "xFunctionGenerator.h"
#include "xFXHighDynamicRange.h"
#include "xGlobals.h"
#include "xGroup.h"
#include "xHudFontMeter.h"
#include "xHudImage.h"
#include "xHudModel.h"
#include "xHudText.h"
#include "xHudUnitMeter.h"
#include "xLight.h"
#include "xLightEffect.h"
#include "xMarkerAsset.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xModelWarp.h"
#include "xNavigationMeshAsset.h"
#include "xOutputMgr.h"
#include "xParEmitter.h"
#include "xParSys.h"
#include "xPartition.h"
#include "xpkrsvc.h"
#include "xRenderState.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xScreenFade.h"
#include "xScreenWarp.h"
#include "xScrFx.h"
#include "xScrPulseGlare.h"
#include "xserializer.h"
#include "xShadow.h"
#include "xSoundFX.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSurface.h"
#include "xTextAsset.h"
#include "xTimer.h"
#include "xTRC.h"
#include "zActionLine.h"
#include "zAnimCache.h"
#include "zAnimCustom.h"
#include "zAnimList.h"
#include "zAutoTweak.h"
#include "zCam.h"
#include "zCameraCurve.h"
#include "zCameraFly.h"
#include "zCameraRBand.h"
#include "zCameraTweak.h"
#include "zCamMarker.h"
#include "zCamPreset.h"
#include "zCheat.h"
#include "zCheckpoint.h"
#include "zCineFX.h"
#include "zCollGeom.h"
#include "zCombatSystem.h"
#include "zCombo.h"
#include "zConditional.h"
#include "zConversation.h"
#include "zCutsceneMgr.h"
#include "zDispatcher.h"
#include "zDust.h"
#include "zEGenerator.h"
#include "zEntButton.h"
#include "zEntSimpleObj.h"
#include "zEntTrigger.h"
#include "zEnv.h"
#include "zEvent.h"
#if CRASH_SUPPORT
#include "crash/zGoolObject.h"
#include "crash/zGoolRender.h"
#include "crash/zGoolShadow.h"
#include "crash/zModelView.h"
#include "crash/zCrashEnv.h"
#endif
#line 88
#include "zFlameEmitter.h"
#include "zFlameThrower.h"
#include "zForceFieldEffect.h"
#include "zFrozoneIce.h"
#include "zFX.h"
#include "zFXLightDust.h"
#include "zFXRibbonPool.h"
#include "zGame.h"
#include "zGameExtras.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zGoo.h"
#include "zGrapple.h"
#include "zGrass.h"
#include "zGrid.h"
#include "zHangable.h"
#include "zHashes.h"
#if RAT
#include "zHeistLookoutPoint.h"
#endif
#include "zHud.h"
#include "zIncrediSlam.h"
#include "zInteraction.h"
#include "zJSPExtraData.h"
#include "zLaserBeam.h"
#include "zLightning.h"
#include "zLOD.h"
#include "zMain.h"
#include "zMovePoint.h"
#include "zMusic.h"
#include "zNavigationMesh.h"
#include "zNPCAsset.h"
#if RAT || ROTU
#include "zNPCCommonBehavior.h"
#endif
#include "zNPCCoverPoint.h"
#include "zNPCCustomAV.h"
#include "zNPCDodgeList.h"
#include "zNPCGroup.h"
#include "zNPCMgr.h"
#include "zNPCNavigationMesh.h"
#if RAT
#include "zNPCWalls.h"
#endif
#include "zOneLinerSystem.h"
#include "zParCmd.h"
#include "zParticleCustom.h"
#include "zParticleFXCommon.h"
#include "zParticleGenerator.h"
#include "zPendulum.h"
#include "zPickup.h"
#include "zPlatform.h"
#include "zPlayer.h"
#include "zPlayerBase.h"
#include "zPortal.h"
#include "zProgressScript.h"
#include "zReactiveAnimation.h"
#include "zReference.h"
#include "zRenderState.h"
#include "zReticle.h"
#include "zRubbleGenerator.h"
#include "zScreenWarp.h"
#include "zScript.h"
#include "zShrapnel.h"
#include "zShrapnelEmitter.h"
#include "zSmashRing.h"
#include "zSmoke.h"
#include "zSparkEmitter.h"
#include "zSplash.h"
#include "zSpotlight.h"
#include "zSurface.h"
#include "zSymbol.h"
#include "zTalkBox.h"
#include "zTaskBox.h"
#include "zTextBox.h"
#include "zThrowableSystem.h"
#include "zTimeHandler.h"
#include "zTransient.h"
#include "zTransientModel.h"
#include "zUberLaser.h"
#include "zUIBox.h"
#include "zUIController.h"
#include "zUICustomLevelManager.h"
#include "zUICustomOptionsManager.h"
#include "zUIImage.h"
#include "zUIIncredibles.h"
#include "zUIMgr.h"
#include "zUIModel.h"
#include "zUIText.h"
#include "zUIUserString.h"
#include "zVent.h"
#include "zVentType.h"
#include "zVolume.h"
#include "zWater.h"
#include "zWaterhose.h"
#include "zZipLine.h"
#include "xLightVolume.h"
#if RAT || ROTU
#include "xOneLiner.h"
#endif
#if RAT
#include "zButtonMasherWidget.h"
#include "zCarryableObject.h"
#include "zComponentTypes.h"
#include "zContextObjectClimbableRope.h"
#include "zContextObjectPoleSwing.h"
#include "zContextObjectTightrope.h"
#include "zEditorLink.h"
#include "zHeistInteractionObject.h"
#include "zHeistManager.h"
#include "zHeistMovementPath.h"
#include "zHeistNPCInterface.h"
#include "zHUDCompass.h"
#include "zMiniGameBase.h"
#include "zMiniGameCongaLine.h"
#include "zMiniGameDefendTheBase.h"
#include "zMiniGameGrapeStomper.h"
#include "zMiniGamePufferoids.h"
#include "zMiniGameRatOnBall.h"
#include "zMiniME.h"
#include "zMission.h"
#include "zModuleMgr.h"
#include "zNPCGate.h"
#include "zNPCManager.h"
#include "zPlayerLocationPlatform.h"
#include "zPourStream.h"
#include "zPushableObject.h"
#include "zRaftTrack.h"
#include "zSpringboard.h"
#else
#include "xSpacePartitionTree.h"
#include "zBulletMarkAsset.h"
#include "zBulletTime.h"
#include "zBulletTimeAsset.h"
#include "zCombat.h"
#include "zEnt.h"
#include "zNPCCombat.h"
#include "zUI.h"
#endif
#if ROTU
#include "zCommonPlayer.h"
#include "zConfiguration.h"
#include "zDestructible.h"
#include "zFreezableObject.h"
#include "zFrostEffect.h"
#include "zFrozoneBlast.h"
#include "zFXBossBrain.h"
#include "zFXFreezeNPC.h"
#include "zFXFrozoneSkis.h"
#include "zLayerType.h"
#include "zNPCProjectileExplodingGrub.h"
#include "zNPCProjectileGrub.h"
#include "zNPCProjectileMetalSheet.h"
#include "zNPCProjectileTrackingGrub.h"
#include "zUICustomGenericHUD.h"
#include "zUICustomHUD.h"
#endif
#if RAT && ALLGAMES_SUPPORT
#include "zFreezableObject.h" // ADDED (evilengine, --allgames): Frozone's freezing (stage 3)
#include "zUICustomHUD.h" // its HUD manager
#include "allgames/zAllGames.h" // load progress reports
#include "zFrostEffect.h"
#include "zFrozoneBlast.h"
// ADDED (evilengine, --allgames): what Rise of the Underminer's NPCs need from the scene
#include "zFXBossBrain.h"
#include "zFXFreezeNPC.h"
#include "zNPCCombat.h"
#include "zNPCMgr.h"
#include "zNPCProjectileExplodingGrub.h"
#endif
#line 245
#if INCREDIBLES
#include "xEvent.h"
#include "zBomb.h"
#include "zDashCam.h"
#include "zDashPlayer.h"
#include "zDuplicator.h"
#include "zEntHangable.h"
#include "zHudDashMeter.h"
#include "zHudDiskIndicator.h"
#include "zLight.h"
#include "zLightWeight.h"
#include "zNPC.h"
#include "zNPCCommon.h"
#include "zNPCNavigationMeshDriven.h"
#include "zOtherAsset.h"
#include "zTrainCar.h"
#include "zTrainPath.h"
#include "zTurret.h"
#endif

#include "decomp.h"

#include <cstring>

#if DEBUG || RELEASE
#define ZSCENE_PRINT DBprintf // GUESSED NAME
#else
#define ZSCENE_PRINT // GUESSED NAME
#endif

#if !RAT && !ROTU
zHud::DiskIndicator* pDiskIndicator;
bool zPlayerGlobals::ENABLE_HUD = true;
#endif

#if DEBUG || RELEASE
bool DRAW_SAFE_AREA;
#endif
static S32 bytesNeeded;
static S32 availOnDisk;
static S32 neededFiles;
#if RAT || ROTU
static U32 enableScreenAdj;
#endif
static F32 offsetx;
static F32 offsety;
#if !RAT && !ROTU
static U32 enableScreenAdj;
#endif
static F32 oldOffsetx;
static F32 oldOffsety;
static F32 menuOldOffsetx;
static F32 menuOldOffsety;
#if DEBUG || RELEASE
S32 g_idx_reloadTweaks = 1;
#endif
static S32 sMemDepthSceneStart = -1;
static S32 sMemDepthJustHIPStart = -1;

static inline void IncrementTweakReloadIndex()
{
#if DEBUG || RELEASE
    g_idx_reloadTweaks++;
#endif
}

#if !IN_JUL19
static bool sLoadingPackFile;

bool zSceneIsLoadingPackFile()
{
    return sLoadingPackFile;
}
#endif

#if DEBUG
static U32 sDebugSceneSwitchCount;
#endif

#if DEBUG || RELEASE
static void add_scene_tweaks();
static void model_poly_count_helper();
#else
inline void add_scene_tweaks()
{
}
inline void model_poly_count_helper() {}
#endif

struct zSceneObjectInstanceDesc
{
    char* name;
    S32 baseType;
    U32 assetType;
    U32 sizeRuntime;
    U32 (*func)(zScene*, zSceneObjectInstanceDesc*, U32);
    void (*objectInitFunc)(void*, void*);
#if RAT || ROTU
    U32 (*querySubObjects)(void*);
#else
    U32 (*querySubObjects)(const void*);
#endif
};

static U32 zSceneInitFunc_DefaultEnt(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Default(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
#if !RAT && !ROTU
static U32 zSceneInitFunc_Duplicator(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
#endif
static U32 zSceneInitFunc_MovePoint(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
#if !RAT && !ROTU
static U32 zSceneInitFunc_SBNPC(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
#endif
static U32 zSceneInitFunc_Player(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Camera(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Surface(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Volume(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_LobMaster(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);
static U32 zSceneInitFunc_Dispatcher(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx);

static zSceneObjectInstanceDesc sInitTable[] =
{
    { "Trig", eBaseTypeTrigger, 'TRIG', sizeof(zEntTrigger), zSceneInitFunc_DefaultEnt, zEntTriggerInit, NULL },
    { "Move Point", eBaseTypeMovePoint, 'MVPT', sizeof(zMovePoint), zSceneInitFunc_MovePoint, NULL, NULL },
    { "ParticleSystem", eBaseTypeParticleSystem, 'PARS', sizeof(xParSys), zSceneInitFunc_Default, xParSysInit, NULL },
    { "ParticleEmitter", eBaseTypeParticleEmitter, 'PARE', sizeof(xParEmitter), zSceneInitFunc_Default, xParEmitterInit, NULL },
    { "Simple", eBaseTypeStatic, 'SIMP', sizeof(zEntSimpleObj), zSceneInitFunc_DefaultEnt, zEntSimpleObj_Init, NULL },
    { "Track", eBaseTypeTrackPhysics, 'TRCK', sizeof(zEntSimpleObj), zSceneInitFunc_DefaultEnt, zEntTrackPhysics_Init, NULL },
    { "Platform", eBaseTypePlatform, 'PLAT', sizeof(zPlatform), zSceneInitFunc_DefaultEnt, zPlatform_Init, NULL },
    { "Pendulum", eBaseTypePendulum, 'PEND', sizeof(zPendulum), zSceneInitFunc_DefaultEnt, zPendulum_Init, NULL },
#if !RAT && !ROTU
    { "Hanger", eBaseTypeHangable, 'HANG', sizeof(zEntHangable), zSceneInitFunc_DefaultEnt, zEntHangable_Init, NULL },
#endif
    { "Boulder", eBaseTypeBoulder, 'BOUL', sizeof(xEntBoulder), zSceneInitFunc_DefaultEnt, xEntBoulder_Init, NULL },
    { "Button", eBaseTypeButton, 'BUTN', sizeof(zEntButton), zSceneInitFunc_DefaultEnt, zEntButton_Init, NULL },
    { "EGenerator", eBaseTypeEGenerator, 'EGEN', sizeof(zEGenerator), zSceneInitFunc_DefaultEnt, zEGenerator_Init, NULL },
    { "Player", eBaseTypePlayer, 'PLYR', sizeof(zEnt), zSceneInitFunc_Player, NULL, NULL },
    { "Timer", eBaseTypeTimer, 'TIMR', sizeof(xTimer), zSceneInitFunc_Default, xTimerInit, NULL },
    { "Counter", eBaseTypeCounter, 'CNTR', sizeof(xCounter), zSceneInitFunc_Default, xCounterInit, NULL },
    { "SoundFX", eBaseTypeSoundFX, 'SDFX', sizeof(xSoundFX), zSceneInitFunc_Default, xSoundFXInit, NULL },
    { "Group", eBaseTypeGroup, 'GRUP', sizeof(xGroup), zSceneInitFunc_Default, xGroupInit, NULL },
    { "Portal", eBaseTypePortal, 'PORT', sizeof(zPortal), zSceneInitFunc_Default, zPortalInit, NULL },
    { "Camera", eBaseTypeCamera, 'CAM ', sizeof(zCamMarker), zSceneInitFunc_Camera, NULL, NULL },
#if RAT || ROTU
    { "Camera Curve", eBaseTypeCameraCurve, 'CCRV', sizeof(zCameraCurve), zSceneInitFunc_Default, zCameraCurve_Init, NULL },
    { "NavigationMesh", eBaseTypeNavigationMesh, 'NGMS', sizeof(zNavigationMesh), zSceneInitFunc_Default, zNavigationMesh_Init, NULL },
#endif
    { "Surface", eBaseTypeSurface, 'SURF', sizeof(xSurface), zSceneInitFunc_Surface, NULL, NULL },
    { "Volume", eBaseTypeVolume, 'VOLU', sizeof(zVolume), zSceneInitFunc_Volume, NULL, NULL },
    { "Conditional", eBaseTypeCond, 'COND', sizeof(zConditional), zSceneInitFunc_Default, zConditionalInit, NULL },
    { "Lob Master", eBaseTypeLobMaster, 'LOBM', 0, zSceneInitFunc_LobMaster, NULL, NULL },
    { "Env", eBaseTypeEnv, 'ENV ', sizeof(zEnv), zSceneInitFunc_Default, zEnvInit, NULL },
    { "Dispatcher", eBaseTypeDispatcher, 'DPAT', 0, zSceneInitFunc_Dispatcher, NULL, NULL },
    { "Fog", eBaseTypeFog, 'FOG ', sizeof(xFog), zSceneInitFunc_Default, xFogInit, NULL },
#if !RAT && !ROTU
    { "Light", eBaseTypeLight, 'LITE', sizeof(zLight), zSceneInitFunc_Default, zLightInit, NULL },
#endif
    { "CutSceneMgr", eBaseTypeCutsceneMgr, 'CSNM', sizeof(zCutsceneMgr), zSceneInitFunc_Default, zCutsceneMgrInit, NULL },
    { "Script", eBaseTypeScript, 'SCRP', sizeof(zScript), zSceneInitFunc_Default, zScriptInit, NULL },
#if !RAT && !ROTU
    { "NPC", eBaseTypeNPC, 'VIL ', 0, zSceneInitFunc_SBNPC, NULL, NULL },
#if !IN_JUL19
    { "Duplicator", eBaseTypeDuplicator, 'DUPC', sizeof(zDuplicator), zSceneInitFunc_Duplicator, NULL, zDuplicatorQuerySubObjects },
#endif
#endif
    { "Zip Line", eBaseTypeZipLine, 'ZLIN', sizeof(zZipLine), zSceneInitFunc_Default, zZipLineInit, NULL },
#if IN_JUL19
    { "Duplicator", eBaseTypeDuplicator, 'DUPC', sizeof(zDuplicator), zSceneInitFunc_Duplicator, NULL, zDuplicatorQuerySubObjects },
#endif
    { "Progress Script", eBaseTypeProgressScript, 'PGRS', sizeof(zProgressScript), zSceneInitFunc_Default, zProgressScript_Init, NULL },
#if CRASH_SUPPORT
    // Crash scenery before the Crash entities that stand on it
    { "Crash Environment", eBaseTypeCrashEnvironment, 'CENV', sizeof(zCrashEnv), zSceneInitFunc_Default, zCrashEnv_Init, NULL },
    { "Crash Entity", eBaseTypeCrashEntity, 'CENT', sizeof(zCrashEnt), zSceneInitFunc_Default, zCrashEnt_Init, NULL },
#endif
#line 415
    { NULL }
};

#if !RAT && !ROTU
namespace {
#endif
struct dynamic_type_data
{
    const char* name;
    S32 type;
    U32 size;
    bool is_ent;
    void (*load)(xBase&, xDynAsset&, size_t);
};

static const dynamic_type_data dynamic_types[] =
{
    { "hud:model", eBaseTypeHUD_model, sizeof(xhud::model_widget::widget_chunk), false, xhud::model_widget::load },
    { "hud:meter:font", eBaseTypeHUD_font_meter, sizeof(xhud::font_meter_widget::widget_chunk), false, xhud::font_meter_widget::load },
    { "hud:meter:unit", eBaseTypeHUD_unit_meter, sizeof(xhud::unit_meter_widget::widget_chunk), false, xhud::unit_meter_widget::load },
    { "hud:text", eBaseTypeHUD_text, sizeof(xhud::text_widget::widget_chunk), false, xhud::text_widget::load },
    { "hud:image", eBaseTypeHUD_image, sizeof(xhud::image_widget::widget_chunk), false, xhud::image_widget::load },
    { "game_object:text_box", eBaseTypeTextBox, sizeof(ztextbox), false, ztextbox::load },
    { "game_object:talk_box", eBaseTypeTalkBox, sizeof(ztalkbox), false, ztalkbox::load },
    { "game_object:task_box", eBaseTypeTaskBox, sizeof(ztaskbox), false, ztaskbox::load },
    { "game_object:BoulderGenerator", eBaseTypeBoulderGenerator, sizeof(xBoulderGenerator), false, xBoulderGenerator_Init },
    { "game_object:Flythrough", eBaseTypeCameraFly, sizeof(zCameraFly), false, zCameraFly_Init },
    { "game_object:Camera_Tweak", eBaseTypeCameraTweak, sizeof(zCameraTweak), false, zCameraTweak_Init },
    { "effect:Rumble", eBaseTypeRumbleEffect, sizeof(xRumble::effect), false, xRumble::effect::Init },
    { "effect:Rumble Spherical Emitter", eBaseTypeRumbleSphericalEmitter, sizeof(xRumble::sphericalEmitter), false, xRumble::sphericalEmitter::Init },
    { "effect:Rumble Box Emitter", eBaseTypeRumbleBoxEmitter, sizeof(xRumble::boxEmitter), false, xRumble::boxEmitter::Init },
    { "ui:text", eBaseTypeUIText, sizeof(zUIText), false, zUIText_Init },
    { "ui:image", eBaseTypeUIImage, sizeof(zUIImage), false, zUIImage_Init },
    { "ui:model", eBaseTypeUIModel, sizeof(zUIModel), false, zUIModel_Init },
    { "ui:box", eBaseTypeUIBox, sizeof(zUIBox), false, zUIBox_Init },
    { "ui:text:user string", eBaseTypeUIUserString, sizeof(zUIUserString), false, zUIUserString_Init },
    { "ui:controller", eBaseTypeUIController, sizeof(zUIController), false, zUIController_Init },
    { "effect:ScreenFade", eBaseTypeScreenFade, sizeof(xScreenFade), false, xScreenFade::load },
    { "game_object:flame_emitter", eBaseTypeFlameEmitter, sizeof(zFlameEmitter), false, zFlameEmitter::load },
    { "effect:smoke_emitter", eBaseTypeSmokeEmitter, sizeof(zSmokeEmitter), false, zSmokeEmitter::load },
    { "JSP Extra Data", eBaseTypeJSPExtraData, sizeof(zJSPExtraData), false, zJSPExtraData::Load },
#if !IN_JUL19
    { "effect:water_body", eBaseTypeWaterBody, sizeof(zWaterBody), false, zWaterBody::load },
#endif
    { "effect:Lightning", eBaseTypeLightning, sizeof(zLightningWidget), false, zLightningWidget::Init },
    { "effect:spotlight", eBaseTypeSpotlight, sizeof(zSpotlight), false, zSpotlight::load },
#if RAT || ROTU
    { "effect:light", eBaseTypeLight, sizeof(xLight), false, xLightInit },
    { "effect:Light Effect Flicker", eBaseTypeLightEffectFlicker, sizeof(xLightEffectFlicker), false, xLightEffectFlicker::Init },
    { "effect:Light Effect Strobe", eBaseTypeLightEffectStrobe, sizeof(xLightEffectStrobe), false, xLightEffectStrobe::Init },
    { "camera:transition_time", eBaseTypeCamTransitionTime, sizeof(xCamTransition), false, xCamTransition::Init },
    { "camera:transition_path", eBaseTypeCamTransitionPath, sizeof(xCamTransition), false, xCamTransition::Init },
    { "camera:binary_poi", eBaseTypeCamBinaryPOI, sizeof(zCamBinaryPOI), false, zCamBinaryPOI::Init },
#endif
    { "effect:spark_emitter", eBaseTypeSparkEmitter, sizeof(zSparkEmitter), false, zSparkEmitter::Load },
#if !RAT && !ROTU
    { "game_object:Turret", eBaseTypeTurret, sizeof(zTurret), false, zTurret_Init },
#endif
#if RAT
    { "logic:Player Location Platform Connector", eBaseTypePlayerLocationPlatform, sizeof(zPlayerLocationPlatformConnector), false, zPlayerLocationPlatformConnector::Init },
#endif
    { "game_object:Grapple", eBaseTypeGrapple, sizeof(zGrapple), false, zGrapple_Init },
    { "game_object:Hangable", eBaseTypeHangableObj, sizeof(zHangable), false, zHangable_Init },
#if RAT
    { "interaction:Launch", eBaseTypeLaunch, sizeof(zLaunch), false, zLaunch::Init },
#elif ROTU
    { "interaction:Lift", eBaseTypeLift, sizeof(zLift), false, zLift::Init },
    { "interaction:Ice Bridge", eBaseTypeIceBridge, sizeof(zIceBridge), false, zIceBridge::Init },
#else
    { "interaction:Turn", eBaseTypeTurn, sizeof(zTurn), false, zTurn_Init },
    { "interaction:Launch", eBaseTypeLaunch, sizeof(zLaunch), false, zLaunch_Init },
    { "interaction:Lift", eBaseTypeLift, sizeof(zLift), false, zLift_Init },
#endif
#if RAT && ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): Rise of the Underminer's (docs/allgames.md, stage 3)
    { "interaction:Lift", eBaseTypeLift, sizeof(zLift), false, zLift::Init },
    { "interaction:Ice Bridge", eBaseTypeIceBridge, sizeof(zIceBridge), false, zIceBridge::Init },
#endif
#line 488
#if RAT || ROTU
    { "interaction:SwitchLever", eBaseTypeSwitchLever, sizeof(zSwitchLever), false, zSwitchLever::Init },
#endif
    { "Incredibles:Icon", eBaseTypeIcon, sizeof(zIcon), false, zIcon_Init },
    { "npc:group", eBaseTypeNPCGroup, sizeof(zNPC::group), false, zNPC::group::init },
#if !RAT && !ROTU
    { "game_object:train_car", eBaseTypeTrainCar, sizeof(zTrainCar), true, zTrainCar::Init },
    { "game_object:train_junction", eBaseTypeTrainPathJunction, sizeof(zTrainPathJunction), false, zTrainPathJunction::Init },
#endif
    { "effect:Waterhose", eBaseTypeWaterhose, sizeof(zWaterhoseWidget), false, zWaterhoseWidget::Init },
    { "effect:Flamethrower", eBaseTypeFlamethrower, sizeof(zFlameThrowerWidget), false, zFlameThrowerWidget::Init },
#if !RAT && !ROTU && !IN_JUL19
    { "effect:Splash", eBaseTypeTimedSplash, sizeof(zTimedSplash), false, zTimedSplash::Init },
#endif
    { "effect:uber_laser", eBaseTypeUberLaser, sizeof(zUberLaser), false, zUberLaser::load },
#if RAT || ROTU
    { "effect:Screen Warp", eBaseTypeScreenWarp, sizeof(zScreenWarp), false, zScreenWarp::Init },
#endif
    { "game_object:laser_beam", eBaseTypeLaserBeam, sizeof(zLaserBeam), false, zLaserBeam::load },
    { "game_object:camera_param_asset", eBaseTypeStaticCameraAsset, sizeof(zStaticCameraObject), false, zStaticCameraAsset_Init },
    { "game_object:rband_camera_asset", eBaseTypeCameraRBandAsset, sizeof(zCameraRBandObject), false, zCameraRBandAsset_Init },
#if !RAT
    { "game_object:bullet_mark", eBaseTypeBulletMarkAsset, sizeof(zBulletMarkAsset), false, zBulletMarkAsset_Init },
    { "game_object:bullet_time", eBaseTypeBulletTimeAsset, sizeof(zBulletTimeAsset), false, zBulletTimeAsset_Init },
#endif
#if !RAT && !ROTU
    { "game_object:dash_camera_spline", eBaseTypeDashCameraSpline, sizeof(zDash::camera_spline), false, zDash::camera_spline::init },
#endif
    { "game_object:IN_Pickup", eBaseTypeInPickup, sizeof(zPickup), false, zPickup::InitDynamic },
    { "game_object:RubbleGenerator", eBaseTypeRubbleGenerator, sizeof(zRubbleGenerator), false, zRubbleGenerator::InitDynamic },
#if ROTU || ALLGAMES_SUPPORT
    { "game_object:FreezableObject", eBaseTypeFreezableObject, sizeof(zFreezableObject), true, zFreezableObject::InitDynamic },
#endif
    { "effect:grass", eBaseTypeGrass, sizeof(zGrass::base_widget), false, zGrass::load },
#if ROTU || ALLGAMES_SUPPORT
    { "effect:Boss Brain", eBaseTypeBossBrain, sizeof(zFXBossBrain), false, zFXBossBrain::Init },
#endif
    { "camera:preset", eBaseTypeCamPreset, sizeof(zCamPreset), false, zCamPreset::load },
#if RAT || ROTU
    { "game_object:VentType", eBaseTypeVentType, sizeof(zVentType), false, zVentType::load },
    { "game_object:Vent", eBaseTypeVent, sizeof(zVent), false, zVent::load },
    { "Interest_Pointer", eBaseTypeInterestPointer, sizeof(zNPC::zNPCInterestPointer), false, zNPC::zNPCInterestPointer::Init },
#endif
#if RAT
    { "Button_Masher_Widget", eBaseTypeButtonMasherWidget, sizeof(zButtonMasherMashChecker), false, zButtonMasherMashChecker::Init },
    { "interaction:heist_lookout_point", eBaseTypeHeistLookoutPoint, sizeof(zHeistLookoutPoint), false, zHeistLookoutPoint::Init },
    { "Heist_Path", eBaseTypeHeistMovementPath, sizeof(zHeistMovementPath), false, zHeistMovementPath::Init },
    { "Gang_Member_Interface", eBaseTypeHeistGangMemberInterface, sizeof(zHeistGangMemberInterface), false, zHeistGangMemberInterface::Init },
    { "NPC_Detector_Interface", eBaseTypeHeistNPCDetectorInterface, sizeof(zHeistNPCDetectorEnemyInterface), false, zHeistNPCDetectorEnemyInterface::Init },
    { "interaction:distraction_point", eBaseTypeDistractionPoint, sizeof(zHeistDistractionObject), false, zHeistDistractionObject::Init },
    { "NPC_Detector_View_Blocker", eBaseTypeHeistNPCDetectorViewBlocker, sizeof(zHeistNPCDetectorViewBlocker), false, zHeistNPCDetectorViewBlocker::Init },
    { "HUD_Compass_System", eBaseTypeHUDCompassSystem, sizeof(zHUDCompassSystem), false, zHUDCompassSystem::Init },
    { "HUD_Compass_Object", eBaseTypeHUDCompassObject, sizeof(zHUDCompassObject), false, zHUDCompassObject::Init },
#endif
    { "logic:Function Generator", eBaseTypeFunctionGenerator, sizeof(xFunctionGenerator), false, xFunctionGenerator_Init },
#if RAT || ROTU
    { "npc:NPC_Custom_AV", eBaseTypeNPCCustomAV, sizeof(zNPCCustomAV), false, zNPCCustomAV::Init },
    { "npc:CoverPoint", eBaseTypeNPCCoverPoint, sizeof(zNPCCoverPoint), false, zNPCCoverPoint::Init },
    { "audio:conversation", eBaseTypeConversation, sizeof(zConversation), false, zConversation::Init },
    { "Checkpoint", eBaseTypeCheckpoint, sizeof(zCheckpoint), false, zCheckpoint::Init },
#endif
#if RAT
    { "Context Object:Tightrope", eBaseTypeTightrope, sizeof(zContextObjectTightrope), false, zContextObjectTightrope::Init },
    { "Context Object:Pole Swing", eBaseTypePoleSwing, sizeof(zContextObjectPoleSwing), false, zContextObjectPoleSwing::Init },
    { "Context Object:Springboard", eBaseTypeSpringboard, sizeof(zSpringboard), false, zSpringboard::Init },
    { "Carrying:Carryable Object", eBaseTypeCarryableObject, sizeof(zCarryableObject), false, zCarryableObject::Init },
    { "Context Object:Climbable Rope", eBaseTypeClimbableRope, sizeof(zContextObjectClimbableRope), false, zContextObjectClimbableRope::Init },
    { "Context Object:Pushable Object", eBaseTypePushableObject, sizeof(zPushableObject), true, zPushableObject::Init },
    { "MiniGame:TestConfig1", eBaseTypeMiniGameType1, sizeof(zMiniGameType1), false, zMiniGameType1::Init },
    { "MiniGame:DefendBaseConfig", eBaseTypeMiniGameDefendTheBase, sizeof(zMiniGameDefendTheBase), false, zMiniGameDefendTheBase::Init },
    { "logic:Task", eBaseTypeTask, sizeof(zTask), false, zTask::Init },
    { "logic:Mission", eBaseTypeMission, sizeof(zMission), false, zMission::Init },
    { "MiniGame:RatOnBallConfig", eBaseTypeMiniGameRatOnBall, sizeof(zMiniGameRatOnBall), false, zMiniGameRatOnBall::Init },
    { "MiniGame:PufferoidsConfig", eBaseTypeMiniGamePufferoids, sizeof(zMiniGamePufferoids), false, zMiniGamePufferoids::Init },
    { "MiniGame:GrapeStomperConfig", eBaseTypeMiniGameGrapeStomper, sizeof(zMiniGameGrapeStomper), false, zMiniGameGrapeStomper::Init },
    { "MiniGame:CongaLineConfig", eBaseTypeMiniGameCongaLine, sizeof(zMiniGameCongaLine), false, zMiniGameCongaLine::Init },
    { "Analog Deflection", eBaseTypeAnalogInputDeflection, sizeof(zAnalogInputDeflection), false, zAnalogInputDeflection::Init },
    { "Analog Direction", eBaseTypeAnalogInputDirection, sizeof(zAnalogInputDirection), false, zAnalogInputDirection::Init },
    { "Twiddler", eBaseTypeAnalogInputTwiddler, sizeof(zAnalogInputTwiddler), false, zAnalogInputTwiddler::Init },
    { "Pour Widget", eBaseTypeCMGPourWidget, sizeof(zCMGPourWidget), false, zCMGPourWidget::Init },
    { "Pour_Stream", eBaseTypePourStream, sizeof(zPourStreamWidget), false, zPourStreamWidget::Init },
    { "Enemy:NPC Walls", eBaseTypeNPCWalls, sizeof(zNPCWalls), false, zNPCWalls::InitDynamic },
    { "RaftTrack", eBaseTypeRaftTrack, sizeof(zRaftTrack), false, zRaftTrack::load },
    { "Enemy:NPC Gate", eBaseTypeNPCGate, sizeof(zNPCGate), false, zNPCGate::InitDynamic },
#endif
    { "logic:reference", eBaseTypeReference, sizeof(zReference), false, zReferenceInit },
};

static U32 count_dynamic_types(const char* name)
{
    U32 type = xStrHash(name);
    S32 dyn_size = xSTAssetCountByType('DYNA');
    U32 total = 0;
    for (S32 i = 0; i < dyn_size; i++) {
        U32 asset_size;
        const xDynAsset* a = (const xDynAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (a && a->type == type)
            total++;
    }
    return total;
}

static void add_dynamic_types(zScene& s)
{
    for (size_t i = 0; i < ARRAY_LENGTH(dynamic_types); i++) {
        const dynamic_type_data& d = dynamic_types[i];
        xASSERT_L(680, (d.type >= 0) && (d.type < eBaseTypeCount));

        S32 count = count_dynamic_types(d.name);
        s.baseCount[d.type] = count;

        if (d.size) {
            s.num_base += count;
        }
    }
}

static U32 init_dynamic_type(zScene& s, U32 index, const dynamic_type_data& d)
{
    xASSERT_L(694, (d.type >= 0) && (d.type < eBaseTypeCount));
    s.baseList[d.type] = NULL;
    S32 count = s.baseCount[d.type];
    if (count == 0)
        return index;
    if (d.size) {
        s.baseList[d.type] = (xBase*)xMEMALLOC_L(count * d.size, 0, eMemMgrTag_Scene, 0, 701);
        xASSERT_L(702, s.baseList[d.type]);
    }

    U32 type = xStrHash(d.name);
    S32 dyn_size = xSTAssetCountByType('DYNA'), i = 0, cnt = 0;

    for (; i < dyn_size; i++) {
        U32 asset_size;
        xDynAsset* a = (xDynAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (!a) {
            iprintf("...WARNING Unable to find dynamic asset at object index %d\n", i);
            continue;
        }
        if (a->type != type) {
            continue;
        }
        a->baseType = d.type;

        xBase* b = NULL;
        if (d.size) {
            b = (xBase*)((U8*)s.baseList[d.type] + cnt * d.size);
            zSceneSet(b, index);
        }

        if (d.load) {
            d.load(*b, *a, asset_size);
        }
        if (d.size) {
            if (d.is_ent) {
                xSceneAddEnt(&s, (xEnt*)s.base[index]);
            }

            zSceneObjHashtableAdd(b->id, b);

            index++;
            cnt++;
        }
    }
    return index;
}

static U32 init_dynamic_types(zScene& s, U32 index)
{
    for (size_t i = 0; i < ARRAY_LENGTH(dynamic_types); i++) {
        const dynamic_type_data& d = dynamic_types[i];
        if (d.load) {
            index = init_dynamic_type(s, index, d);
        }
    }

    return index;
}
#if !RAT && !ROTU
}
#endif

static U32 zSceneInitFunc_DefaultEnt(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    U8* block = NULL;
    S32 count = 0;
    U32 assetSize = 0, offset;
    xBase* b = NULL;

    xASSERT_L(780, desc->baseType >= 0);
    xASSERT_L(781, desc->baseType < eBaseTypeCount);

    offset = desc->sizeRuntime;
    count = s->baseCount[desc->baseType];
    if (count) {
        block = (U8*)xMEMALLOC_L(count * offset, 0, eMemMgrTag_Scene, 0, 787);
        xASSERT_L(788, block);

        s->baseList[desc->baseType] = (xBase*)block;
    }

    for (S32 i = 0; i < count; i++) {
        void* asset = xSTFindAssetByType(desc->assetType, i, &assetSize);
        if (!asset) {
            iprintf("...WARNING zSceneInitFunc_DefaultEnt:;unable to find asset for object idx %d, base type %d\n", i, desc->baseType);
        }
        b = (xBase*)(block + i * offset);

        zSceneSet(b, base_idx);

        if (desc->objectInitFunc) {
            desc->objectInitFunc(b, asset);
        }

        xSceneAddEnt(s, (xEnt*)s->base[base_idx]);

        zSceneObjHashtableAdd(b->id, b);

        base_idx++;
    }

    return base_idx;
}

static U32 zSceneInitFunc_Default(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    U8* block = NULL;
    S32 count = 0;
    U32 assetSize = 0, offset;
    xBase* b = NULL;

    xASSERT_L(828, desc->baseType >= 0);
    xASSERT_L(829, desc->baseType < eBaseTypeCount);

    offset = desc->sizeRuntime;
    count = s->baseCount[desc->baseType];
    if (count) {
        block = (U8*)xMEMALLOC_L(count * offset, 0, eMemMgrTag_Scene, 0, 835);
        xASSERT_L(836, block);

        s->baseList[desc->baseType] = (xBase*)block;
    }
    for (S32 i = 0; i < count; i++) {
        xASSERT_L(842, block);

        void* asset = xSTFindAssetByType(desc->assetType, i, &assetSize);
        if (!asset) {
            iprintf("...WARNING zSceneInitFunc_Default:;unable to find asset for object idx %d, base type %d\n", i, desc->baseType);
        }
        b = (xBase*)(block + i * offset);
        zSceneSet(b, base_idx);

        if (desc->objectInitFunc) {
            desc->objectInitFunc(b, asset);
        }

        zSceneObjHashtableAdd(b->id, b);

        base_idx++;
    }

    return base_idx;
}

#if !RAT && !ROTU
static U32 zSceneInitFunc_Duplicator(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    U8* block = NULL;
    S32 count = s->baseCount[desc->baseType];
    if (count) {
        block = (U8*)xMEMALLOC(count * sizeof(zDuplicator), 0, eMemMgrTag_Scene, 0);

        s->baseList[desc->baseType] = (xBase*)block;
    }

    for (S32 i = 0; i < count; i++) {
        zDuplicatorAsset* asset = (zDuplicatorAsset*)xSTFindAssetByType(desc->assetType, i, NULL);

        zDuplicator* dup = new (block + i * sizeof(zDuplicator)) zDuplicator;
        base_idx = dup->init(s, asset, base_idx);

        zSceneSet(dup, base_idx);

        xSceneAddEnt(s, (xEnt*)s->base[base_idx]);

        zSceneObjHashtableAdd(asset->id, dup);

        base_idx++;
    }

    return base_idx;
}
#endif

static U32 zSceneInitFunc_MovePoint(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;
    U32 assetSize = 0;

    count = s->baseCount[desc->baseType];

    zMovePoint* movpBlock = zMovePoint_GetMemPool(count, eMemMgrTag_Scene);
    if (movpBlock) {
        s->baseList[desc->baseType] = movpBlock;

        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = zMovePoint_GetInst(idx);

            xBaseAsset* basset = (xBaseAsset*)xSTFindAssetByType('MVPT', idx, &assetSize);

            zSceneSet(b, base_idx);

            zMovePointInit(zMovePoint_GetInst(idx), (xMovePointAsset*)basset);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }
    return base_idx;
}

#if !RAT && !ROTU
static U32 zSceneInitFunc_SBNPC(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = s->baseCount[desc->baseType];
    if (!count) {
        return base_idx;
    }

    s->baseList[desc->baseType] = NULL;
    for (S32 i = 0; i < count; i++) {
        xEntAsset* assdat = (xEntAsset*)xSTFindAssetByType('VIL ', i, NULL);
        xEnt* npc = zNPCMgr_createNPCInst(i, assdat);

        zSceneSet(npc, base_idx);

        xSceneAddEnt(s, (xEnt*)s->base[base_idx]);

        zSceneObjHashtableAdd(npc->id, npc);

        base_idx++;
    }

    return base_idx;
}
#endif

static U32 zSceneInitFunc_Player(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = s->baseCount[desc->baseType];

#if RAT || ROTU
    xASSERT_FMT_L(909, count == CURPLAYERS.size(), "Mismatch between players existing in the scene (%i) and players loaded from INI (%i)", count, CURPLAYERS.size());
#endif

    if (count) {
        zEnt* entBlock = (zEnt*)xMEMALLOC_L(count * sizeof(zEnt), 0, eMemMgrTag_Player, 0, 915);
        s->baseList[desc->baseType] = entBlock;
        for (S32 idx = 0; idx < count; idx++) {
#if RAT || ROTU
            xBase* b = CURPLAYERS[idx];
#else
            xBase* b = ZPLAYER;
#endif

            zSceneSet(b, base_idx);
            b->baseType = eBaseTypePlayer;

            b->baseFlags |= k_XBASE_IS_ENTITY;
#if RAT || ROTU
            xSceneAddEnt(s, (xEnt*)s->base[base_idx]);
#else
            if (idx == count - 1) {
                xSceneAddEnt(s, (xEnt*)s->base[base_idx]);
            }
#endif

            xEntAsset* asset = (xEntAsset*)xSTFindAssetByType('PLYR', idx, NULL);
            xASSERT_L(944, asset);
            b->id = asset->id;

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    } else {
        DBprintf(DBML_DBG, "zSceneInit: no player!!  that could cause problems.\n");
    }

    return base_idx;
}

static U32 zSceneInitFunc_Camera(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    if (count) {
        zCamMarker* camBlock = (zCamMarker*)xMEMALLOC_L(count * sizeof(zCamMarker), 0, eMemMgrTag_Camera, 0, 972);
        s->baseList[desc->baseType] = camBlock;
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = &camBlock[idx];

            xCamAsset* assetCam = (xCamAsset*)xSTFindAssetByType('CAM ', idx, NULL);

            zSceneSet(b, base_idx);

            zCamMarkerInit(b, assetCam);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_Surface(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    if (count) {
        s->baseList[desc->baseType] = xSurfaceGetByIdx(0);
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = xSurfaceGetByIdx(idx);

            zSceneSet(b, base_idx);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_Volume(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    zVolumeInit();

    if (count) {
        s->baseList[desc->baseType] = zVolumeGetVolume(0);
        for (S32 idx = 0; idx < count; idx++) {
            xBase* b = zVolumeGetVolume(idx);

#if !RAT && !ROTU
            zLightSetVolume((zVolume*)b);
#endif

            zSceneSet(b, base_idx);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static U32 zSceneInitFunc_LobMaster(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    return base_idx;
}

static U32 zSceneInitFunc_Dispatcher(zScene* s, zSceneObjectInstanceDesc* desc, U32 base_idx)
{
    S32 count = 0;

    count = s->baseCount[desc->baseType];

    if (count) {
        st_ZDISPATCH_DATA* dpat_pool;
        S32 idx;
        xBase* b;

        dpat_pool = zDispatcher_memPool(count);
        DECOMP_FORCEVREGS(dpat_pool);
        s->baseList[desc->baseType] = dpat_pool;
        for (idx = 0; idx < count; idx++) {
            b = zDispatcher_getInst(dpat_pool, idx);

            xEntAsset* asset = (xEntAsset*)xSTFindAssetByType('DPAT', idx, NULL);

            zSceneSet(b, base_idx);

            zDispatcher_Init((st_ZDISPATCH_DATA*)b, asset);

            zSceneObjHashtableAdd(b->id, b);

            base_idx++;
        }
    }

    return base_idx;
}

static void* CutsceneFindAssetCB(U32 ID); // UNUSED

void zSceneSet(xBase* b, S32 idx)
{
    xASSERT_L(1142, b != NULL && idx >= 0 && idx < globals.sceneCur->num_base);

    globals.sceneCur->base[idx] = b;
}

zEnv* gCurEnv;
static U32 sPipeSceneAssetID;

static void PipeCountStuffCB(RpAtomic* data, xModelPipe& pipe, U32)
{
    pipe.Flags = xModelBucket_HackPipeFlags(data, pipe.Flags, sPipeSceneAssetID);
    xModelLookupCount++;
}

static void PipeAddStuffCB(RpAtomic* data, xModelPipe& pipe, U32)
{
    xModelLookupList[xModelLookupCount].model = data;
    xModelLookupList[xModelLookupCount].Pipe = pipe;
    xModelLookupCount++;
}

static void PipeForAllSceneModels(void (*pipeCB)(RpAtomic*, xModelPipe&, U32))
{
    S32 i, j, k;

    S32 numModels = xSTAssetCountByType('MODL');
    for (i = 0; i < numModels; i++) {
        RpAtomic* model = (RpAtomic*)xSTFindAssetByType('MODL', i, NULL);
        xASSERT_FMT_L(1187, model,
                      "The n'th model (%d) failed model conversion or was not loaded properly.\nThis index includes models in BOOT, FONT, MNU4 and current scene.", i);
        if (model) {
            PKRAssetTOCInfo ainfo;
            U32 numSubObjects, remainSubObjBits, currSubObjBits;
            RpAtomic* tempmodel;
#if IN_JUL19
            static xModelPipe zeroPipe = { 0 };
#endif
            xSTGetAssetInfoByType('MODL', i, &ainfo);
            sPipeSceneAssetID = ainfo.aid;

            numSubObjects = 0;
            tempmodel = model;
            do {
                numSubObjects++;
                tempmodel = iModelFile_RWMultiAtomic(tempmodel);
            } while (tempmodel);

            xASSERT_FMT_L(1212, (numSubObjects <= 31),
                          "Model 0x%08X '%s' (size: %d [+>%4d])\nhas >31 sub-meshes (atomics)?!?\nDon't tell programmers, they'll remove _your_ atomics", ainfo.aid, xSTAssetName(ainfo.aid), ainfo.size, numSubObjects * sizeof(xModelInstance));
            remainSubObjBits = (1 << numSubObjects) - 1;

            for (j = 0; j < xModelPipeNumTables; j++) {
                for (k = 0; k < xModelPipeCount[j]; k++) {
                    if (ainfo.aid == xModelPipeData[j][k].ModelHashID || ainfo.aid == xStrHashCat(xModelPipeData[j][k].ModelHashID, ".dff")) {
#if RAT || ROTU
                        static U32 modelToCheck = HASH_glass_tubing_mm;
                        if (ainfo.aid == modelToCheck) {
                            S32 asdf = 123;
                        }
#endif

                        currSubObjBits = remainSubObjBits & xModelPipeData[j][k].SubObjectBits;
                        if (currSubObjBits) {
                            pipeCB(model, xModelPipeData[j][k].Pipe, currSubObjBits);

                            if ((xModelPipeData[j][k].Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_CLONE) {
                                if (iModelNumBones(model)) {
                                    xFAIL_FMT_L(1240,
                                                "The model '%s' has animation data and therefore should not use the CLONE pipeline. Change it to use the CLIP pipeline in default.pipespec. Forcing CLIP pipeline.", xSTAssetName(ainfo.aid));
                                    xModelPipeData[j][k].Pipe.Flags &= ~(xModelPipeData[j][k].Pipe.Flags & ePIPELINE_CLONE);
                                    xModelPipeData[j][k].Pipe.Flags |= ePIPELINE_CLIP;
                                }
                            }
                        }

                        remainSubObjBits &= ~currSubObjBits;
                        if (!remainSubObjBits) {
                            goto next_model;
                        }
                    }
                }
            }

            if (remainSubObjBits) {
#if IN_JUL19
                pipeCB(model, zeroPipe, remainSubObjBits);
#else
                pipeCB(model, modelDefaultPipe, remainSubObjBits);
#endif
            }
        }
    next_model:;
    }
}

void zScenePipeForAllNonSceneModels()
{
    static bool ScenePipeForAllNonSceneModelsCalled = false;

    if (!ScenePipeForAllNonSceneModelsCalled) {
        xModelInit();

        xModelPipeNumTables = xSTAssetCountByType('PIPT');
        xASSERT(xModelPipeNumTables < MAX_PIPE_TABLES);
        for (S32 i = 0; i < xModelPipeNumTables; i++) {
            void* data = xSTFindAssetByType('PIPT', i, NULL);
            xASSERT(data);
            xModelPipeCount[i] = *(S32*)data;
            xModelPipeData[i] = (xModelPipeTable*)((S32*)data + 1);
        }

        xModelLookupCount = 0;
        PipeForAllSceneModels(PipeCountStuffCB);
        if (xModelLookupCount) {
            xModelLookupList = (xModelPipeLookup*)xMEMALLOC(xModelLookupCount * sizeof(xModelPipeLookup), 0, eMemMgrTag_Model, 0);
            xModelLookupCount = 0;
            PipeForAllSceneModels(PipeAddStuffCB);
        }

        xModelBucket_PreCountReset();
        PipeForAllSceneModels(xModelBucket_PreCountBucket);
        xModelBucket_PreCountAlloc(512);
        PipeForAllSceneModels(xModelBucket_InsertBucket);
        xModelBucket_Init();

        ScenePipeForAllNonSceneModelsCalled = true;
    }
}

static U32 BaseTypeNeedsUpdate(U8 baseType)
{
    if (baseType == eBaseTypeUnknown || baseType == eBaseTypePlayer || baseType == eBaseTypeEnv ||
        baseType == eBaseTypeCamera || baseType == eBaseTypeStatic || baseType == eBaseTypeMovePoint ||
        baseType == eBaseTypeBubble || baseType == eBaseTypePortal || baseType == eBaseTypeGroup ||
        baseType == eBaseTypeSFX || baseType == eBaseTypeFFX || baseType == eBaseTypeVFX ||
        baseType == eBaseTypeCounter || baseType == eBaseTypeProj || baseType == eBaseTypeHUD_image ||
        baseType == eBaseTypeVolume || baseType == eBaseTypeDispatcher || baseType == eBaseTypeCond ||
        baseType == eBaseTypeUI || baseType == eBaseTypeProjectileType || baseType == eBaseTypeLobMaster ||
        baseType == eBaseTypeCutsceneMgr || baseType == eBaseTypeHud || baseType == eBaseTypeNPCProps ||
#if RAT || ROTU
        baseType == eBaseTypeNPC ||
#endif
        baseType == eBaseTypeParticleEmitterProps || baseType == eBaseTypeCruiseBubble ||
        baseType == eBaseTypeTextBox || baseType == eBaseTypeTalkBox || baseType == eBaseTypeTaskBox ||
        baseType == eBaseTypeBoulderGenerator || baseType == eBaseTypeNPCSettings || baseType == eBaseTypeTurret) {
        return FALSE;
    }
    return TRUE;
}

struct iAnimFile;

U32 gTransitionSceneID;

#if ROTU
namespace {
bool gMriOnTheLeft;
bool gSwitchedPlayersOnInit;
U32 gLastSceneID;
} // namespace
#endif

#if !IN_JUL19
bool gInSceneResetOrInit;
#endif

#if ROTU
void zSceneSetLastSceneID(U32 value)
{
    gLastSceneID = value;
}

void zSceneRestorePlayersOnInit()
{
    gSwitchedPlayersOnInit = false;
}

bool zSceneSwitchedPlayersOnInit()
{
    return gSwitchedPlayersOnInit;
}

void zSceneSwitchPlayersConfig(U32 sceneID)
{
    if (sceneID != IDTAG('M','N','U','S')) {
        if (gLastSceneID != IDTAG('M','N','U','S')) {
            if (xTRCPadCountWereActiveTotal() == 2) {
                if ((gMriOnTheLeft && !zConfigIsMRIOnLeft(sceneID)) || (!gMriOnTheLeft && zConfigIsMRIOnLeft(sceneID))) {
                    zConfigSwitchPlayers(sceneID);
                    gSwitchedPlayersOnInit = true;
                }
            }
        } else {
            gLastSceneID = 0;
        }
    }
}
#elif ALLGAMES_SUPPORT
// ADDED (evilengine, --allgames): Rise of the Underminer's HUD asks whether the scene swapped its two players to keep
// them on the sides they had; Ratatouille's scenes never swap them
void zSceneRestorePlayersOnInit()
{
}

bool zSceneSwitchedPlayersOnInit()
{
    return false;
}
#endif
#line 1197

#define SCOBJ_HASHTABLE_SIZE (1 << 12)

static void zSceneObjHashtableInit(S32 nobj);
static S32 zSceneObjHashtableUsage();
#if IN_JUL19
static void zSceneAutoSave();
#endif
static void zSceneObjHashtableExit();
static xBase* zSceneExitSoundIteratorCB(xBase* b, zScene*, void*);

void zSceneInit(U32 theSceneID, S32 reloadInProgress)
{
#if DEBUG || RELEASE
    char scenename[8];
    SCENEIDSTR(theSceneID, scenename);
    if (xglobals->MemTrackingLvl >= 1) {
        xMemMgrUsageTrackerDumpLog("%s : Scene Init Begin\n", scenename);
    }
    xModelBucket_InitBadSetModelsCheck();
#endif

#if !IN_JUL19
    gInSceneResetOrInit = true;
#endif

#if RAT || ROTU
    zJSPExtraData::ClearGroupAssociations();
#endif
    xDebugGraphSceneEnter();

#if RAT
    zPlayerLoadHIP(theSceneID);
#endif

    IncrementTweakReloadIndex();

#if !RAT && !ROTU
    zPlayerLoadHIP(theSceneID);
#endif

    xTRACE_FUNCTION_TIME_L(1456, __FILE__);

#if ROTU
    zPlayerSceneInit(theSceneID);
#endif

    F32 pdone;
    zScene* s;
    S32 i;
    U8 rgba_bkgrd[4] = { 0xF, 0xF, 0xF, 0x0 };

    gTransitionSceneID = theSceneID;
    gOccludeCount = 0;

    char* pSceneId = (char*)&theSceneID;
    pSceneId[0] = xToUpper(pSceneId[0]);
    pSceneId[1] = xToUpper(pSceneId[1]);
    pSceneId[2] = xToUpper(pSceneId[2]);
    pSceneId[3] = xToUpper(pSceneId[3]);

    ZSCENE_PRINT(DBML_DBG, "--------------------------------\n");
    ZSCENE_PRINT(DBML_DBG, "-- ENTER --   %4s   -- ENTER --\n", xUtil_idtag2string(theSceneID));
    ZSCENE_PRINT(DBML_DBG, "--------------------------------\n\n");

    xFogClearFog();

#if DEBUG
    sDebugSceneSwitchCount++;
#endif

    if (!reloadInProgress) {
        sMemDepthSceneStart = xMemPushBase();
    }

#if RAT || ROTU
    zSparkSceneEnter();
#endif
    zGameScreenTransitionBegin();
#if RAT || ROTU
    zAnimCustomInit(64);
#endif

    zNPCMgr_sceneInit();
#if !RAT && !ROTU
    zNPC::navigation_mesh_driven::reset();
    zTrainCar::Reset();
    zTrainPathJunction::Reset();
#endif
#if RAT
    zNPCManagerSceneInit();

    zHUDCompassController::Init();
    zButtonMasherController::Init();
#endif

    xModelBlur::scene_enter();
#if RAT || ROTU
    zFX::light_dust::setup();
#endif

    F32 percentageInc = 2.0f;
    pdone = percentageInc;

    if (!reloadInProgress) {
        zGameScreenTransitionUpdate(pdone, "... scene preload ...\n");

        bool loaded = false;
        loaded = zSceneLoadPackFile(theSceneID, 2, false);
    }

    sMemDepthJustHIPStart = xMemPushBase();

    s = globals.sceneCur = (zScene*)xMEMALLOC_L(sizeof(zScene), 0, eMemMgrTag_Scene, 0, 1592);
#if RAT || ROTU
    xSceneInit(s, 200, 448, 2048, 2068, 384);
#else
    xSceneInit(s, 200, 2048, 2068, 384);
#endif
    s->env = (xEnv*)xMEMALLOC_L(sizeof(xEnv), 0, eMemMgrTag_EnvSpatial, 0, 1596);
    xASSERT_L(1597, s->env);

    s->sceneID = theSceneID;

#if RAT
    zComponentTypes_SceneInit();
#endif

    iTime time = iTimeGet();
    xOutInfo(__FILE__, "zScene: PreLoading scene %s at %f (%ld)\n", xUtil_idtag2string(theSceneID),
             iTimeDiffSec(time), time);

    zSceneLoadPackFile(theSceneID, 1, false);

    pdone += percentageInc;
    zGameScreenTransitionUpdate(pdone, "...initializing scene - sound\n");

    s->parameters = NULL;
    S32 numDynAsset = xSTAssetCountByType('DYNA');
    for (i = 0; i < numDynAsset; i++) {
#if IN_JUL19
        xDynAsset* asset = (xDynAsset*)xSTFindAssetByType('DYNA', i, NULL);
#else
        U32 asset_size;
        xDynAsset* asset = (xDynAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
#endif
        if (asset->type == HASH_Property_Scene) {
            s->parameters = (zSceneParameters*)asset;
#if !IN_JUL19
            xDynAssetValidateMin_L(1650, *s->parameters, asset_size, zSceneParameters,
                                   zSceneParameters::type_name());
#endif
            break;
        }
    }

    if (!s->parameters) {
        s->parameters = (zSceneParameters*)xMEMALLOC_L(sizeof(zSceneParameters), 0, eMemMgrTag_Scene, 0, 1658);
        memset(s->parameters, 0, sizeof(zSceneParameters));
        s->parameters->bombCount = 20;
        s->parameters->extraIdleDelay = 5;
        s->parameters->hdrGlow = 10;
        s->parameters->hdrDarken = 80;
        s->parameters->uDefaultMusicHash = 0;
        s->parameters->flags = 0;
#if !IN_JUL19
        s->parameters->lodFadeDistance = 4.0f;
#endif
    }

#if DEBUG || RELEASE
#if !IN_JUL19
    xMemMgrSetDeptMaxMem(0, globals.sceneCur->parameters->maxAnimationMem);
    xMemMgrSetDeptMaxMem(1, globals.sceneCur->parameters->maxArtMem);
    xMemMgrSetDeptMaxMem(2, globals.sceneCur->parameters->maxDesignMem);
    xMemMgrSetDeptMaxMem(3, globals.sceneCur->parameters->maxProgrammingMem);
#endif
#endif

    s->parameters->idle03Extras = (xAnimFile**)((U32)s->parameters + sizeof(xDynAsset) + (U32)s->parameters->idle03Extras);

    U32 idleWrite = 0;
    for (U32 j = 0; j < s->parameters->idle03ExtraCount; j++) {
        iAnimFile* raw = (iAnimFile*)xSTFindAsset((U32)s->parameters->idle03Extras[j]);

        xASSERT_FMT_L(1687, raw != NULL, "Extra animation %08X not found",
                      s->parameters->idle03Extras[j]);
        if (raw)
            s->parameters->idle03Extras[idleWrite++] = xAnimFileNew(raw, "");
    }
    s->parameters->idle03ExtraCount = idleWrite;

    s->parameters->idle04Extras = (xAnimFile**)((U32)s->parameters + sizeof(xDynAsset) + (U32)s->parameters->idle04Extras);

    idleWrite = 0;
    for (U32 j = 0; j < s->parameters->idle04ExtraCount; j++) {
        iAnimFile* raw = (iAnimFile*)xSTFindAsset((U32)s->parameters->idle04Extras[j]);

        xASSERT_FMT_L(1703, raw != NULL, "Extra animation %08X not found",
                      s->parameters->idle04Extras[j]);
        if (raw)
            s->parameters->idle04Extras[idleWrite++] = xAnimFileNew(raw, "");
    }
    s->parameters->idle04ExtraCount = idleWrite;

    iSndInitSceneLoaded();

    xSndMgrSceneInit();

#if !RAT && !ROTU
    xPadRumbleEnable(globals.currentActivePad, globals.option_vibration);
#endif

    zHud::hud_system::instance().init();
    xtextbox::clear_layout_cache();

    xSTSwitchScene(theSceneID, NULL, NULL);

    globals.sceneCur->resolvID = zSceneFindObject;
    globals.sceneCur->id2Name = zSceneGetName;
    globals.sceneCur->base2Name = zSceneGetName;

#if !RAT && !ROTU
    g_xSceneCur = globals.sceneCur;
#endif

    xModelPipeNumTables = xSTAssetCountByType('PIPT');
    xASSERT_L(1752, xModelPipeNumTables < MAX_PIPE_TABLES);
    for (S32 i = 0; i < xModelPipeNumTables; i++) {
        void* data = xSTFindAssetByType('PIPT', i, NULL);
        xASSERT_L(1756, data);
        xModelPipeCount[i] = *(S32*)data;
        xModelPipeData[i] = (xModelPipeTable*)((S32*)data + 1);
    }

    xModelLookupCount = 0;
    PipeForAllSceneModels(PipeCountStuffCB);
    if (xModelLookupCount) {
        xModelLookupList = (xModelPipeLookup*)xMEMALLOC_L(xModelLookupCount * sizeof(xModelPipeLookup), 0, eMemMgrTag_Model, 0, 1765);
        xModelLookupCount = 0;
        PipeForAllSceneModels(PipeAddStuffCB);
    }

    add_scene_tweaks();

#if !IN_JUL19
    iTRC_CHECK_L(1773);
#endif

    xModelBucket_PreCountReset();
    PipeForAllSceneModels(xModelBucket_PreCountBucket);
    xModelBucket_PreCountAlloc(512);
    PipeForAllSceneModels(xModelBucket_InsertBucket);
    xModelBucket_Init();
#if !IN_JUL19
    iTRC_CHECK_L(1782);
#endif

    xRenderSceneEnter();
    xScrFX_PulseGlaresReset();
    xFXHighDynamicRangeSceneEnter();

    xPTankPoolSceneEnter();
    xParticleBatchSceneEnter();
#if !IN_JUL19
    zParticleCustomSceneEnter();
#endif

    xhud::widget::scene_enter();

    xDecal::scene_enter();
    xDecalInit();

#if RAT || ROTU
    zScreenWarp::SceneEnter();
#endif
    xScreenWarp::scene_enter();

#if RAT || ROTU
    xLightSceneInit();
#endif
    xShadowSimple_Reset();

    zDispatcher_scenePrepare();

    zAnimListInit();

#if RAT || ROTU
    zGooInit(24);
#endif

    xModelWarpSceneEnter();

#if ROTU || ALLGAMES_SUPPORT
    zNPCMgr_findFX();
#endif

    zGameScreenTransitionUpdate(100.0f, "...initializing scene - base types\n");

    for (i = 0; i < eBaseTypeCount; i++) {
        s->baseCount[i] = 0;
        s->baseList[i] = NULL;
    }

    zCollGeom_Init();

    ztextbox::init();
    ztalkbox::init();
    ztaskbox::init();
    z::symbol::init();

#if !RAT && !ROTU
    zTurret_SceneEnter();
#endif

#if !RAT
    bulletmark_mgr.init();
#endif

    zPickup::SceneSetup();
    zGrass::scene_enter();
    zUIIncrediblesSceneSetup();

    zDustSceneEnter();

    zLaserBeam::scene_enter();
#if !IN_JUL19
    zSmashRingSceneEnter();
    zShrapnelEmitterSceneEnter();
    zTransientModelSceneEnter();
#endif
    zFrozoneIceSceneEnter();
#if RAT && ALLGAMES_SUPPORT
    zFXFreezeNPC::Init();
    zFrostEffect::Init(); // Frozone's freezing (docs/allgames.md, stage 3)
    zFrozoneBlast::SceneEnter();
    zFreezableObject::SceneEnter();
#endif
#line 1529
#if ROTU
    zFrostEffect::Init();
    zFXFreezeNPC::Init();
    zFrozoneBlast::SceneEnter();
    zFreezableObject::SceneEnter();
#endif

    xCounterInit();
    zSurfaceInit();
#if RAT || ROTU
    xOneLiner::SceneInit();
#endif

#if !(DEBUG || RELEASE)
    xDrawTextInit(0, 0);
#else
    xDrawTextInit(1000, 40);
#endif

#if !IN_JUL19
    iTRC_CHECK_L(1882);
#endif

    xModelInstStaticAlloc = TRUE;

    s->num_base = 0;
    i = 0;
    while (sInitTable[i].name) {
        xASSERT_L(1892, sInitTable[i].baseType >= 0);
        xASSERT_L(1893, sInitTable[i].baseType < eBaseTypeCount);

        S32 typeCount = xSTAssetCountByType(sInitTable[i].assetType);

        s->baseCount[sInitTable[i].baseType] = typeCount;
        s->num_base += typeCount;

        if (sInitTable[i].querySubObjects) {
            for (S32 j = 0; j < typeCount; j++) {
                s->num_base += sInitTable[i].querySubObjects(xSTFindAssetByType(sInitTable[i].assetType, j, NULL));
            }
        }

        i++;
    }

#if RAT
    zModule::Mgr_ScenePrepare();
#endif

    add_dynamic_types(*s);
#if !IN_JUL19
    iTRC_CHECK_L(1924);
#endif

    zAnimCacheClear();

#if RAT || ROTU
    zLightweightManager::Setup();
#if RAT
    zMiniGameManager::SceneInit();
    zPlayerSceneInit(theSceneID);
#endif
    zConversationInit();
#else
    z::lightweight_manager::setup();
#endif

#if !IN_JUL19
    iTRC_CHECK_L(1940);
#endif

#if RAT
    S32 total_npcs = 0;
    S32 total_new_npcs = zNPCManagerAllocateNPCs();
    S32 total_old_npcs = zNPCMgr_preCreateNPCs();
    total_npcs = total_new_npcs + total_old_npcs;
#elif ROTU
    S32 total_npcs = zNPCMgr_preCreateNPCs();
#else
    S32 total_npcs = xSTAssetCountByType('VIL ');
    S32 duplicator_number = xSTAssetCountByType('DUPC');
    for (S32 i = 0; i < duplicator_number; i++) {
        zDuplicatorAsset* asset = (zDuplicatorAsset*)xSTFindAssetByType('DUPC', i, NULL);
        total_npcs += asset->maximum_in_game;
        if (((xEntNPCAssetIN*)(asset + 1))->npcModel) {
            total_npcs++;
        }
    }
#endif

#if RAT || ROTU
    s->baseCount[eBaseTypeNPC] = total_npcs;
    s->num_base += total_npcs;
#endif

#if RAT
    zNPCManagerScenePrepare(total_new_npcs);
    zNPCMgr_scenePrepare(total_old_npcs);
#else
    zNPCMgr_scenePrepare(total_npcs);
#endif

#if !IN_JUL19
    iTRC_CHECK_L(1959);
#endif

    xAnimTempTransitionInit(total_npcs * 2 + 16);
    xAnimTempStateInit(total_npcs * 2 + 16);

    xVALIDATE_L(1965, s->num_base > 0);
    if (s->num_base)
        s->base = (xBase**)xMEMALLOC_L(s->num_base * sizeof(xBase*), 0, eMemMgrTag_Scene, 0, 1967);
    else
        s->base = NULL;

    zSceneObjHashtableInit(SCOBJ_HASHTABLE_SIZE);

    xASSERT_L(1975, s->num_base <= SCOBJ_HASHTABLE_SIZE);

#if RAT
    zModule::Mgr_SceneInit();
#endif

    zPlatform_ScenePrepare();

#if !RAT && !ROTU
    zParticleSceneEnter();
#endif

    xFFXPoolInit(12);
    xFFXShakePoolInit(3);
    xFFXRotMatchPoolInit(1);

    xEntSceneInit();

#if !RAT && !ROTU
    zLightSetVolume(NULL);
#endif

#if DEBUG || RELEASE
    xEntMotionDebugInit(
        s->baseCount[eBaseTypePlatform] + s->baseCount[eBaseTypePendulum] + s->baseCount[eBaseTypeButton]);
#endif

    xPartitionReset();

    xFXRibbon::scene_enter();
#if !IN_JUL19
    zSmokeSceneEnter();
#endif

    zCamMarkerSceneEnter();

    S32 base_idx = 0;

#if !IN_JUL19
    iTRC_CHECK_L(2011);
#endif

    i = 0;
    while (sInitTable[i].name) {
        if (sInitTable[i].func) {
            base_idx = sInitTable[i].func(s, &sInitTable[i], base_idx);
        }
        i++;
    }
#if !IN_JUL19
    iTRC_CHECK_L(2023);
#endif

#if RAT || ROTU
    zParticleSceneEnter();
#endif

    base_idx = init_dynamic_types(*s, base_idx);

#if RAT || ROTU
    zNPCMgr_findRumbles();

    s->baseList[eBaseTypeNPC] = NULL;

#if RAT
    zNPCManagerLoadNPCs();
    zNPCManagerRegisterNPCs(s, &base_idx);
#endif

#if ALLGAMES_SUPPORT
    zAllGames_Trace("allgames: creating NPCs\n"); // ADDED (evilengine, --allgames)
#endif
#line 1715
    zNPCAsset_CreateNPCs();
    zNPCAsset_RegisterNPCs(s, &base_idx);
#if ALLGAMES_SUPPORT
    zAllGames_Trace("allgames: NPCs created\n");
#endif
#endif
#line 1718

#if !IN_JUL19
    iTRC_CHECK_L(2048);
#endif

    s->num_update_base = 0;
    for (i = 0; i < s->num_base; i++) {
        if (s->base[i] && BaseTypeNeedsUpdate(s->base[i]->baseType)) {
            s->num_update_base++;
        }
    }
    s->update_base = (xBase**)xMEMALLOC_L(s->num_update_base * sizeof(xBase*), 0, eMemMgrTag_Scene, 0, 2062);
    S32 curidx = 0;
    for (i = 0; i < s->num_base; i++) {
        if (s->base[i] && BaseTypeNeedsUpdate(s->base[i]->baseType)) {
            s->update_base[curidx++] = s->base[i];
        }
    }

    xModelInstStaticAlloc = FALSE;

#if !IN_JUL19
    iTRC_CHECK_L(2075);
#endif

    zGameScreenTransitionEnd();

    S32 nobj = zSceneObjHashtableUsage();

#if RAT || ROTU
    xLightResolveLinks();
#else
    zLightResolveLinks();
#endif

#if DEBUG && RAT
    zEditorLinkInit();
#endif

    zRenderStateInit();

    zLightningInit();

#if RAT || ROTU
    zParCmdFindClipVolumes();

    zShrapnel_SceneInit(globals.sceneCur);

    static xTWEAKABLE U32 num_ribbons = 32;
#else
    zShrapnel_SceneInit(globals.sceneCur);

    static xTWEAKABLE U32 num_ribbons = 16;
#endif
    zFXRibbonPoolInit(num_ribbons);

    zGrapple_SceneInit(globals.sceneCur);

#if RAT
    zMiniME::SceneEnter(globals.sceneCur);
#endif

    zInteraction_SceneInit(globals.sceneCur);

#if RAT || ROTU
    zCheckpoint::SceneInit(globals.sceneCur);
#endif

    zParticleFXCommon_SceneInit();

#if !RAT && !ROTU
    zCombo_Setup();
#endif
#if !RAT && !IN_JUL19
    zBulletTime_Init();
#endif

    xScrFxLensFlare_SceneEnter();

    zCameraTweakGlobal_Reset();

    zActionLineInit();

#if IN_JUL19
    xShadowManager_Init(total_npcs + 10);
#else
    xScrFxLetterboxReset();

    S32 maxPolys, maxCaches = 6;
    switch (globals.sceneCur->sceneID) {
#if RAT || ROTU
    case IDTAG('B','1','1','1'):
    case IDTAG('B','1','1','2'):
    case IDTAG('B','2','1','1'):
    case IDTAG('B','2','1','2'):
    case IDTAG('B','3','1','1'):
    case IDTAG('B','3','1','2'):
    case IDTAG('C','C','1','1'):
    case IDTAG('C','C','1','2'):
    case IDTAG('D','D','1','1'):
    case IDTAG('D','D','1','2'):
    case IDTAG('D','D','1','3'):
    case IDTAG('M','M','1','2'):
    case IDTAG('M','T','1','3'):
    case IDTAG('R','F','1','1'):
    case IDTAG('R','F','1','3'):
    case IDTAG('U','T','1','1'):
    case IDTAG('U','T','1','2'):
    case IDTAG('U','T','1','3'):
    case IDTAG('U','T','1','4'):
    case IDTAG('U','T','1','5'):
    case IDTAG('U','W','1','1'):
    case IDTAG('U','W','1','2'):
    case IDTAG('U','W','1','3'):
        maxPolys = 0x2000;
        break;
#else
    case IDTAG('H','S','0','1'):
        maxPolys = 0x580;
        break;
    case IDTAG('N','I','0','3'):
        maxPolys = 0x200;
        break;
    case IDTAG('N','J','0','3'):
        maxPolys = 0x180;
        break;
#endif
    default:
        maxPolys = 0x100;
        break;
    }

#if RAT || ROTU
    switch (globals.sceneCur->sceneID) {
    }

    maxCaches = 3;
#elif !IN_SEP12 && !IN_SEP13
    switch (globals.sceneCur->sceneID) {
    case IDTAG('H','S','0','1'):
        maxCaches = 6;
        break;
    default:
        maxCaches = 3;
        break;
    }
#endif

#if IN_SEP12 || IN_SEP13
    xShadowManager_Init(total_npcs + 10, maxPolys);
#else
    xShadowManager_Init(total_npcs + 10, maxPolys, maxCaches);
#endif

    iTRC_CHECK_L(2185);
#endif

    xQuickCullInit(xEntGetAllEntsBox());
    zGridInit(s);
#if !IN_JUL19
    iTRC_CHECK_L(2191);
#endif
#if RAT || ROTU
    zSpecialTriggersTree::SceneEnter();
#endif
    zTransient::scene_enter();
    xLightVolume::scene_enter();
#if IN_JUL19
    zSmokeSceneEnter();
#endif
    zSplashSceneEnter();
    zFlameEmitter::scene_enter();
    zSpotlight::scene_enter();
#if !RAT && !ROTU
    zSparkSceneEnter();
#endif

    zCombatInit();
    zCombatSystemReset();
#if !RAT || ALLGAMES_SUPPORT
    zNPCCombatReset();
#endif

    zReticle_Init();

    S32 lkitCount = xSTAssetCountByType('LKIT');
    void* lkitData;
#if RAT || ROTU
    for (i = 0; i < lkitCount; i++) {
        lkitData = xSTFindAssetByType('LKIT', i, NULL);
        xASSERT_L(2210, lkitData);
        xLightKit_Prepare(lkitData);
    }
#else
    for (S32 i = 0; i < lkitCount; i++) {
        lkitData = xSTFindAssetByType('LKIT', i, NULL);
        xLightKit_Prepare(lkitData);
    }
#endif

    xFXHighDynamicRangeSetBackgroundDefault(s->parameters->hdrGlow, s->parameters->hdrDarken, true);

#if !RAT && !ROTU
    pDiskIndicator = new (eMemStaticType_0, 0) zHud::DiskIndicator;
    zHud::hud_system::instance().add(pDiskIndicator);
#endif
#if !RAT && !ROTU && !IN_JUL19
    globals.timeMultiplier = 1.0f;
#endif

    for (i = 0; i < s->baseCount[eBaseTypePlatform]; i++) {
        zPlatform* pobj = (zPlatform*)s->baseList[eBaseTypePlatform];
        xASSERT_L(2230, pobj);
        zPlatform_ReReset(pobj, s);
    }

#if !IN_JUL19
    zScene_SetMinVSync();
#endif

    globals.sceneCur->enableDrawing = true;

#if RAT || ROTU
    xTWEAK_BOOL("Debugging Options|Enable Scene Drawing", &globals.sceneCur->enableDrawing, NULL,
                NULL, 0);
    xTWEAK_BOOL("Debugging Options|Draw TV Safe Area", &DRAW_SAFE_AREA, NULL, NULL, 0);
#endif

    iSndSuspendCD(FALSE);

#if !IN_JUL19
    iTRC_CHECK_L(2262);
    gInSceneResetOrInit = false;
#endif

#if DEBUG || RELEASE
    if (xglobals->MemTrackingLvl >= 1) {
        xMemMgrUsageTrackerDumpLog("%s : Scene Init Complete\n", scenename);
    }
#endif

#if RAT || ROTU
    S32 navMeshCount = xSTAssetCountByType('NGMS');
    for (i = 0; i < navMeshCount; i++) {
        xNavigationMeshAsset* navMesh = (xNavigationMeshAsset*)xSTFindAssetByType('NGMS', i, NULL);
        if (!navMesh)
            xFAIL_MSG_L(2278, "navMesh == NULL");
        else
            navMesh->RegisterAllEntities();
    }

    xNavigationMeshAsset::SceneInit();

#if ROTU
    zSceneSwitchPlayersConfig(theSceneID);
#endif

    zEntTriggerSceneEnter();
#endif

#if ROTU
    zNPCProjectileGrub::GetSystem();
    zNPCProjectileTrackingGrub::GetSystem();
    zNPCProjectileExplodingGrub::GetSystem();
    zNPCProjectileMetalSheet::GetSystem();

    zDestructibleAsset_Reset_HACK();
#endif
#if RAT && ALLGAMES_SUPPORT
    zNPCProjectileExplodingGrub::GetSystem(); // Rise of the Underminer's Underminer drill throws them
#endif
#line 1986
}

#if !IN_JUL19
void zScene_SetMinVSync()
{
#if CRASH_SUPPORT
    // 60 fps in every scene: EvilEngine's updates follow the clock, and GOOL keeps the
    // PS1's 30 Hz (Crash entities, zGoolObject) with its objects drawn smoothly in between (zGoolRender)
    globals.minVSyncCnt = 1;
#else
#line 1991
    if (zGameIsPaused()) {
        globals.minVSyncCnt = 1;
        return;
    }

    switch (globals.sceneCur->sceneID) {
    case IDTAG('B','M','0','1'):
    case IDTAG('C','I','0','3'):
    case IDTAG('F','T','0','1'):
    case IDTAG('F','T','0','3'):
    case IDTAG('F','T','0','4'):
    case IDTAG('H','S','0','1'):
    case IDTAG('L','D','0','1'):
    case IDTAG('L','D','0','4'):
    case IDTAG('N','I','0','1'):
    case IDTAG('N','I','0','3'):
    case IDTAG('N','J','0','1'):
    case IDTAG('N','J','0','2'):
    case IDTAG('N','J','0','3'):
    case IDTAG('O','M','0','1'):
    case IDTAG('O','M','0','3'):
    case IDTAG('O','M','0','4'):
    case IDTAG('R','S','0','1'):
        globals.minVSyncCnt = 2;
        break;
    default:
        globals.minVSyncCnt = 1;
        break;
    }
#endif
#line 2020
}
#endif
#line 2022

void zSceneExit(S32 beginReload)
{
    xTRACE_FUNCTION_TIME_L(2342, __FILE__);

#if RAT || ROTU
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->SceneExit(globals.sceneCur);
    }

#if RAT && ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): Rise of the Underminer's HUD manager is made with its scene's UI; forget it so the
    // next scene's pickups don't reach it (a Ratatouille scene has none)
    in2::pUICustomHUDManager = NULL;
#endif
#line 2032
#if RAT
    zNPCGateMgr::SceneExit();
#else
    gMriOnTheLeft = CURPLAYERS.GetMrI()->IsUsingLeftHUD();
    pUICustomGenericHUDManager->ResetUVs();
#endif
    zNPCMgr_sceneExit();
#if CRASH_SUPPORT
    zGoolObject_SceneExit();
#endif
#line 2039
#if RAT
    zNPCManagerSceneExit();

    zPlayerLocationPlatformConnector::Exit();
#endif
#endif
#line 2045

#if !IN_JUL19
    if (globals.cmgr) {
        zCutsceneMgrFinishExit(globals.cmgr);
    }
#endif

    xLightKit_Enable(NULL, xglobals->currWorld);

#if RAT || ROTU
    xLightSceneExit();
#endif

    zLaserBeam::additional_lasers = NULL;
    zScene* s = globals.sceneCur;
#if !RAT && !ROTU && !IN_JUL19
    zHud::DashMeter::pDashMeter = NULL;
#endif
    xASSERT_L(2374, s);

    zGridExit(s);

    zSceneForAllBase(zSceneExitSoundIteratorCB, (void*)NULL);

#if RAT || ROTU
    zLightweightManager::Exit();
#else
    z::lightweight_manager::exit();
#endif

#if RAT || ROTU || IN_RETAIL
    iFMVSceneExit();
#endif

    xSndMgrSceneExit();

    iSndSuspendCD(TRUE);

    iFuncProfileDump();

    RpWorld* world = s->env->geom->world;

    xModel_SceneExit(world);
    zFX_SceneExit(world);
    zFXRibbonPool_SceneReset();

    xFXHighDynamicRangeSceneExit();
#if RAT || ROTU
    zNavigationMesh::SceneEnd();
#endif

#if RAT
    zHeistManager::Exit();
    zMiniME::SceneExit();
#endif

    zEntEventAll(NULL, 0, eEventRoomEnd);

    zEntEventAll(NULL, 0, eEventSceneEnd);

#if RAT || ROTU
    zSceneForAllBase(xParSysExit, eBaseTypeParticleSystem);
#endif

#if RAT
    zModule::Mgr_SceneExit();
#endif

    if (globals.sceneCur->pendingPortal) {
        char nextScene[8], curScene[8];

        strcpy(nextScene, xUtil_idtag2string(globals.sceneCur->pendingPortal->passet->sceneID));
        strcpy(curScene, xUtil_idtag2string(globals.sceneCur->sceneID));
        if (curScene[0] == nextScene[3]) {
            DECOMP_FORCEVREGS(0);
        }
    }

    gOccludeCount = 0;

    if (globals.sceneCur->sceneID != SCENE_ID_MNU_START) {
        iprintf("zSceneExit:: save room and scene state\n");
        zSceneSave(s);
    }

    zSurfaceExit();
#if !RAT && !ROTU
    zLightDestroyAll();
#endif
    xEntSceneExit();

    zUIMgrExit(s);

#if DEBUG || RELEASE
    xEntMotionDebugExit();
#endif

    zSceneObjHashtableExit();

    xModelBucket_Deinit();

    zHud::hud_system::instance().destroy();
    zAnimListExit();

#if RAT || ROTU
    zGooExit();
#endif

#if RAT
    zModule::Mgr_SceneFinish();
#endif

    zNPCMgr_sceneFinish();
#if RAT
    zNPCManagerSceneFinish();
#endif

    zDispatcher_sceneFinish();
    zFlameEmitter::scene_exit();
    zSpotlight::scene_exit();

    zLaserBeam::scene_exit();
    zFrozoneIceSceneExit();
#if !IN_JUL19
    zSmashRingSceneExit();
    zShrapnelEmitterSceneExit();
    zTransientModelSceneExit();
#endif
    xModelWarpSceneExit();
    xModelBlur::scene_exit();
    zSplashSceneExit();
    zSmokeSceneExit();
    xLightVolume::scene_exit();
    zSparkSceneExit();
    zGrass::scene_exit();
    zWaterhoseMgr::Remove();
    zFlameThrowerMgr::Remove();
    timehandler_mgr.clear();

#if RAT || ROTU
    zPickup::SceneExit();
#endif

    iWaterSceneExit();

    zTransient::scene_exit();

    xDecalDestroy();
    xDecal::scene_exit();

    xScreenWarp::scene_exit();

#if DEBUG || RELEASE
    xDrawTextExit();
#endif

    xScrFxLensFlare_SceneExit();

    zParticleSceneExit();
    xParticleBatchSceneExit();
    xPTankPoolSceneExit();

#if RAT
    zComponentTypes_SceneExit();
#endif

    xRenderSceneExit();

    xDebugGraphSceneExit();

    if (beginReload) {
        xSTUnLoadSceneMany(globals.sceneCur->sceneID, 5);
        xMemPopBase(sMemDepthJustHIPStart);

#if DEBUG || RELEASE
        xDebugTweak_StaticReset();
#endif
        sMemDepthJustHIPStart = -1;
    } else {
        xSTUnLoadSceneMany(globals.sceneCur->sceneID, 7);

        globals.screen = NULL;

        xMemPopBase(sMemDepthSceneStart);

#if DEBUG || RELEASE
        xDebugTweak_StaticReset();
#endif
        sMemDepthSceneStart = -1;
        sMemDepthJustHIPStart = -1;
    }

#if !ROTU
    zPlayerUnloadHIP();
#endif
#if RAT || ROTU
    zPlayerSceneExit();

    zAnimCustomClear();
#endif

    xSndMgrSceneExit();

#if DEBUG
    static xTWEAKABLE S32 dump_watermark = 1;
    if (dump_watermark) {
        xSerial_DB_dumpWatermarks();
    }
#endif

    ZSCENE_PRINT(DBML_DBG, "--------------------------------\n");
    ZSCENE_PRINT(DBML_DBG, "-- EXIT --    %4s    -- EXIT --\n",
                 xUtil_idtag2string(globals.sceneCur->sceneID));
    ZSCENE_PRINT(DBML_DBG, "--------------------------------\n\n");

    globals.sceneCur = NULL;

    xSceneExit(s);
#if DEBUG
    if (!beginReload) {
        debugMallocDiff();
        debugMallocSave();
    }
#endif

#if RAT || ROTU
    zEntTriggerSceneExit();
    xNavigationMeshAsset::SceneExit();

    zPadsReleaseDebugAndDual();
#endif
}

static void HackSwapIt(char* in, S32 size); // UNUSED

#if IN_JUL19
void zSceneUpdateSFXWidgets()
{
    zScene* s = globals.sceneCur;
    xSoundFXUpdateEnvironmentalStreamSounds((xSoundFX*)s->baseList[eBaseTypeSoundFX], s->baseCount[eBaseTypeSoundFX]);
}
#endif

#if RAT || ROTU
void zSceneSwitch(zPortal* p, S32 forceSameScene, bool sameScene, S32 playerNum)
#else
void zSceneSwitch(zPortal* p, S32 forceSameScene)
#endif
{
    xTRACE_FUNCTION_TIME_L(2667, __FILE__);

    xASSERT_L(2669, p);

    globals.sceneCur->pendingPortal = p;

#if !IN_JUL19
    globals.sceneFirst = 0;
#endif

    xASSERT_L(2676, globals.sceneCur->pendingPortal->passet);

    xPortalAsset* passet = globals.sceneCur->pendingPortal->passet;

#if RAT || ROTU
    if (!sameScene && (globals.sceneCur->sceneID != globals.sceneCur->pendingPortal->passet->sceneID || forceSameScene)) {
#if ROTU
        pUICustomHUDManager->HideHUD();
        zUIIncrediblesSetPauseType(PAUSE_STATS);
#endif
        zUISetActivePlayersAtInitiatedPause(xTRCPadCountWereActiveTotal());

#if ROTU
        if (globals.enableHUD && !zGameIsPaused()) {
            zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDPauseGame);
        }

        zGamePause();
#endif
    }

    if (!sameScene && zSceneLeavingLevel()) {
        gLevelChanged = TRUE;
    } else {
        gLevelChanged = FALSE;
    }

    U32 nextSceneID = passet->sceneID;
    if ((!forceSameScene && nextSceneID == globals.sceneCur->sceneID) || sameScene) {
        iprintf("PORTALLING INTO SAME SCENE\n");

        U32 PlayerMarkerStartID = passet->assetMarkerID;
        U32 PlayerMarkerStartCamID = passet->assetCameraID;
        F32 PlayerStartAngle = passet->ang;
        if (!sameScene) {
            globals.checkPoint.initCamID = PlayerMarkerStartCamID;
        }

        bool teleportPlayer = !CURPLAYERS[playerNum]->IsDead();

        if (PlayerStartAngle >= 1000.0f) {
            if (teleportPlayer) {
                pointer_asset* pointer = (pointer_asset*)xSTFindAsset(PlayerMarkerStartID);
                if (pointer && pointer->valid()) {
                    CURPLAYERS[playerNum]->frame->mat.pos = pointer->loc;
                } else {
                    xMarkerAsset* marker = (xMarkerAsset*)xSTFindAsset(PlayerMarkerStartID);
                    if (marker) {
                        xEnt& player = *CURPLAYERS[playerNum];
                        xVec3& loc = *(xVec3*)&player.model->Mat->pos;
                        loc = player.frame->mat.pos = marker->pos;
                    }
                }
            }
        } else {
            pointer_asset* pointer = (pointer_asset*)xSTFindAsset(PlayerMarkerStartID);
            if (pointer && pointer->valid()) {
                if (teleportPlayer) {
                    xEntFrame* frame = CURPLAYERS[playerNum]->frame;
                    frame->mat.pos = pointer->loc;
                    frame->rot.angle = DEG2RAD(pointer->yaw);
                    frame->rot.axis = xVec3::m_UnitAxisY;
                    xMat3x3Euler(&CURPLAYERS[playerNum]->frame->mat, frame->rot.angle, 0.0f, 0.0f);
                    xMat4x3Copy((xMat4x3*)CURPLAYERS[playerNum]->model->Mat, &frame->mat);
                }
                if (!sameScene) {
                    zCamReset();
                }
            } else {
                xFAIL_MSG_L(2790, "Portal pointer not found.");

                U32 size;
                xMarkerAsset* m = (xMarkerAsset*)xSTFindAsset(PlayerMarkerStartID, &size);
                if (m) {
                    xFAIL_MSG_L(2796, "Use pointers for portals instead of markers - Pope");

                    if (teleportPlayer) {
                        xVec3Copy(&CURPLAYERS[playerNum]->frame->mat.pos, &m->pos);
                        xVec3Copy((xVec3*)&CURPLAYERS[playerNum]->model->Mat->pos, &m->pos);
                    }

                    zCamReset();
                }

                if (teleportPlayer) {
                    xEntFrame* frame = CURPLAYERS[playerNum]->frame;
                    frame->rot.angle = DEG2RAD(PlayerStartAngle);
                    frame->rot.axis = xVec3::m_UnitAxisY;
                    xMat3x3Euler(&frame->mat, frame->rot.angle, 0.0f, 0.0f);
                    *(xMat3x3*)CURPLAYERS[playerNum]->model->Mat = frame->mat;
                }
                zCamReset();
            }
        }

        globals.sceneCur->pendingPortal = NULL;
    }
#else
#if !IN_JUL19
    if (globals.sceneCur->sceneID != globals.sceneCur->pendingPortal->passet->sceneID || forceSameScene) {
        zUIIncrediblesSetPauseType(PAUSE_STATS);
        zGamePause();
    }
#endif

    if (zSceneLeavingLevel()) {
        gLevelChanged = TRUE;
    } else {
        gLevelChanged = FALSE;
    }

    U32 nextSceneID = passet->sceneID;
    if (!forceSameScene && nextSceneID == globals.sceneCur->sceneID) {
        U32 PlayerMarkerStartID = passet->assetMarkerID;
        U32 PlayerMarkerStartCamID = passet->assetCameraID;
        F32 PlayerStartAngle = passet->ang;
        globals.player.checkpoint.initCamID = PlayerMarkerStartCamID;

        if (PlayerStartAngle >= 1000.0f) {
            pointer_asset* pointer = (pointer_asset*)xSTFindAsset(PlayerMarkerStartID);
            if (pointer && pointer->valid()) {
                ZPLAYER->frame->mat.pos = pointer->loc;
            } else {
                xMarkerAsset* marker = (xMarkerAsset*)xSTFindAsset(PlayerMarkerStartID);
                if (marker) {
                    xEnt& player = *ZPLAYER;
                    xVec3& loc = *(xVec3*)&player.model->Mat->pos;
                    loc = player.frame->mat.pos = marker->pos;
                }
            }
        } else {
            pointer_asset* pointer = (pointer_asset*)xSTFindAsset(PlayerMarkerStartID);
            if (pointer && pointer->valid()) {
                xEntFrame* frame = ZPLAYER->frame;
                frame->mat.pos = pointer->loc;
                frame->rot.angle = DEG2RAD(pointer->yaw);
                frame->rot.axis = xVec3::m_UnitAxisY;
                xMat3x3Euler(&ZPLAYER->frame->mat, frame->rot.angle, 0.0f, 0.0f);
                xMat4x3Copy((xMat4x3*)ZPLAYER->model->Mat, &frame->mat);

                zCamReset(frame->mat);
#if IN_JUL19
                ZPLAYER->SetCamera();
#endif
            } else {
                U32 size;
                xMarkerAsset* m = (xMarkerAsset*)xSTFindAsset(PlayerMarkerStartID, &size);
                if (m) {
                    xVec3Copy(&ZPLAYER->frame->mat.pos, &m->pos);
                    xVec3Copy((xVec3*)&ZPLAYER->model->Mat->pos, &m->pos);

                    zCamReset(*xEntGetFrame(ZPLAYER));
                }

                xEntFrame* frame = ZPLAYER->frame;
                frame->rot.angle = DEG2RAD(PlayerStartAngle);
                frame->rot.axis = xVec3::m_UnitAxisY;
                xMat3x3Euler(&frame->mat, frame->rot.angle, 0.0f, 0.0f);
                *(xMat3x3*)ZPLAYER->model->Mat = frame->mat;

                zCamReset(frame->mat);
#if IN_JUL19
                ZPLAYER->SetCamera();
#endif
            }
        }

        globals.sceneCur->pendingPortal = NULL;
    }
#endif
}

namespace DBG_Persist
{
#if DEBUG || RELEASE
    S32 dumpBuffer;
    S32 logTally;
    S32 logEachItem;
    S32 logSwitches;
    static S32 cnt_saver[eBaseTypeCount] = { 0 };
    static en_ZBASETYPE typ_lastBase;
    static S32 indyTallyLast;
    S32 needToAddTweaks = 1;

    void IncTypeCount(const xSerial* xser, en_ZBASETYPE bt);
    void LogChkTypeSwitch(const xSerial* xser, en_ZBASETYPE bt);

    inline void Reset()
    {
        memset(cnt_saver, 0, sizeof(cnt_saver));
        typ_lastBase = eBaseTypeCount;
        indyTallyLast = 0;
    }

    inline void IncTypeCount(const xSerial* xser, S32 bt)
    {
        IncTypeCount(xser, (en_ZBASETYPE)bt);
    }

    inline void IncTypeCount(const xSerial* xser, en_ZBASETYPE bt)
    {
        cnt_saver[bt]++;
        LogChkTypeSwitch(xser, bt);
    }

    inline void LogChkTypeSwitch(const xSerial* xser, en_ZBASETYPE bt)
    {
        if (logSwitches) {
            if (bt != typ_lastBase) {
                iprintf(
                    "Persist Type Switch: Tally Mark %d\n\tFrom %16s[%3d] (cnt: %d)\n\tTo   %16s[%3d] (cnt: %d)\n", xser->DBCurTally(), zBaseTypeName(typ_lastBase), typ_lastBase, cnt_saver[typ_lastBase], zBaseTypeName(bt), bt, cnt_saver[bt]);
                typ_lastBase = bt;
            }
        }
    }

    inline void LogEachItem(const xSerial* xser, U32 aid_item)
    {
        if (logEachItem) {
            S32 diff = xser->DBCurTally() - indyTallyLast;
            iprintf("%-30s: Item Size %4d  Sum Total %4d\n",
                    xSceneID2Name(xglobals->sceneCur, aid_item), diff, xser->DBCurTally());
            indyTallyLast = xser->DBCurTally();
        }
    }

    inline void LogFinalStats(const xSerial* xser, U32 serialSceneID, S32 wasSaving)
    {
        if (logTally) {
            char nam_scn[16];
            sprintf(nam_scn, xUtil_idtag2string(serialSceneID));
            iprintf(" -- %s: persistence data %s --\n", wasSaving ? "zSceneSave" : "zSceneLoad",
                    nam_scn);

            if (dumpBuffer) {
                xser->DBBitDump(1);
            }

            iprintf("%s persistence contains following breakdown:\n", nam_scn);
            static S32 skipEmpties = 1;
            for (S32 i = 0; i < eBaseTypeCount; i++) {
                if (skipEmpties && !cnt_saver[i]) {
                    continue;
                }

                iprintf("\t%4d persistent '%-24s' items\n", cnt_saver[i], zBaseTypeName(i));
            }

            if (logTally) {
                iprintf("%s %s consumed %d\n", nam_scn, wasSaving ? "save" : "load",
                        xser->DBCurTally());
            }
        }
    }

    inline void AddTweaks()
    {
        if (needToAddTweaks) {
            needToAddTweaks = 0;
            const char* prefix = "Debugging Options|Persistency|";
            zAUTOTWEAK(prefix, "Dump Raw Buffer Data", &dumpBuffer, 0, 1, NULL, NULL, 2);
            zAUTOTWEAK(prefix, "Tally Breakdown", &logTally, 0, 1, NULL, NULL, 2);
            zAUTOTWEAK(prefix, "List Each Item", &logEachItem, 0, 1, NULL, NULL, 2);
            zAUTOTWEAK(prefix, "Note Type Change", &logSwitches, 0, 1, NULL, NULL, 2);
        }
    }
#else
    inline void Reset() {}
    inline void IncTypeCount(const xSerial*, S32) {}
    inline void IncTypeCount(const xSerial*, en_ZBASETYPE) {}
    inline void LogChkTypeSwitch(const xSerial*, en_ZBASETYPE) {}
    inline void LogEachItem(const xSerial*, U32) {}
    inline void LogFinalStats(const xSerial*, U32, S32) {}
    inline void AddTweaks() {}
#endif
} // namespace DBG_Persist

void zSceneSave(zScene* ent)
{
    xTRACE_FUNCTION_TIME_L(2987, __FILE__);

    xASSERT_L(2991, ent);

    xSerial xser;
    xSerial* s = &xser;

    DBG_Persist::AddTweaks();
    DBG_Persist::Reset();

    s->setClient(IDTAG('P','L','Y','R'));

    s->Write_b1(1);

#if RAT || ROTU
#if RAT
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->Save(s);
#else
    if (CURPLAYERS.GetMrI()) {
        CURPLAYERS.GetMrI()->Save(s);
    }

    if (CURPLAYERS.GetFrozone()) {
        CURPLAYERS.GetFrozone()->Save(s);
#endif
    }
#endif

    zCutsceneMgrSave(NULL, s);
#if DEBUG || RELEASE
    if (DBG_Persist::logTally) {
        iprintf(" -- zSceneSave: persistence data PLAYER --\n");
    }
    if (DBG_Persist::dumpBuffer) {
        s->DBBitDump(1);
    }
    if (DBG_Persist::logTally) {
        iprintf("PLAYER save consumed %d\n", s->DBCurTally());
    }
#endif

    s->setClient(IDTAG('C','N','T','R'));
    xASSERT_L(3034, s);
#if DEBUG || RELEASE
    if (DBG_Persist::logTally) {
        iprintf(" -- zSceneSave: persistence data COUNTER --\n");
    }
#endif
    s->Write_b1(1);

#if !IN_JUL19
    zUIIncrediblesSave(s);
#endif

    zGameExtras_Save(s);

#if RAT || ROTU
    s->Write(offsetx);
    s->Write(offsety);
#endif
#if DEBUG || RELEASE
    if (DBG_Persist::logTally) {
        iprintf("COUNTER save consumed %d\n", s->DBCurTally());
    }
#endif

    U32 serialSceneID = ent->sceneID;
    s->setClient(serialSceneID);
    xASSERT_L(3062, s);
#if DEBUG || RELEASE
    if (DBG_Persist::logTally) {
        iprintf(" -- zSceneSave: persistence data %s --\n", xUtil_idtag2string(serialSceneID));
    }
#endif

    s->Write_b1(1);

    xSceneSave(ent, s);

#if !RAT && !ROTU
    s->Write(offsetx);
    s->Write(offsety);
#endif

    for (S32 i = 0; i < globals.sceneCur->num_base; i++) {
        xBase* b = globals.sceneCur->base[i];
        xASSERT_L(3078, b);

        if (b) {
            if (b->baseFlags & k_XBASE_IS_PERSISTENT) {
                DBG_Persist::IncTypeCount(s, b->baseType);

                switch (b->baseType) {
                case eBaseTypeTrigger:
                    zEntTriggerSave((zEntTrigger*)b, s);
                    break;
                case eBaseTypePlayer:
                    break;
                case eBaseTypeEnv:
                    zEnvSave((zEnv*)b, s);
                    break;
                case eBaseTypeFog:
                    xFogSave((xFog*)b, s);
                    break;
#if !RAT && !ROTU
                case eBaseTypeLight:
                    zLightSave((zLight*)b, s);
                    break;
#endif
                case eBaseTypePlatform:
                    zPlatform_Save((zPlatform*)b, s);
                    break;
                case eBaseTypeCamera:
                    zCamMarkerSave((zCamMarker*)b, s);
                    break;
                case eBaseTypeDoor:
                    xFAIL_MSG_L(3126, "Invalid save() - eBaseTypeDoor deprecated\n");
                    break;
                case eBaseTypeSavePoint:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeItem:
                    xFAIL_MSG_L(3135, "Invalid save() - eBaseTypeItem deprecated\n");
                    break;
                case eBaseTypeStatic:
                    zEntSimpleObj_Save((zEntSimpleObj*)b, s);
                    break;
                case eBaseTypeDynamic:
                    xFAIL_MSG_L(3144, "Invalid save() - eBaseTypeDynamic deprecated\n");
                    break;
                case eBaseTypeMovePoint:
                    zMovePointSave((zMovePoint*)b, s);
                    break;
                case eBaseTypeTimer:
                    xTimerSave((xTimer*)b, s);
                    break;
                case eBaseTypeBubble:
                    break;
                case eBaseTypePortal:
                    zPortalSave((zPortal*)b, s);
                    break;
                case eBaseTypeGroup:
                    xGroupSave((xGroup*)b, s);
                    break;
                case eBaseTypePendulum:
                    zPendulum_Save((zPendulum*)b, s);
                    break;
                case eBaseTypeFFX:
                case eBaseTypeVFX:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeCounter:
                    xCounterSave((xCounter*)b, s);
                    break;
#if !RAT && !ROTU
                case eBaseTypeHangable:
                    zEntHangable_Save((zEntHangable*)b, s);
                    break;
#endif
                case eBaseTypeButton:
                    zEntButton_Save((zEntButton*)b, s);
                    break;
                case eBaseTypeProj:
                    break;
                case eBaseTypeSurface:
                    zSurfaceSave((xSurface*)b, s);
                    break;
                case eBaseTypeDestructObj:
                    xFAIL_MSG_L(3194, "OLD DESTRUCTIBLE OBJECT TYPES - NOT SUPPORTED ANYMORE !!!");
                    break;
                case eBaseTypeScript:
                    zScriptSave((zScript*)b, s);
                    break;
                case eBaseTypeProgressScript:
                    zProgressScript_Save((zProgressScript*)b, s);
                    break;
                case eBaseTypeVolume:
                    ((xVolume*)b)->Save(s);
                    break;
                case eBaseTypeDispatcher:
                    zDispatcher_Save((st_ZDISPATCH_DATA*)b, s);
                    break;
                case eBaseTypeCond:
                    zConditionalSave((zConditional*)b, s);
                    break;
                case eBaseTypeProjectileType:
                case eBaseTypeNPC:
                    break;
                case eBaseTypeLobMaster:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeEGenerator:
                    zEGenerator_Save((zEGenerator*)b, s);
                    break;
                case eBaseTypeTaskBox:
                    ((ztaskbox*)b)->write(*s);
                    break;
                case eBaseTypeCameraFly:
                    zCameraFly_Save((zCameraFly*)b, s);
                    break;
                case eBaseTypeCameraTweak:
                    zCameraTweak_Save((zCameraTweak*)b, s);
                    break;
#if !RAT && !ROTU
                case eBaseTypeTrainCar:
                    ((zTrainCar*)b)->Save(s);
                    break;
#endif
                case eBaseTypeCutsceneMgr:
                    DECOMP_FORCEVREGS(0);
                    break;
#if RAT
                case eBaseTypeTask:
                    ((zTask*)b)->Save(s);
                    break;
                case eBaseTypeMission:
                    ((zMission*)b)->Save(s);
                    break;
#endif
#if CRASH_SUPPORT
                case eBaseTypeCrashEntity:
                case eBaseTypeCrashEnvironment:
                    xBaseSave(b, s);
                    break;
#endif
#line 2803
                default:
#if DEBUG || RELEASE
                    iprintf("unknown base type = %s (%d)\n", zBaseTypeName(b->baseType),
                            b->baseType);
                    iprintf("object: %08X (%s)\n", b->id, xSceneID2Name(xglobals->sceneCur, b->id));
#endif
                    xFAIL_MSG_L(3261, "Unable to save() - unknown object type! -- see log for object\n");
                    break;
                }

                DBG_Persist::LogEachItem(s, b->id);
            }
        }
    }

#if IN_JUL19
    zUIIncrediblesSave(s);
#endif

    DBG_Persist::LogFinalStats(s, serialSceneID, 1);
}

void zSceneLoad(zScene* ent)
{
    xTRACE_FUNCTION_TIME_L(3288, __FILE__);

#if IN_JUL19
    zBulletTime_Init();
#endif

    xSerial xser;
    xSerial* s = &xser;

    s->setClient(IDTAG('P','L','Y','R'));

    DBG_Persist::AddTweaks();
    DBG_Persist::Reset();
#if DEBUG || RELEASE
    if (DBG_Persist::logTally) {
        iprintf(" -- zSceneLoad: persistence data PLAYER --\n");
    }

    if (DBG_Persist::dumpBuffer) {
        s->DBBitDump(1);
    }
#endif

    S32 sceneExist = 0;
    s->Read_b1(&sceneExist);
    if (sceneExist) {
#if RAT || ROTU
#if RAT
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            CURPLAYERS[i]->Load(s);
#else
        if (CURPLAYERS.GetMrI()) {
            CURPLAYERS.GetMrI()->Load(s);
        }

        if (CURPLAYERS.GetFrozone()) {
            CURPLAYERS.GetFrozone()->Load(s);
#endif
        }
#endif

        zCutsceneMgrLoad(NULL, s);
    }
#if DEBUG || RELEASE
    if (DBG_Persist::logTally) {
        iprintf("PLAYER load consumed %d\n", s->DBCurTally());
    }
#endif

    s->setClient(IDTAG('C','N','T','R'));
    xASSERT_L(3334, s);
#if DEBUG || RELEASE
    if (DBG_Persist::logTally) {
        iprintf(" -- zSceneLoad: persistence data COUNTER --\n");
    }
#endif
    sceneExist = 0;
    s->Read_b1(&sceneExist);

    if (sceneExist) {
#if !IN_JUL19
        zUIIncrediblesLoad(s);
#endif

        zGameExtras_Load(s);
    }

#if RAT || ROTU
    if (globals.autoSaveFeature) {
        s->Read(&offsetx);
        s->Read(&offsety);
    }

    oldOffsetx = offsetx;
    oldOffsety = offsety;
#endif

#if DEBUG || RELEASE
    if (DBG_Persist::logTally) {
        iprintf("COUNTER load consumed %d\n", s->DBCurTally());
    }
#endif

    U32 serialSceneID = ent->sceneID;
    s->setClient(serialSceneID);
#if DEBUG || RELEASE
    if (DBG_Persist::logTally) {
        iprintf(" -- zSceneLoad: persistence data %s --\n", xUtil_idtag2string(serialSceneID));
    }
#endif

    sceneExist = 0;
    s->Read_b1(&sceneExist);

    if (sceneExist) {
        xSceneLoad(ent, s);

#if !RAT && !ROTU
        s->Read(&offsetx);
        s->Read(&offsety);
#endif

        for (U16 i = 0; i < globals.sceneCur->num_base; i++) {
            xBase* b = globals.sceneCur->base[i];
            xASSERT_L(3395, b);

            if (b->baseFlags & k_XBASE_IS_PERSISTENT) {
                DBG_Persist::IncTypeCount(s, b->baseType);

                switch (b->baseType) {
                case eBaseTypeTrigger:
                    zEntTriggerLoad((zEntTrigger*)b, s);
                    break;
                case eBaseTypePlayer:
                    break;
                case eBaseTypePickup:
                    xFAIL_MSG_L(3421, "Invalid Load() - eBaseTypePickup doesn't save\n");
                    break;
                case eBaseTypeEnv:
                    zEnvLoad((zEnv*)b, s);
                    break;
                case eBaseTypeFog:
                    xFogLoad((xFog*)b, s);
                    break;
#if !RAT && !ROTU
                case eBaseTypeLight:
                    zLightLoad((zLight*)b, s);
                    break;
#endif
                case eBaseTypePlatform:
                    zPlatform_Load((zPlatform*)b, s);
                    break;
                case eBaseTypeCamera:
                    zCamMarkerLoad((zCamMarker*)b, s);
                    break;
                case eBaseTypeDoor:
                    xFAIL_MSG_L(3442, "Invalid Load() - eBaseTypeDoor deprecated\n");
                    break;
                case eBaseTypeSavePoint:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeItem:
                    xFAIL_MSG_L(3451, "Invalid Load() - eBaseTypeItem deprecated\n");
                    break;
                case eBaseTypeStatic:
                    zEntSimpleObj_Load((zEntSimpleObj*)b, s);
                    break;
                case eBaseTypeDynamic:
                    xFAIL_MSG_L(3460, "Invalid Load() - eBaseTypeDynamic deprecated\n");
                    break;
                case eBaseTypeMovePoint:
                    zMovePointLoad((zMovePoint*)b, s);
                    break;
                case eBaseTypeTimer:
                    xTimerLoad((xTimer*)b, s);
                    break;
                case eBaseTypeBubble:
                    break;
                case eBaseTypePortal:
                    zPortalLoad((zPortal*)b, s);
                    break;
                case eBaseTypeGroup:
                    xGroupLoad((xGroup*)b, s);
                    break;
                case eBaseTypePendulum:
                    zPendulum_Load((zPendulum*)b, s);
                    break;
                case eBaseTypeFFX:
                case eBaseTypeVFX:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeCounter:
                    xCounterLoad((xCounter*)b, s);
                    break;
#if !RAT && !ROTU
                case eBaseTypeHangable:
                    zEntHangable_Load((zEntHangable*)b, s);
                    break;
#endif
                case eBaseTypeButton:
                    zEntButton_Load((zEntButton*)b, s);
                    break;
                case eBaseTypeProj:
                    break;
                case eBaseTypeSurface:
                    zSurfaceLoad((xSurface*)b, s);
                    break;
                case eBaseTypeDestructObj:
                    xFAIL_MSG_L(3510, "OLD DESTRUCTIBLE OBJECTS, NOT SUPPORTED ANYMORE !!! ");
                    break;
                case eBaseTypeScript:
                    zScriptLoad((zScript*)b, s);
                    break;
                case eBaseTypeProgressScript:
                    zProgressScript_Load((zProgressScript*)b, s);
                    break;
                case eBaseTypeVolume:
                    ((xVolume*)b)->Load(s);
                    break;
                case eBaseTypeDispatcher:
                    zDispatcher_Load((st_ZDISPATCH_DATA*)b, s);
                    break;
                case eBaseTypeCond:
                    zConditionalLoad((zConditional*)b, s);
                    break;
                case eBaseTypeProjectileType:
                case eBaseTypeNPC:
                    break;
                case eBaseTypeLobMaster:
                    DECOMP_FORCEVREGS(0);
                    break;
                case eBaseTypeEGenerator:
                    zEGenerator_Load((zEGenerator*)b, s);
                    break;
                case eBaseTypeTaskBox:
                    ((ztaskbox*)b)->read(*s);
                    break;
                case eBaseTypeCameraFly:
                    zCameraFly_Load((zCameraFly*)b, s);
                    break;
                case eBaseTypeCameraTweak:
                    zCameraTweak_Load((zCameraTweak*)b, s);
                    break;
                case eBaseTypeCutsceneMgr:
                    DECOMP_FORCEVREGS(0);
                    break;
#if RAT
                case eBaseTypeTask:
                    ((zTask*)b)->Load(s);
                    break;
                case eBaseTypeMission:
                    ((zMission*)b)->Load(s);
                    break;
#endif
#if CRASH_SUPPORT
                case eBaseTypeCrashEntity:
                case eBaseTypeCrashEnvironment:
                    xBaseLoad(b, s);
                    break;
#endif
#line 3061
                default:
#if DEBUG || RELEASE
                    iprintf("unknown base type = %d\n", b->baseType);
                    iprintf("object: %08X (%s)\n", b->id, xSceneID2Name(xglobals->sceneCur, b->id));
#endif
                    xFAIL_MSG_L(3573, "Unable to Load() - unknown object type! -- see log for object\n");
                    break;
                }

                DBG_Persist::LogEachItem(s, b->id);
            }
        }

#if IN_JUL19
        zUIIncrediblesLoad(s);
#endif
    }

    DBG_Persist::LogFinalStats(s, serialSceneID, 0);
}

void zSceneBlastDoorReset()
{
    xBase* loseScript = zSceneFindObject(HASH_BLASTDOORS_CLOSE_SCRIPT);
    xASSERT_FMT_L(3590, loseScript, "You are missing the script \"BLASTDOORS CLOSE SCRIPT\" please make sure it's in your MNUI");
    zEntEvent(loseScript, eEventRun);
}

void zSceneReset()
{
    xTRACE_FUNCTION_TIME_L(3603, __FILE__);

#if RAT || ROTU
    xModelPoolStressTestDisable(eModelPoolStressor_SceneReset);
#endif

#if !IN_JUL19
    gInSceneResetOrInit = true;
#endif
#if RAT || ROTU
    zPadsReleaseDebugAndDual();
#endif

    zScene* s = globals.sceneCur;

#if ROTU
    zDestructibleAsset_Reset_HACK();

    gMriOnTheLeft = CURPLAYERS.GetMrI()->IsUsingLeftHUD();
    zSceneSwitchPlayersConfig(s->sceneID);
#endif

    zLaserBeam::additional_lasers = NULL;

#if CRASH_SUPPORT
    zGoolObject_SceneReset();
#endif
#line 3114

    gOccludeCount = 0;

#if RAT || ROTU
    if (globals.timeMultiplierTarget > 1.0f)
        globals.timeMultiplier = 0.0f;
    else if (globals.timeMultiplierTarget < 1.0f)
        globals.timeMultiplier = 2.0f;
    else
        globals.timeMultiplierTarget = 1.0f;
#endif

#if !IN_JUL19
    if (!zHud::hud_system::instance().is_shown()) {
        zHud::hud_system::instance().show();
    }
#endif

#if !RAT && !ROTU
    globals.player.ControlOff = 0;
#endif

#if ROTU
    pUICustomGenericHUDManager->ResetUVs();
#endif

    xFXHighDynamicRangeReset();
    xScrFX_PulseGlaresReset();
#if RAT || ROTU
    zScreenWarp::ResetAll();
#endif
    xScreenWarp::reset();

#if RAT || ROTU
    xLightSceneReset();
#endif

#if !IN_JUL19
    xDecal::reset();

    xScrFxLetterboxReset();
#endif

    zParticleReset();
    xParticleBatchReset();

    zFXRibbonPool_SceneReset();
#if !IN_JUL19
    zFX_SceneReset();
#endif

    zMusicKill();

    xModelBlur::reset_all();

#if !IN_JUL19
    zPickup::ResetAll();
#endif
    zThrowableSystemReset();
#if !IN_JUL19
    zSmashRingReset();
#endif

    zShrapnel_Reset();

#if !IN_JUL19
    zShrapnelEmitterReset();
    zTransientModelReset();
#endif
#if RAT || ROTU
    zAnimCustomReset();

    ztalkbox::reset_all();

    zLightweightManager::Reset();
#else
    ztalkbox::reset_all();

    z::lightweight_manager::reset();
#endif

    zCameraTweakGlobal_Reset();

    zCamMarkerReset();

    zTransient::reset();

#if ROTU
    zFrozoneIceSceneReset();
#endif

#if RAT || ROTU
    zNavigationMesh::SceneReset();
#endif

#if RAT
    zMission::OnChangeInMissionConditions();
#endif

#if !IN_JUL19
    if (globals.cmgr) {
        zCutsceneMgrReset(globals.cmgr);
    }
#endif
    globals.cmgr = NULL;

    zEntEventAll(NULL, 0, eEventRoomEnd);

    zEntEventAll(NULL, 0, eEventSceneEnd);

    zSceneSave(s);

#if IN_JUL19
    zSceneAutoSave();
#endif

#if RAT || ROTU
    xSndMgrStopSounds(-3, false);
    xSndMgrUpdate(0.0f);
#else
    xSndMgrStopSounds(-3);
    xSndMgrUpdate();
#endif

#if !IN_JUL19
    xRumble::Manager::Get().Reset();
#endif

#if ROTU
    zCommonPlayer::WalkOnEnable(true);
#endif

#if RAT || ROTU
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zPlayerReset(CURPLAYERS[i]);
    }

#if ROTU
    pUICustomHUDManager->HandleEvent(NULL, eEventSceneEnter, NULL, NULL, 0);
#endif

    zCamReset();
#else
#if !IN_JUL19
    zPlayerReset(ZPLAYER);
#endif
    zPlayer_LoadCheckPoint();
#if !IN_JUL19
    zCamReset(*xEntGetFrame(ZPLAYER));
#endif
#endif

    for (S32 i = 0; i < s->num_base; i++)
        if (s->base[i]) {
            switch (s->base[i]->baseType) {
            default:
                zEntEvent(NULL, 0, s->base[i], eEventReset, NULL, NULL, 0, FE_YES);
                break;
            case eBaseTypeGroup:
                break;
            case eBaseTypeCounter:
                xCounterReset(s->base[i]);
                break;
#if IN_JUL19
            case eBaseTypePlayer:
                zPlayerReset((zEnt*)s->base[i]);
                break;
#endif
            case eBaseTypePlatform:
                zPlatform_Reset((zPlatform*)s->base[i], globals.sceneCur);
                break;
            case eBaseTypePendulum:
                zPendulum_Reset((zPendulum*)s->base[i], globals.sceneCur);
                break;
#if !RAT && !ROTU
            case eBaseTypeHangable:
                zEntHangable_Reset((zEntHangable*)s->base[i]);
                break;
#endif
            case eBaseTypeLobMaster:
                zEntEvent(s->base[i], eEventReset);
                break;
            case eBaseTypeEGenerator:
                zEGenerator_Reset((zEGenerator*)s->base[i], globals.sceneCur);
                break;
#if !RAT && !ROTU
            case eBaseTypeDuplicator:
                ((zDuplicator*)s->base[i])->reset();
                break;
#endif
            case eBaseTypeEnv: {
                zEnv* env = (zEnv*)s->base[i];
                if (env)
                    xASSERT_L(3757, env->easset);
                break;
            }
            }
        }

    zSceneResetLightKits();

    zReactiveReset();

    zSpotlight::reset_all();
    zLaserBeam::reset_all();
    zGrass::reset();

    iWaterReset();

    zDustReset();

    zInteraction_SceneReset(globals.sceneCur);
    zIcon_Reset();
#if !IN_JUL19
    zCheatReset();
#endif
    zHangable_Reset();
    zGrapple_Reset();
#if !RAT && !ROTU
    zCombo_Setup();
#endif

#if !IN_JUL19
    zFlameThrowerMgr::Reset();
    zIncrediSlamMgr::Reset();
    zWaterhoseMgr::Reset();
#endif
#if ROTU || ALLGAMES_SUPPORT
    zFrozoneBlast::Reset();
#endif

#if RAT || ROTU
    zOneLinerSystemReset();
#endif

    xLightVolume::reset_all();

    zLightningReset();

#if RAT || ROTU
    xOneLiner::SceneReset();
#endif

#if RAT
    zModule::Mgr_SceneReset();
#endif

    zNPCMgr_sceneReset();
#if RAT
    zNPCManagerSceneReset();
#endif

    zSceneLoad(globals.sceneCur);

    zSceneEnableVisited(s);

    xSerialTraverse(zSceneSetup_serialTraverseCB);

    xUpdateCull_Reset(globals.updateMgr);
    xUpdateCull_Update(globals.updateMgr);

    zGridReset(s);

    zRubbleGeneratorReset(s);

    zEntEventAll(NULL, 0, eEventSceneBegin);

    zEntEventAll(NULL, 0, eEventRoomBegin);

    zEntEventAll(NULL, 0, eEventSceneReset);

    xUpdateCull_Update(globals.updateMgr);

    zLOD_Update(100);

    zGameExtras_SceneReset();

#if IN_JUL19
    zPlayer_LoadCheckPoint();
#endif

    xEntLoadCheckPoint();
#if IN_JUL19
    zPlayer_LoadCheckPoint();
#endif
    zCamPreset::apply_on_reset();
#if !IN_JUL19
    gInSceneResetOrInit = false;
#endif
#if RAT || ROTU
    globals.cameraAIFocus = 0;
    zCheckpoint::SceneReset(s);
    zJSPExtraData::ShowAllAssociatedGroups(false);
    zCamSceneSetup();
    xModelPoolStressTestEnable(eModelPoolStressor_SceneReset);
#endif
}

void zSceneStoreCheckPoint(U32 initialCameraID)
{
#if RAT || ROTU
#if RAT
    zPlayerCheckPoint checkPoints[4];
#else
    zPlayerCheckPoint checkPoints[2];
#endif

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        xVec3Copy(&checkPoints[i].position, &CURPLAYERS[i]->frame->mat.pos);
        checkPoints[i].rotation = xatan2(CURPLAYERS[i]->frame->mat.at.x, CURPLAYERS[i]->frame->mat.at.z);
    }
    zSceneStoreCheckPoint(checkPoints, initialCameraID);
#else
    zSceneStoreCheckPoint(ZPLAYER->frame->mat.pos, xatan2(ZPLAYER->frame->mat.at.x, ZPLAYER->frame->mat.at.z), initialCameraID);
#endif
}

#if RAT || ROTU
void zSceneStoreCheckPoint(zPlayerCheckPoint* checkPoints, U32 initialCameraID)
{
    zPlayer_StoreCheckPoint(checkPoints, initialCameraID);

    xEntStoreCheckPoint();
}
#else
void zSceneStoreCheckPoint(const xVec3& pos, F32 rot, U32 initialCameraID)
{
    zPlayer_StoreCheckPoint(pos, rot, initialCameraID);

    xEntStoreCheckPoint();
}
#endif

#if !RAT && !ROTU
void zSceneDiskSpin(F32 fSeconds)
{
    pDiskIndicator->spin(fSeconds);
}
#endif

static void ActivateCB(xBase* base)
{
    base->baseFlags &= (U8)~k_XBASE_IS_UPDATE_CULLED;
    if (base->baseType == eBaseTypeNPC) {
#if RAT || ROTU
        ((zNPC::zNPCCommon*)base)->culling_changed();
#else
        ((zNPC::common*)base)->culling_changed();
#endif
    }
}
static void DeactivateCB(xBase* base)
{
    base->baseFlags |= k_XBASE_IS_UPDATE_CULLED;

    if (base->baseType == eBaseTypeNPC) {
#if RAT || ROTU
        ((zNPC::zNPCCommon*)base)->culling_changed();
#else
        ((zNPC::common*)base)->culling_changed();
#endif
    }
}

void zSceneSetup()
{
    xTRACE_FUNCTION_TIME_L(3930, __FILE__);
#if ALLGAMES_SUPPORT
    zAllGames_Trace("allgames: scene setup\n"); // ADDED (evilengine, --allgames)
#endif
#line 3481

    zScene* s = globals.sceneCur;

    globals.cmgr = NULL;

    xSceneSetup(s);

    xModelInstStaticAlloc = TRUE;

    zThrowableSystemStartScenePrepare();
#if RAT || ROTU
    zNPCDodgeListInit();
#endif

#if !IN_JUL19
    zCheatReset();
#endif

    zUIMgrInit(s);

#if RAT || ROTU
    if (globals.dumpCutscene) {
        zEntEvent(HASH__LOSE_CHANCE_LOWER_BOX, eEventInvisible);
        zEntEvent(HASH__LOSE_CHANCE_UPPER_BOX, eEventInvisible);
    }
#endif

    s->gravity = -50.0f;
    s->drag = 0.08f;
    s->flags = 5;

#if RAT
    zModule::Mgr_ScenePostInit();
#endif

    zNPCMgr_scenePostInit();
#if RAT
    zNPCManagerScenePostInit();
#endif

    if (s->baseCount[eBaseTypeVolume]) {
        zVolumeSetup();
    }

#if IN_JUL19
    U32 dontcaresize;
    xCutscene_Init(xSTFindAssetByType('CTOC', 0, &dontcaresize));
#else
#if !IN_SEP12 && !IN_SEP13
    iFMVScenePostInit();
#endif

    xCutscene_InitBegin();
    U32 dontcaresize;
    S32 CutsceneTocCount = xSTAssetCountByType('CTOC');
    for (S32 i = 0; i < CutsceneTocCount; i++) {
        xCutscene_InitTOC(xSTFindAssetByType('CTOC', i, &dontcaresize));
    }
    xCutscene_InitEnd();
#endif

    gCurEnv = NULL;
    for (S32 i = 0; i < s->num_base; i++) {
        xBase* b = s->base[i];
        if (b) {
            switch (b->baseType) {
            case eBaseTypeEnv:
                gCurEnv = (zEnv*)b;
                zEnvSetup(gCurEnv);
                break;
#if !RAT && !ROTU
            case eBaseTypeNPC:
                ((zNPC::base*)b)->setup();
                break;
            case eBaseTypeDuplicator:
                ((zDuplicator*)b)->setup();
                break;
#endif
            case eBaseTypePlatform:
                zPlatform_Reset((zPlatform*)b, s);
                zPlatform_Setup((zPlatform*)b, s);
                break;
            case eBaseTypeMovePoint:
                zMovePointSetup((zMovePoint*)b, s);
                break;
            case eBaseTypePendulum:
                zPendulum_Reset((zPendulum*)b, s);
                zPendulum_Setup((zPendulum*)b, s);
                break;
            case eBaseTypeButton:
                zEntButton_Reset((zEntButton*)b, s);
                zEntButton_Setup((zEntButton*)b, s);
                break;
            case eBaseTypeStatic:
                zEntSimpleObj_Setup((zEntSimpleObj*)b);
                break;
            case eBaseTypeTrackPhysics:
                zEntSimpleObj_Setup((zEntSimpleObj*)b);
                break;
            case eBaseTypeDispatcher:
                zDispatcher_InitDep((st_ZDISPATCH_DATA*)b, s);
                break;
            case eBaseTypeEGenerator:
                zEGenerator_Setup((zEGenerator*)b, s);
                zEGenerator_Reset((zEGenerator*)b, s);
                break;
#if RAT || ROTU
            case eBaseTypeParticleSystem:
                xParSysSetup((xParSys*)b);
                break;
#endif
            case eBaseTypeSurface:
                zSurfaceSetup((xSurface*)b);
                break;
#if RAT || ROTU
            case eBaseTypeParticleEmitter:
                xParEmitterSetup((xParEmitter*)b);
                break;
#endif
            case eBaseTypeGroup:
                xGroupSetup((xGroup*)b);
                break;
            case eBaseTypeCameraFly:
                zCameraFly_Setup((zCameraFly*)b);
                break;
            case eBaseTypeDestructObj:
                xFAIL_MSG_L(4076, "OLD DESTRUCTIBLE OBJECTS, NOT SUPPORTED ANY MORE !!!");
                break;
            case eBaseTypeBoulder:
                xEntBoulder_Setup((xEntBoulder*)b);
                break;
#if RAT
            case eBaseTypeNPCWalls:
                ((zNPCWalls*)b)->Setup();
                break;
            case eBaseTypeNPCGate:
                zNPCGateMgr::SceneSetup();
                ((zNPCGate*)b)->Setup();
                break;
#endif
            case eBaseTypeZipLine:
                zZipLineSetup((zZipLine*)b, s);
                break;
#if RAT
            case eBaseTypeCarryableObject:
                ((zCarryableObject*)b)->Setup();
#if ALLGAMES_SUPPORT
                break;
            case eBaseTypeFreezableObject: // Rise of the Underminer's (docs/allgames.md, stage 3)
                ((zFreezableObject*)b)->Setup();
#endif
#elif ROTU
#line 3628
            case eBaseTypeFreezableObject:
                ((zFreezableObject*)b)->Setup();
#else
            case eBaseTypeTrainCar:
                ((zTrainCar*)b)->Setup();
#endif
#line 3634
                break;
#if RAT || ROTU
#if RAT
            case eBaseTypeMission:
                ((zMission*)b)->Setup();
                break;
            case eBaseTypeTask:
                ((zTask*)b)->Setup();
#if ALLGAMES_SUPPORT
                break;
            case eBaseTypeBossBrain:
                ((zFXBossBrain*)b)->Setup();
#endif
#else
#line 3643
            case eBaseTypeBossBrain:
                ((zFXBossBrain*)b)->Setup();
#endif
#line 3646
                break;
#endif
#line 3648
            case eBaseTypeUnknown:
            case eBaseTypePickup:
#if RAT || ROTU
            case eBaseTypeNPC:
#endif
            case eBaseTypeTeleportBox:
            case eBaseTypeBusStop:
            case eBaseTypeDiscoFloor:
            case eBaseTypeTaxi:
            case eBaseTypeHUD_text:
            case eBaseTypeVolume:
            case eBaseTypeHangable:
#if !RAT && !ROTU
            case eBaseTypeProgressScript:
#endif
                break;
            }
        }
    }

#if RAT
    zMission::OnChangeInMissionConditions();
#endif
    zTransient::setup();
    zFlameEmitter::setup_all();
    zSpotlight::setup_all();

    zLaserBeam::setup_all();
    zGrass::setup();
#if RAT || ROTU
    zVent::setupAll();
    zForceFieldEffect::SceneSetup();

#if RAT
    zContextObjectManager::Setup();
#endif

    zThrowableSystemAddBasicTypes();

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->SceneSetup();
    }
#else
    zEntHangable_SetupFX();

    ZPLAYER->SceneSetup();
#endif
#if DEBUG || RELEASE
    if (gGameMode == eGameMode_Game) {
        zHud::hud_system::instance().add_tweaks();
    }
#endif

    for (S32 i = 0; i < s->num_base; i++) {
        if (s->base[i]) {
            switch (s->base[i]->baseType) {
            case eBaseTypeMovePoint:
                xMovePointSplineSetup((xMovePoint*)s->base[i]);
                break;
#if !RAT && !ROTU
            case eBaseTypeNPC:
                ((zNPC::base*)s->base[i])->scene_setup();
                break;
#endif
            }
        }
    }
#if RAT || ROTU
    zLightweightManager::SceneSetup();
#else
    z::lightweight_manager::scene_setup();
#endif

    zCineFXSceneSetup();

    iWaterSceneEnter(globals.currWorld);

    zParticleSetup();

    zSceneEnableVisited(s);

    xSerialTraverse(zSceneSetup_serialTraverseCB);

#if !RAT
    zUIIncrediblesInit();
#endif

    enableScreenAdj = 0;

#if IN_JUL19
    zLOD_Setup();
#else
    zLOD_Setup(s->parameters->lodFadeDistance);
#endif

#if RAT
    zModule::Mgr_SceneSetup();
#endif

#if RAT || ROTU
    zNPCMgr_sceneSetup();
#else
    for (S32 i = 0; i < s->num_base; i++) {
        if (s->base[i] && s->base[i]->baseType == eBaseTypeNPC) {
            xEnt* ent = (xEnt*)s->base[i];
            zLODTable* lod = zLOD_Get(ent);
            if (lod) {
                if (lod->lodBucket[2]) {
                    ent->entShadow->shadowModel = lod->lodBucket[2][0]->Data;
                } else if (lod->lodBucket[1]) {
                    ent->entShadow->shadowModel = lod->lodBucket[1][0]->Data;
                }
            }
        }
    }
#endif
#if RAT
    zNPCManagerSceneSetup();
#endif

    zHangable_SceneInit(globals.sceneCur);

#if RAT || ROTU
    zOneLinerSystemSetup();
#endif

    S32 max_drivensort_iters = 256;
    U32 driven_swapped = 0, i, j;
    do {
        driven_swapped = 0;
        for (i = 0; i < s->num_update_base; i++) {
            xEnt* bdriven = (xEnt*)s->update_base[i];
            if ((bdriven->baseFlags & k_XBASE_IS_ENTITY) && bdriven->driver) {
                for (j = i + 1; j < s->num_update_base; j++) {
                    if (bdriven->driver == s->update_base[j]) {
                        xBase* btmp = s->update_base[i];
                        s->update_base[i] = s->update_base[j];
                        s->update_base[j] = btmp;
                        driven_swapped = 1;
                    }
                }
            }
        }

        max_drivensort_iters--;
        xASSERT_MSG_L(4303, (max_drivensort_iters != 0), "ERROR:  Circular driven object chain???\n");
        if (!max_drivensort_iters) {
            break;
        }
    } while (driven_swapped);

    zSceneResetLightKits();

    zEntSimpleObj** entList = (zEntSimpleObj**)&s->actEnts[s->baseCount[eBaseTypeTrigger] + s->baseCount[eBaseTypePickup]];
    U32 entCount = s->baseCount[eBaseTypeStatic];
    zReactiveSceneEnter();
    zRubbleGeneratorSceneSetup(s);
    zEntSimpleObj_MgrInit(entList, entCount);

    {
        xEnt** entList = &s->actEnts[s->baseCount[eBaseTypeTrigger] + s->baseCount[eBaseTypePickup]];
#if IN_JUL19
        S32 entCount = s->baseCount[eBaseTypeStatic] + s->baseCount[eBaseTypePlatform] + s->baseCount[eBaseTypePendulum] +
                       s->baseCount[eBaseTypeHangable] + s->baseCount[eBaseTypeDestructObj] + s->baseCount[eBaseTypeBoulder] +
                       s->baseCount[eBaseTypeNPC] + s->baseCount[eBaseTypeButton] + s->baseCount[eBaseTypeEGenerator];
#else
        S32 entCount = s->numActEnts - s->baseCount[eBaseTypeTrigger] - s->baseCount[eBaseTypePickup];
#endif
        S32 i, j;
        U32 k, numPrimeMovers = 0, numDriven = 0;
        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* ent = (xEnt*)s->base[i];
                ent->isCulled = 0;
            }
        }
        S32 driverCount = 0;
        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* ent = (xEnt*)s->base[i];
                if (ent->driver) {
                    if (!ent->isCulled) {
                        ent->isCulled = 2;
                        numDriven++;
                    }
                    driverCount = 0;
                    while (ent->driver) {
                        ent = ent->driver;
                        if (driverCount > 100) {
                            U32 id = ((xEnt*)s->base[i])->asset->id;
                            xASSERT_FMT_L(4370, 0, "The entity and entity->driver have a circular reference. Check \"Driven By\" links for 0x%X for self referencing links.", id);
                        }
                        driverCount++;
                    }
                    if (!ent->isCulled) {
                        ent->isCulled = 1;
                        numPrimeMovers++;
                    }
                }
            }
        }

        U32 numGroups = 0;
        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && s->base[i]->baseType == eBaseTypeGroup) {
                xGroup* grp = (xGroup*)s->base[i];
                for (j = 0; j < grp->linkCount; j++) {
                    if (grp->link->srcEvent == eEventSceneBegin && grp->link->dstEvent == eEventGroupUpdateTogether) {
                        numGroups++;
                        U32 gcnt = xGroupGetCount(grp);
                        for (k = 0; k < gcnt; k++) {
                            xBase* gbase = xGroupGetItemPtr(grp, k);
                            if (gbase && (gbase->baseFlags & k_XBASE_IS_ENTITY)) {
                                xEnt* gent = (xEnt*)gbase;
                                if (gent->isCulled) {
                                    if (gent->isCulled == 1) {
                                        numPrimeMovers--;
                                    } else {
                                        numDriven--;
                                    }
                                    gent->isCulled = 0;
                                }
                            }
                        }
                    }
                }
            }
        }

        xGroup* driveGroupList = NULL;
        if (numPrimeMovers) {
            U32 currMover = 0;
            U32 allocsize = numPrimeMovers * sizeof(xGroup) + numPrimeMovers * sizeof(xGroupAsset) +
                            (numPrimeMovers + numDriven) * sizeof(xBase*);
            driveGroupList = (xGroup*)RwMallocL(allocsize, rwMEMHINTDUR_NADURATION, 4442);
            memset(driveGroupList, 0, allocsize);
            xGroupAsset* grpAssetList = (xGroupAsset*)&driveGroupList[numPrimeMovers];
            xBase** grpBaseList = (xBase**)&grpAssetList[numPrimeMovers];
            for (U32 i = 0; i < numPrimeMovers; i++) {
                driveGroupList[i].baseType = eBaseTypeGroup;
                driveGroupList[i].asset = &grpAssetList[i];
                driveGroupList[i].flg_group |= 1;
            }
            for (S32 i = 0; i < s->num_base; i++) {
                if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                    xEnt* ent = (xEnt*)s->base[i];
                    if (ent->isCulled == 1) {
                        xGroupAsset* gasset = driveGroupList[currMover].asset;
                        driveGroupList[currMover].item = grpBaseList;
                        *grpBaseList = ent;
                        grpBaseList++;
                        gasset->itemCount++;

                        for (j = 0; j < s->num_base; j++) {
                            if (s->base[j] && (s->base[j]->baseFlags & k_XBASE_IS_ENTITY)) {
                                xEnt* other = (xEnt*)s->base[j];
                                if (other->isCulled == 2) {
                                    xASSERT_L(4474, other->driver);
                                    while (other->driver) {
                                        other = other->driver;
                                    }
                                    if (ent == other) {
                                        *grpBaseList = s->base[j];
                                        grpBaseList++;
                                        gasset->itemCount++;
                                    }
                                }
                            }
                        }

                        if (gasset->itemCount > 1) {
                            numGroups++;
                        }

                        currMover++;
                    }
                }
            }

            xASSERT_L(4501, currMover == numPrimeMovers);
        }

        xGroup** tempGrpList = NULL;
        if (numGroups) {
            tempGrpList = (xGroup**)RwMallocL(numGroups * sizeof(xGroup*), rwMEMHINTDUR_NADURATION, 4508);
            xGroup** tempGrpCurr = tempGrpList;
            xASSERT_L(4510, tempGrpList);
            for (i = 0; i < s->num_base; i++) {
                if (s->base[i] && s->base[i]->baseType == eBaseTypeGroup) {
                    xGroup* grp = (xGroup*)s->base[i];
                    for (j = 0; j < grp->linkCount; j++) {
                        if (grp->link->srcEvent == eEventSceneBegin && grp->link->dstEvent == eEventGroupUpdateTogether) {
                            *tempGrpCurr = grp;
                            tempGrpCurr++;
                        }
                    }
                }
            }

            for (U32 i = 0; i < numPrimeMovers; i++) {
                if (driveGroupList[i].asset->itemCount > 1) {
                    *tempGrpCurr = &driveGroupList[i];
                    tempGrpCurr++;
                }
            }
        }

        globals.updateMgr = xUpdateCull_Init((void**)entList, entCount, tempGrpList, numGroups);
        globals.updateMgr->activateCB = (xUpdateCullMgrCallback)ActivateCB;
        globals.updateMgr->deactivateCB = (xUpdateCullMgrCallback)DeactivateCB;

        FloatAndVoid defaultDist, lodDist;
        defaultDist.f = xsqr(70.0f), lodDist.f = 0.0f;
        for (i = 0; i < entCount; i++) {
            zLODTable* lod = zLOD_Get(entList[i]);
            if (lod) {
                if (0.0f == lod->noRenderDist) {
                    lod = NULL;
                } else {
                    lodDist.f = xsqr(10.0f + xsqrt(lod->noRenderDist));
                }
            }
            xUpdateCull_SetCB(globals.updateMgr, entList[i], xUpdateCull_DistanceSquaredCB,
                              lod ? lodDist.v : defaultDist.v);
        }

        if (tempGrpList) {
            RwFree(tempGrpList);
        }
        if (driveGroupList) {
            RwFree(driveGroupList);
        }

        for (i = 0; i < s->num_base; i++) {
            if (s->base[i] && (s->base[i]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* ent = (xEnt*)s->base[i];
                ent->isCulled = 0;
            }
        }
    }

#if !RAT && !ROTU
    zNPC::set_update_cull();
    z::bomb::scene_setup();
#endif

#if DEBUG || RELEASE
#if RAT || ROTU
    zNPCNavigationMesh::static_setup();
#endif
#endif

#if RAT
    zModule::Mgr_ScenePostSetup();
#endif

    xScrFxFade(&g_BLACK, &g_CLEAR, 1.0f, 0);

    zThrowableSystemFinishScenePrepare();

    xModelInstStaticAlloc = FALSE;

    zUIMgrEnableHDR(false);

#if RAT || ROTU
    globals.cameraAIFocus = 0;

    zCheckpoint::SceneReset(s);
#if ALLGAMES_SUPPORT
    zAllGames_Trace("allgames: scene setup done\n"); // ADDED (evilengine, --allgames)
#endif
#endif
#line 4017
}

void zSceneSetObjectLightKit(xLightKit* objLightKit)
{
    if (objLightKit) {
        S32 f;
        zScene* zsc = globals.sceneCur;
        for (f = 0; f < zsc->num_base; f++) {
            if (zsc->base[f] && (zsc->base[f]->baseFlags & k_XBASE_IS_ENTITY)) {
                xEnt* tgtent = (xEnt*)zsc->base[f];
                if (tgtent->model) {
                    xModelSetLightKit(tgtent->model, objLightKit, 0.0f);
                }
            }
        }
    }
}

void zSceneResetLightKits()
{
    S32 i;
    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;
    if (easset->bspLightKit) {
        globals.sceneCur->env->lightKit = (xLightKit*)xSTFindAsset(easset->bspLightKit);
    }

    if (easset->objectLightKit) {
        xLightKit* objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
        zSceneSetObjectLightKit(objLightKit);
    }
    S32 lkitCount = xSTAssetCountByType('LKIT');
    for (i = 0; i < lkitCount; i++) {
        xLightKit* lkit = (xLightKit*)xSTFindAssetByType('LKIT', i, NULL);
        xASSERT_L(4667, lkit);
        if (lkit->groupID) {
            xGroup* group = (xGroup*)zSceneFindObject(lkit->groupID);
            if (group) {
                U32 j;
                U32 nitam = xGroupGetCount(group);
                for (j = 0; j < nitam; j++) {
                    xBase* itamz = xGroupGetItemPtr(group, j);
                    if (itamz && (itamz->baseFlags & k_XBASE_IS_ENTITY)) {
                        xEnt* entitam = (xEnt*)itamz;
                        if (entitam->model) {
                            xModelSetLightKit(entitam->model, lkit, 0.0f);
                        }
                    }
                }
            }
        }
    }
}

S32 zSceneSetup_serialTraverseCB(U32 clientID, xSerial* xser)
{
    char uiName[16];
    S32 val = 0;

    xser->Read_b1(&val);
    if (!val) {
        return 1;
    }

    sprintf(uiName, "%s", xUtil_idtag2string(clientID));
    uiName[1] = ' ';
    strcat(uiName, " VISITED");

    xBase* UIptr = zSceneFindObject(xStrHash(uiName));
    if (UIptr) {
        UIptr->baseFlags |= k_XBASE_IS_ENABLED;
    }

    return 1;
}

#define NUM_PAUSE_TIMERS 10 // GUESSED NAME

F32 gSceneUpdateTime;
static xVec3 sOldPosPlayer;
static xVec3 sOldPosCamera;
static U32 sSuddenMove;

void zSceneUpdate(F32 elapsedSec)
{
    if (0.0f == elapsedSec) {
        return;
    }
    xSTATS_BEGIN(tsu);
    S32 i;

    S32 isPaused = zGameIsPaused();

    gSceneUpdateTime = elapsedSec;

#if !IN_JUL19
    zScene_SetMinVSync();
#endif

#if RAT || ROTU
    for (i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->SetEnemyIsNear(false);
    }
#else
    ZPLAYER->SetEnemyIsNear(false);
#endif
    zCombatSystemFrameStart();

#if RAT
    zUILevelsUpdate();
#endif
#if RAT || ROTU
    xOneLiner::UpdateSounds();
#endif

    if (globals.cmgr) {
        zCutsceneMgrUpdate(globals.cmgr, globals.sceneCur, elapsedSec);
    } else {
        zHud::hud_system::instance().update(elapsedSec);
    }

    if (globals.DisabledCutsceneDoneMgr) {
        zEntEvent(globals.DisabledCutsceneDoneMgr, globals.DisabledCutsceneDoneMgr, eEventDone);
        globals.DisabledCutsceneDoneMgr = NULL;
    }

    F32 apadx = 0.0f, apady = 0.0f;

#if RAT || ROTU
    if (enableScreenAdj) {
        for (S32 i = 0; i < k_XPAD_MAX; i++) {
            if (xTRCPadIsPort(i, TRC_PadActive)) {
#if IN2_SEP15
                xRegion region = xSTGetLocalizationEnum();
#endif
                if (mPad[i].pressed & k_XPAD_C) {
                    offsetx = oldOffsetx;
                    offsety = oldOffsety;
                }

                if (mPad[i].pressed & k_XPAD_B) {
                    offsetx = 0.0f;
                    offsety = 0.0f;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].analog1.x > 45.0f) {
                    apadx = mPad[i].analog1.x - 45.0f;
                    apadx = apadx > 90.0f ? 90.0f : apadx;
                    zUICustomOptionsScreenAdjust(true);
                }
                if (mPad[i].analog1.x < -45.0f) {
                    apadx = 45.0f + mPad[i].analog1.x;
                    apadx = apadx < -90.0f ? -90.0f : apadx;
                    zUICustomOptionsScreenAdjust(true);
                }
                if (mPad[i].analog1.y > 45.0f) {
                    apady = mPad[i].analog1.y - 45.0f;
                    apady = apady > 90.0f ? 90.0f : apady;
                    zUICustomOptionsScreenAdjust(true);
                }
                if (mPad[i].analog1.y < -45.0f) {
                    apady = 45.0f + mPad[i].analog1.y;
                    apady = apady < -90.0f ? -90.0f : apady;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].on & k_XPAD_UP) {
                    offsety -= 0.001f;
                    zUICustomOptionsScreenAdjust(true);
                }
                if (mPad[i].on & k_XPAD_DOWN) {
                    offsety += 0.001f;
                    zUICustomOptionsScreenAdjust(true);
                }
                if (mPad[i].on & k_XPAD_LEFT) {
                    offsetx -= 0.001f;
                    zUICustomOptionsScreenAdjust(true);
                }
                if (mPad[i].on & k_XPAD_RIGHT) {
                    offsetx += 0.001f;
                    zUICustomOptionsScreenAdjust(true);
                }

                if (mPad[i].pressed & (k_XPAD_UP | k_XPAD_RIGHT | k_XPAD_DOWN | k_XPAD_LEFT)) {
                    xSndMgrPlay(xSndMgrGetSoundGroup("mnu4_dial_click"), 0, NULL);
                }

                offsetx += 0.00006f * apadx;
                offsety += 0.00006f * apady;

                if (offsetx > 0.2f) {
                    offsetx = 0.2f;
                }

                if (offsetx < -0.2f) {
                    offsetx = -0.2f;
                }

                if (offsety > 0.2f) {
                    offsety = 0.2f;
                }

                if (offsety < -0.2f) {
                    offsety = -0.2f;
                }
            }
        }
    }
#else
    if (enableScreenAdj) {
        if (globals.pad0->pressed & k_XPAD_C) {
            offsetx = oldOffsetx;
            offsety = oldOffsety;
        }

        if (globals.pad0->pressed & k_XPAD_B) {
            offsetx = 0.0f;
            offsety = 0.0f;
        }

        if (globals.pad0->analog1.x > 45.0f) {
            apadx = globals.pad0->analog1.x - 45.0f;
            apadx = apadx > 90.0f ? 90.0f : apadx;
        }

        if (globals.pad0->analog1.x < -45.0f) {
            apadx = 45.0f + globals.pad0->analog1.x;
            apadx = apadx < -90.0f ? -90.0f : apadx;
        }

        if (globals.pad0->analog1.y > 45.0f) {
            apady = globals.pad0->analog1.y - 45.0f;
            apady = apady > 90.0f ? 90.0f : apady;
        }

        if (globals.pad0->analog1.y < -45.0f) {
            apady = 45.0f + globals.pad0->analog1.y;
            apady = apady < -90.0f ? -90.0f : apady;
        }

        if (globals.pad0->on & k_XPAD_UP) {
            offsety -= 0.001f;
        } else if (globals.pad0->on & k_XPAD_DOWN) {
            offsety += 0.001f;
        } else if (globals.pad0->on & k_XPAD_LEFT) {
            offsetx -= 0.001f;
        } else if (globals.pad0->on & k_XPAD_RIGHT) {
            offsetx += 0.001f;
        }

        if (globals.pad0->pressed & (k_XPAD_UP | k_XPAD_RIGHT | k_XPAD_DOWN | k_XPAD_LEFT)) {
            xSndMgrPlay(xSndMgrGetSoundGroup("mnu4_dial_click"), 0, NULL);
        }

        offsetx += 0.00006f * apadx;
        offsety += 0.00006f * apady;

        if (offsetx > 0.2f) {
            offsetx = 0.2f;
        }

        if (offsetx < -0.2f) {
            offsetx = -0.2f;
        }

        if (offsety > 0.2f) {
            offsety = 0.2f;
        }

        if (offsety < -0.2f) {
            offsety = -0.2f;
        }
    }
#endif

    zScene* pScene = globals.sceneCur;
    xASSERT_L(4939, pScene);
    xBase** ppBaseObjs = pScene->update_base;

#if DEBUG
    xQuickCullDebugUpdate();
#endif

#if DEBUG || RELEASE
    if (globals.debugLink && globals.enableRealTimeUpdate) {
        globals.debugLink->Update(elapsedSec);
    }
#endif

    ztextbox::update_all(*pScene, elapsedSec);
    ztalkbox::update_all(*pScene, elapsedSec);
    zUIMgrUpdate(elapsedSec);

    if (!isPaused) {
#if IN_JUL19
        zHangable_Update(elapsedSec);
#else
        zCheatUpdate(elapsedSec);
#endif

        zInteraction_Update(elapsedSec);

        zIcon_Update(elapsedSec);

        zRubbleGeneratorUpdate(pScene, elapsedSec);

#if !RAT && !ROTU
        zCombo_Update(elapsedSec);
#endif
    } else {
        zCombo_Paused();
    }

#if RAT || ROTU
    if (CURPLAYERS[0]->model) {
        if (xVec3Dist(&sOldPosPlayer, (xVec3*)&CURPLAYERS[0]->model->Mat->pos) > 5.0f ||
            xVec3Dist(&sOldPosCamera, &globals.cam->mat.pos) > 5.0f) {
            sSuddenMove = TRUE;
        } else {
            sSuddenMove = FALSE;
        }
    }

    sOldPosPlayer = *(xVec3*)&CURPLAYERS[0]->model->Mat->pos;
#else
    if (ZPLAYER->model) {
        if (xVec3Dist(&sOldPosPlayer, (xVec3*)&ZPLAYER->model->Mat->pos) > 5.0f ||
            xVec3Dist(&sOldPosCamera, &globals.cam->mat.pos) > 5.0f) {
            sSuddenMove = TRUE;
        } else {
            sSuddenMove = FALSE;
        }
    }

    sOldPosPlayer = *(xVec3*)&ZPLAYER->model->Mat->pos;
#endif
    sOldPosCamera = globals.cam->mat.pos;

    xUpdateCull_Update(globals.updateMgr, sSuddenMove ? 100 : 5);

#if RAT || ROTU
    for (i = 0; i < (S32)pScene->num_update_base; i++) {
#else
    for (i = 0; i < pScene->num_update_base; i++) {
#endif
        xBase* bob = ppBaseObjs[i];
        xASSERT_L(5009, bob);

        if (!(bob->baseFlags & k_XBASE_IS_ENABLED)) {
            continue;
        }

        if (bob->baseFlags & k_XBASE_IS_UPDATE_CULLED) {
            continue;
        }

        switch (bob->baseType) {
        case eBaseTypeUIFont:
            if (((xEnt*)bob)->update) {
                ((xEnt*)bob)->update((xEnt*)bob, pScene, elapsedSec);
            }
            break;
#if IN_JUL19
        case eBaseTypeZipLine:
            if (((xEnt*)bob)->update && !isPaused)
                ((xEnt*)bob)->update((xEnt*)bob, pScene, elapsedSec);
            break;
#endif
        case eBaseTypeTrigger:
        case eBaseTypePickup:
        case eBaseTypePlatform:
        case eBaseTypeDoor:
        case eBaseTypeSavePoint:
        case eBaseTypeItem:
        case eBaseTypeStatic:
        case eBaseTypeDynamic:
        case eBaseTypePendulum:
        case eBaseTypeHangable:
        case eBaseTypeButton:
        case eBaseTypeDestructObj:
        case eBaseTypeEGenerator:
        case eBaseTypeNPC:
        case eBaseTypeBoulder:
        case eBaseTypeTeleportBox:
#if RAT || ROTU
        case eBaseTypeFreezableObject:
#else
        case eBaseTypeDuplicator:
#endif
#if RAT
        case eBaseTypeSpringboard:
        case eBaseTypeCarryableObject:
        case eBaseTypePushableObject:
#endif
            if (((xEnt*)bob)->update && !isPaused)
                ((xEnt*)bob)->update((xEnt*)bob, pScene, elapsedSec);
            break;
        case eBaseTypeTrainCar:
        {
            xEnt* ent = (xEnt*)bob;
            if (ent->update && !isPaused) {
                ent->update(ent, pScene, elapsedSec);
            }
            break;
        }
        case eBaseTypeTimer:
            if (isPaused) {
                static U32 sUITimers[NUM_PAUSE_TIMERS];
                static U32 init = FALSE;
                if (!init) {
                    for (S32 timer = 0; timer < NUM_PAUSE_TIMERS; timer++) {
                        char str[32];
                        sprintf(str, "pause_timer%d", timer);
                        sUITimers[timer] = xStrHash(str);
                    }
                    init = TRUE;
                }

                for (S32 timer = 0; timer < NUM_PAUSE_TIMERS; timer++)
                    if (bob->id == sUITimers[timer]) {
                        xTimerUpdate(bob, pScene, elapsedSec);
                        break;
                    }
            } else {
                xTimerUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeScript:
            if (!isPaused) {
                zScriptUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeFog:
            if (!isPaused) {
                xFogUpdate(bob, pScene, elapsedSec);
            }
            break;
#if RAT || ROTU
        case eBaseTypeParticleEmitter:
            if (!isPaused) {
                xParEmitterUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeParticleSystem:
            if (!isPaused && !zGameIsPaused()) {
                xParSysUpdate(bob, pScene, elapsedSec);
            }
            break;
        case eBaseTypeSparkEmitter:
            if (!isPaused)
                ((zSparkEmitter*)bob)->Update(elapsedSec);
            break;
#else
        case eBaseTypeLight:
            if (!isPaused) {
                zLightUpdate(bob, pScene, elapsedSec);
            }
            break;
#endif
        case eBaseTypeSurface:
            if (!isPaused || ((xSurface*)bob)->type == 3)
                zSurfaceUpdate(bob, pScene, elapsedSec);
            break;
        case eBaseTypeCameraFly:
            if (!isPaused)
                zCameraFly_Update(bob, pScene, elapsedSec);
            break;
        case eBaseTypeFunctionGenerator:
            if (!isPaused) {
                xFunctionGenerator* fg = (xFunctionGenerator*)bob;
                fg->Update(elapsedSec);
            }
            break;
        }
    }

#if RAT
    zModule::Mgr_Timestep(elapsedSec);
#elif ROTU
    if (CURPLAYERS[0]->Get_nearEnemy()) {
        zBulletTime_Stop();
    }
#elif !IN_JUL19
    if (ZPLAYER->Get_nearEnemy()) {
        zBulletTime_Stop();
    }
#endif

#if RAT || ROTU
    if (!isPaused) {
#if RAT
        zNPCGateMgr::SceneUpdate();
#endif
        zNPCMgr_sceneTimestep(pScene, elapsedSec);
#if RAT
        zNPCManagerSceneTimestep(pScene, elapsedSec);
#endif
    }
#endif

    if (!isPaused) {
        zEntSimpleObj_MgrCustomUpdate(pScene, elapsedSec);
    }

#if DEBUG
    xEntBoulder_SetSnapCamera();
#endif

#if !IN_JUL19
    xCMupdate(elapsedSec);
#endif

    if (!isPaused) {
        xFXHighDynamicRangeUpdate(elapsedSec);

        zReactiveUpdate(elapsedSec);
        zSpotlight::update_all(elapsedSec);
#if RAT || ROTU
        xLightUpdateAll(elapsedSec);
#endif

        zFrozoneIceUpdate(elapsedSec);
#if !IN_JUL19
        zSmashRingUpdate(elapsedSec);
        zShrapnelEmitterUpdate(elapsedSec);
        zTransientModelUpdate(elapsedSec);
#endif
        zLaserBeam::update_all(elapsedSec);
#if !IN_JUL19
        zHangable_Update(elapsedSec);
#endif
        zFlameEmitter::update_all(elapsedSec);
#if ROTU
        zFrostEffect::Update(elapsedSec);
        zFrozoneBlast::Update(elapsedSec);
        zFXFreezeNPC::Update(elapsedSec);
#elif ALLGAMES_SUPPORT
        zFrostEffect::Update(elapsedSec);
        zFrozoneBlast::Update(elapsedSec);
        zFXFreezeNPC::Update(elapsedSec);
#endif
#line 4555

        zSmokeUpdate(elapsedSec);
        zSplashUpdate(elapsedSec);
#if !RAT && !ROTU
        zSparkUpdate(pScene, elapsedSec);
#endif
        zGrass::update(elapsedSec);
        zDustUpdate(elapsedSec);

        zPickup::UpdateAll(elapsedSec);
#if CRASH_SUPPORT
        zGoolObject_SceneUpdate(elapsedSec);
#endif
#line 4565
#if RAT || ROTU
        zVent::updateAll(elapsedSec);
#endif

        iWaterUpdate(elapsedSec);

        zActionLineUpdate(elapsedSec);

        zLightningUpdate(elapsedSec);

        zShrapnel_Update(elapsedSec);

        zTransient::update(elapsedSec);

        zFXUpdate(elapsedSec);

        zLOD_Update(sSuddenMove ? 100 : 5);

        zParticleUpdate(elapsedSec);
#if !IN_JUL19
        zParticleCustomUpdate(elapsedSec);
#endif

        xDecal::update(elapsedSec);
        xDecalUpdate(elapsedSec);

        zWaterhoseMgr::Update(elapsedSec);
        zFlameThrowerMgr::Update(elapsedSec);
        zIncrediSlamMgr::Update(elapsedSec);

        timehandler_mgr.update(elapsedSec);
#if RAT || ROTU
        zScreenWarp::UpdateAll(elapsedSec);
        xScreenWarp::update(elapsedSec);

        xScreenFade::update_all(elapsedSec);

#if RAT
        zHUDCompassController::UpdateAll(elapsedSec);
        zButtonMasherController::UpdateAll(elapsedSec);

        zMiniME::Update(elapsedSec);

#if DEBUG || RELEASE
        xSceneDebugUpdate();
        xEntDebugUpdate();
#endif
#if ALLGAMES_SUPPORT
        zFXBossBrain::UpdateAll(elapsedSec);
#endif
#else
#line 4613
        zFXBossBrain::UpdateAll(elapsedSec);
#endif
#line 4615

        zLightweightManager::Update(elapsedSec);

        zAnimCustomUpdate();
#else
        xScreenWarp::update(elapsedSec);

#if IN_JUL19
        xCMupdate(elapsedSec);
#endif

        z::lightweight_manager::update(elapsedSec);
#endif
#line 4628

#if DEBUG || RELEASE
#if RAT || ROTU
        zNPCNavigationMesh::draw_all_meshes();
#endif
#endif

        if (pScene->pendingPortal) {
#if IN_JUL19
            zGameStateSwitch(eGameState_SceneSwitch);
#else
            if (pScene->pendingPortal->passet->sceneID == SCENE_ID_MNU_START) {
                zGameStateSwitch(eGameState_Exit);
            } else {
                zGameStateSwitch(eGameState_SceneSwitch);
            }
#endif
        }
    }

#if DEBUG && RAT
    zEditorLinkUpdate();
#endif

#if RAT
    zModule::Mgr_PostTimestep(elapsedSec);
#endif

    xSTATS_END(tsu, scene_update);
}

static void zShadowReceivers(); // UNUSED

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("env", "shadow flags:  %s %s\n")
#endif

#if DEBUG || RELEASE
U32 zbuffer_debug_lines = 1;
#endif

#if !IN_JUL19
#define NUM_CALLBACKS 2

static void (*zSceneSpecialRender_curFunc[NUM_CALLBACKS])() = { NULL, NULL };
static S32 zSceneSpecialRender_numFuncs;

void zSceneSpecialRenderSet(void (*callback)())
{
    xASSERT(callback != NULL);
    if (!callback) {
        return;
    }

    xASSERT(zSceneSpecialRender_numFuncs < NUM_CALLBACKS);
    if (zSceneSpecialRender_numFuncs >= NUM_CALLBACKS) {
        return;
    }

    zSceneSpecialRender_curFunc[zSceneSpecialRender_numFuncs] = callback;
    zSceneSpecialRender_numFuncs++;
}

static void zSceneSpecialRenderGo()
{
    if (zSceneSpecialRender_numFuncs >= 1) {
        for (S32 i = 0; i < zSceneSpecialRender_numFuncs; i++) {
            zSceneSpecialRender_curFunc[i]();
        }

        zSceneSpecialRender_numFuncs = 0;
    }
}
#endif

void zSceneRenderPreFX()
{
    zScene* s = globals.sceneCur;
    globals.currWorld = s->env->geom->world;
    xASSERT_L(5644, s);

    if (!s->enableDrawing) {
        return;
    }

#if !RAT && !ROTU
    iDrawSetDisplayOffset(offsetx, offsety);
#endif

    xLightKit_Enable(NULL, globals.currWorld);

#if RAT || ROTU
    xShadowManager_PreRender();
#endif

    if (!gGCwaterDisable) {
#if RAT || ROTU
        zRenderState(eRenderStateGCWaterBumpGen);
#elif IN_RETAIL
        zRenderState(SDRS_GCWaterBumpGen);
#endif
        iWaterBumpGen();
    }

#if RAT || ROTU
    zRenderState(eRenderStateSkyDomeBack);
    xSkyDome_Render();

    zRenderState(eRenderStateEnvironment);

    xLightAddLocalEnv(s->env);

    zEnvRender(s->env);
    xLightRemoveLocalEnv(s->env);
#else
    zRenderState(SDRS_SkyBack);
    xSkyDome_Render();

    zRenderState(SDRS_Environment);

    zLightAddLocalEnv();

    zEnvRender(s->env);
    zLightRemoveLocalEnv();
#endif

#if CRASH_SUPPORT
    zGoolRender_SceneRender(); // Crash level geometry and GOOL objects
#endif

#line 4754
    xScene* sc = s;
    xASSERT_L(5686, sc);

#if RAT || ROTU
    zRenderState(eRenderStateOpaqueModels);

    xLightPrepLocal();
#else
    zRenderState(SDRS_OpaqueModels);
#endif

    U32 shadowHackCase = 0;
    xEnt** entptr = &sc->actEnts[sc->numActEnts - 1];
    xEnt** entlast = &sc->actEnts[s->baseCount[eBaseTypeTrigger] + s->baseCount[eBaseTypePickup] + s->baseCount[eBaseTypeStatic]];

#if RAT
    zModule::Mgr_RenderPrep();
#endif

    xModelBucket_Begin();

    zEntSimpleObj_MgrUpdateRender(globals.currWorld, sTimeElapsed);

    zEntSimpleObj_MgrCustomRender();

    zReactiveRender();

    while (entptr >= entlast) {
        xEnt* ent = *entptr;
        xASSERT_L(5728, ent->baseType != eBaseTypeNPC);

        if (ent->collType != k_XENT_COLLTYPE_TRIG) {
            if (ent->collType == k_XENT_COLLTYPE_PC) {
                shadowHackCase = 1;
            }
            else if (ent->render) {
                ent->render(ent);
            }
        }
        entptr--;
    }
#if RAT
    zModule::Mgr_RenderToBuckets();
#endif

#if RAT || ROTU
    zNPCMgr_sceneRender();
#endif
#if RAT
    zNPCManagerSceneRender();
#endif

    zRubbleGeneratorRender();
#if !IN_JUL19
    zShrapnelEmitterRender();
    zTransientModelRender();
#endif
#if RAT || ROTU
    zFXModelRender();
#if ROTU
    zFXFrozoneSkis::Render();
    zFXBossBrain::EarlyRenderAll();
#elif ALLGAMES_SUPPORT
#line 4815
    zFXBossBrain::EarlyRenderAll();
#endif
#line 4817

    zLightweightManager::Render();
#elif !IN_JUL19
    z::lightweight_manager::render();
#endif
#line 4822

#if RAT
    zContextObjectClimbableRope::RenderAll();

    zContextObjectManager::Render();
#endif

    zShrapnel_Render();

    if (shadowHackCase == 1) {
#if RAT || ROTU
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            CURPLAYERS[i]->render(CURPLAYERS[i]);
        }
#else
        ZPLAYER->render(ZPLAYER);
#endif

        xLightKit_Enable(NULL, globals.currWorld);
    }

#if IN_JUL19
    z::lightweight_manager::render();
#endif

#if ROTU
    zInteraction_RenderModels();
#endif

    xModelBucket_RenderOpaqueBegin();
    xModelBucket_RenderOpaque(-1);

    zGrass::render();
    zDustRender();

#if RAT || ROTU
    zFXPostModelRender();
#endif

#if !IN_JUL19
    zPickup::RenderAll();
#endif

    xModelBucket_RenderAlphaBegin();

#if RAT || ROTU
    if (xModelBucket_RenderAny(eLAYER_PREPICKUP)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREPICKUP);
    }
#else
    if (xModelBucket_RenderAny(1)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(1);
    }
#endif

    xLightKit_Enable(NULL, globals.currWorld);

#if IN_JUL19
    zPickup::RenderAll();
#endif

#if RAT || ROTU
    if (xModelBucket_RenderAny(eLAYER_PRECUTSCENE)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PRECUTSCENE);
    }
#else
    if (xModelBucket_RenderAny(5)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(5);
    }
#endif

    if (globals.cmgr && globals.cmgr->csn->Ready) {
        if (!globals.sceneCur->env->lightKit) {
            xLightKit* objLightKit = NULL;
            zEnv* zen = globals.sceneCur->zen;
            xEnvAsset* easset = zen->easset;
            if (easset->objectLightKit) {
                objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
            }
            if (objLightKit) {
                xLightKit_Enable(objLightKit, globals.currWorld);
            }
        } else {
            xLightKit_Enable(globals.sceneCur->env->lightKit, globals.currWorld);
        }

        xCutscene_Render(globals.cmgr->csn, NULL, NULL, NULL);

        xLightKit_Enable(NULL, globals.currWorld);
    }

#if RAT || ROTU
    if (xModelBucket_RenderAny(eLAYER_PRESHADOW)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PRESHADOW);
    }
#else
    if (xModelBucket_RenderAny(9)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(9);
    }
#endif

    zSpotlight::early_render();

    xShadowManager_Render();

#if CRASH_SUPPORT
    zGoolShadow_Render(); // GOOL objects' shadows
#endif

#line 4933
    xShadowSimple_Render();

#if RAT || ROTU
    if (xModelBucket_RenderAny(eLAYER_POSTSHADOW)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_POSTSHADOW);
    }

    zRenderState(eRenderStateHDRBeginRender);
#endif
    xFXHighDynamicRangeStartRender();

#if RAT || ROTU
    zRenderStateSetDirty(k_ZRENDERSTATE_TEXTUREADDRESS);

    zRenderState(eRenderStateSpotlight);
#endif
    xLightVolume::render_all();

#if RAT || ROTU
    if (xModelBucket_RenderAny(eLAYER_PREDECAL)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREDECAL);
    }

    zRenderState(eRenderStateDecal);
#endif
    xDecal::render_all();
    xDecalRender();

#if RAT || ROTU
    if (xModelBucket_RenderAny(eLAYER_PREFX)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREFX);
    }

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);
#else
    if (xModelBucket_RenderAny(11)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(11);
    }
#endif
    zFrozoneIceRender();
#if ROTU || ALLGAMES_SUPPORT
    zFrostEffect::Render();
#endif

#if RAT || ROTU
    zRenderState(eRenderStateLightning);
#else
    zRenderState(SDRS_Lightning);
#endif
    zLightningRender();

    zActionLineRender();

#if RAT || ROTU
    zRenderState(eRenderStateRibbon);
#endif
    xFXRibbon::render_all();

    zCombatSystemRenderEffects();

#if RAT || ROTU
    xLightRenderAll();
#endif

#if IN_JUL19
    zLaserBeam::render_all();
#endif
    zSpotlight::render_all();
    zSplashRender();

#if RAT || ROTU
    zRenderState(eRenderStateFreezingNPCs);
    zNPCMgr_sceneRenderFreezing();
#endif

#if ROTU || ALLGAMES_SUPPORT
    zRenderState(eRenderStateAlphaModelsExplicit);
    zFXFreezeNPC::Render();
#endif

#if !IN_JUL19
    if (globals.cmgr && globals.cmgr->csn->Ready) {
        xModelBucket_RenderAlphaBegin();
    }
#endif

#if RAT || ROTU
    if (xModelBucket_RenderAny(eLAYER_PREPARTICLES)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREPARTICLES);
    }

    zRenderState(eRenderStateAlphaModels);

    zRenderState(eRenderStateEnvironment);

    xLightKit_Enable(s->env->lightKit, globals.currWorld);
    xEnvRender(s->env, true);
    xLightKit_Enable(NULL, globals.currWorld);

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    zRenderState(eRenderStateAlphaModels);
    xModelBucket_RenderAlphaLayer(eLAYER_POSTNORMAL4);

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    xLightKit_Enable(NULL, globals.currWorld);

#if DEBUG || RELEASE
    if (zbuffer_debug_lines) {
        iDrawEnd();
        iDrawBegin();
    }
#endif
#if DEBUG
    xLightDebugRender();
#endif

#if RAT
    zInteraction_Render();
#else
    zInteraction_RenderIcons();
#endif

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    zRenderState(eRenderStateLaserBeam);
#else
    if (xModelBucket_RenderAny(13)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(13);
    }

    zRenderState(SDRS_AlphaModels);

#if !IN_JUL19
    zRenderState(SDRS_Environment);
#endif
    xEnvRender(s->env, true);
#if IN_JUL19
    xModelBucket_RenderAlphaLayer(24);
#else
    zRenderState(SDRS_AlphaModels);
    xModelBucket_RenderAlphaLayer(23);
#endif

    xLightKit_Enable(NULL, globals.currWorld);

    if (xModelBucket_RenderAny(7)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(7);
    }

    zInteraction_Render();
    zReticle_Render();

    zNPCMgr_scenePostRender();
#endif
#if !IN_JUL19
    zLaserBeam::render_all();
#endif
    zFlameEmitter::render_all();
#if RAT || ROTU
    zVent::renderAll();

    zTransient::render();
    zScreenWarp::RenderAll();

    if (xModelBucket_RenderAny(eLAYER_PREPTANK)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PREPTANK);
    }

    zRenderState(eRenderStatePlayerEffects);
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->RenderEffects();
    }

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);
#else
    zTransient::render();

    if (xModelBucket_RenderAny(24)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(24);
    }
#endif

    zParticleRender();

    xPTankPoolRender();

#if RAT || ROTU
    if (xModelBucket_RenderAny(eLAYER_PRELASTFX)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_PRELASTFX);
    }
#else
    if (xModelBucket_RenderAny(26)) {
        zRenderState(SDRS_AlphaModels);
#if IN_JUL19
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
#endif
        xModelBucket_RenderAlphaLayer(26);
    }
#endif

#if RAT
    zModule::Mgr_RenderLayer(eLAYER_LAST);
#endif

#if RAT || ROTU
    zNPCMgr_scenePostRender();

    zRenderState(eRenderStateWaterHose);
    zWaterhoseMgr::Render();

    zRenderState(eRenderStateIncrediSlam);
#else
    if (xModelBucket_RenderAny(28)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(28);
    }

#if IN_JUL19
    z::lightweight_manager::post_render_3d();
#endif
    zWaterhoseMgr::Render();
#endif
    zIncrediSlamMgr::Render();
#if !IN_JUL19
    zSmashRingRender();
#endif
    xModelBlur::render_all();
#if ROTU
    zFXBossBrain::RenderAll();
#endif

#if RAT || ROTU
    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    if (xModelBucket_RenderAny(eLAYER_LAST)) {
        zRenderState(eRenderStateAlphaModels);
        xModelBucket_RenderAlphaLayer(eLAYER_LAST);
    }

    zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);

    zLightweightManager::PostRender3d();
    zLightweightManager::PostRender2d();
#else
#if !IN_JUL19
    z::lightweight_manager::post_render_3d();
    z::lightweight_manager::post_render_2d();
#endif

    ZPLAYER->RenderEffects();

    if (xModelBucket_RenderAny(31)) {
        zRenderState(SDRS_AlphaModels);
        xModelBucket_RenderAlphaLayer(31);
    }
#endif

#if !IN_JUL19
    zSceneSpecialRenderGo();
#endif

    xModelBucket_RenderAlphaEnd();

#if RAT || ROTU
    zForceFieldEffect::RenderAll();

    zReticle_Render();

    zRenderState(eRenderStateGlare);
    xScrFXGlareRender(globals.cam->mat);
    xScrFX_PulseGlaresRender(globals.cam->mat);
    xScrFXFullScreenGlareRender();

    zRenderState(eRenderStateScrFX);
    xScrFxRender(globals.screen->icam);
    zFXScreenRender();

    zNPCMgr_scenePostRenderCleanup();
#endif

#if RAT
    zModule::Mgr_RenderDone();
#endif

#if DEBUG || RELEASE
    xModelBucket_DoGCAsserts();
#endif
}

static void zSceneRenderPlayerAgain()
{
    if (globals.draw_player_after_fx) {
#if RAT || ROTU
        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Set_wasUpdated(true);

        zRenderState(eRenderStateOpaqueModels);

        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Render();
#else
#if !IN_JUL19
        ZPLAYER->Set_wasUpdated(true);
#endif

        zRenderState(SDRS_OpaqueModels);

        ZPLAYER->Render();
#endif
        xLightKit_Enable(NULL, globals.currWorld);
    }
}

static void zSceneRenderPostFX()
{
#if IN_JUL19
    if (globals.sceneCur->enableDrawing) {
        zRenderState(SDRS_Glare);
        xScrFXGlareRender(globals.cam->mat);
        xScrFX_PulseGlaresRender(globals.cam->mat);
        z::lightweight_manager::post_render_2d();
        xScrFXFullScreenGlareRender();
    }
#endif
    if (zGameModeGet() == eGameMode_Intro) {
        if (zGameStateGet() == eIntroState_Sony || zGameStateGet() == eIntroState_Publisher) {
            render_mem_card_no_space(bytesNeeded, availOnDisk, neededFiles,
                                     zGameStateGet() == eIntroState_Sony);
        }
    }

    if (globals.sceneCur->enableDrawing) {
        xScreenWarp::render(globals.screen->icam);

        xFXHighDynamicRangeRender(globals.screen->icam);

#if RAT || ROTU
        zRenderStateSetDirty(k_ZRENDERSTATE_VERTEXALPHA);
#endif

        xScrFxLensFlare_Render(globals.screen->icam);
    }

#if RAT || ROTU
    zRenderState(eRenderStateScrFX);
#endif
    iScrFxBegin();

    xScrFxRenderLetterBox(globals.screen->icam);
    iScrFxEnd();

    RwCameraEndUpdate(globals.screen->icam);

#if !IN_JUL19
    if (gGameMode != eGameMode_Game) {
        RwCameraClear(globals.screen->icam, NULL, rwCAMERACLEARZ);
    }
#endif

    RwCameraBeginUpdateWrapper(globals.screen->icam);
#if RAT || ROTU
    zRenderState(eRenderStateFont);
#else
    zRenderState(SDRS_Font);
#endif
    ztextbox::render_all();
    xDrawTextRender();
    ztalkbox::render_all();
#if RAT || ROTU
    xScreenFade::render_all();
#if RAT
    zHUDCompassController::RenderAll();
#endif

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->RenderCustomUI();
    }
#else
    ZPLAYER->RenderCustomUI();
#endif

    zUIMgrRender();

#if RAT
    zMiniME::Render();
#endif

#if DEBUG || RELEASE
    if (DRAW_SAFE_AREA) {
        xDrawSetColor(g_PIMP_GOLD);
        F32 left = 0.05f * FB_XRES;
        F32 right = FB_XRES - left;
        F32 top = 0.05f * FB_YRES;
        F32 bottom = FB_YRES - top;
        xDrawLine2D(left, top, right, top);
        xDrawLine2D(left, bottom, right, bottom);
        xDrawLine2D(left, top, left, bottom);
        xDrawLine2D(right, top, right, bottom);
    }
#endif

#if RAT || ROTU
    eGameMode mode = (eGameMode)zGameModeGet();

    switch (mode) {
    case eGameMode_Load:
        break;
    case eGameMode_Options:
    case eGameMode_Save:
    case eGameMode_Pause:
    case eGameMode_MonsterGallery:
    case eGameMode_Game:
        zRenderState(eRenderStateHUD);

        zHud::hud_system::instance().render();
        break;
    }
#else
    if (zPlayerGlobals::ENABLE_HUD) {
        eGameMode mode = (eGameMode)zGameModeGet();

#if IN_JUL19
        if (mode != eGameMode_Game) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        }
#endif

        switch (mode) {
        case eGameMode_Load:
            break;
        case eGameMode_Options:
        case eGameMode_Save:
        case eGameMode_Pause:
        case eGameMode_MonsterGallery:
        case eGameMode_Game:
            zRenderState(SDRS_HUD);

            zHud::hud_system::instance().render();
            break;
        }
    }
#endif

#if DEBUG
#if RAT || ROTU
    xLightDebugRender();
#endif
#endif

    if (zGameModeGet() == eGameMode_Intro) {
        if (zGameStateGet() == eIntroState_Sony || zGameStateGet() == eIntroState_Publisher) {
            render_mem_card_no_space(bytesNeeded, availOnDisk, neededFiles,
                                     zGameStateGet() == eIntroState_Sony);
        }
    }

    xCMrender();
    xTRCRender();

    if (zGameModeGet() == eGameMode_Intro) {
        if (zGameStateGet() == eIntroState_License) {
            xScrFxDrawScreenSizeRectangle();
        }
    }

    model_poly_count_helper();
}

void zSceneRender()
{
    xSTATS_BEGIN(tsr);

#if RAT || ROTU
    xDebugRenderLoopStart();
#endif

#if DEBUG || RELEASE
    if (xModelRenderLogEnabled()) {
        xModelRenderLogBegin();
    }
#endif

    zRenderStateBegin();

#if CRASH_SUPPORT
    // GOOL objects drawn between their 30 Hz frames
    zGoolRender_InterpBegin(zGoolObject_StepFraction());
#endif

#line 5430
    if (globals.sceneCur->enableDrawing) {
        zSceneRenderPreFX();
#if !RAT && !ROTU
#if !IN_JUL19
        zRenderState(SDRS_Glare);
        xScrFXGlareRender(globals.cam->mat);
        xScrFX_PulseGlaresRender(globals.cam->mat);
        xScrFXFullScreenGlareRender();
#endif
        xScrFxRender(globals.screen->icam);
#endif
    }

#if RAT || ROTU
    iDrawSetDisplayOffset(offsetx, offsety);
#endif

#if DEBUG || RELEASE
    if (gScreenDump == exSD_MASSIVE) {
        globals.draw_player_after_fx = true;
    }
#endif
#if RAT || ROTU
    if (globals.sceneCur->enableDrawing) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            if (CURPLAYERS[i]->Get_wasRendered()) {
                zSceneRenderPlayerAgain();
                break;
            }
        }
    }
#else
#if IN_JUL19
    if (globals.sceneCur->enableDrawing) {
#else
    if (globals.sceneCur->enableDrawing && ZPLAYER->Get_wasRendered()) {
#endif
        zSceneRenderPlayerAgain();
    }
#endif

#if DEBUG || RELEASE
    if (gScreenDump == exSD_MASSIVE) {
#if RAT || ROTU
        zRenderState(eRenderStateGlare);
#else
        zRenderState(SDRS_Glare);
#endif
        xScrFXGlareRender(globals.cam->mat);
        xScrFXFullScreenGlareRender();
        globals.draw_player_after_fx = false;
    } else {
        zSceneRenderPostFX();
    }
#else
    zSceneRenderPostFX();
#endif

#if CRASH_SUPPORT
    zModelView_Render(); // the built-in model viewer, over everything when it's open
    zGoolRender_InterpEnd();
#endif
#line 5487

    xSTATS_END(tsr, scene_render);

#if RAT || ROTU
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i]->WasRendered()) {
            CURPLAYERS[i]->PostRenderCleanup();
        }
    }
#else
    if (ZPLAYER->WasRendered()) {
        ZPLAYER->PostRenderCleanup();
    }
#endif

#if DEBUG || RELEASE
    if (xModelRenderLogEnabled()) {
        xModelRenderLogEnd();
    }
#endif
#if RAT || ROTU
    xDebugRenderLoopEnd();
#endif
}

struct IDBasePair
{
    U32 id;
    xBase* base;
};

static IDBasePair* scobj_idbps;
static S32 scobj_size = -1;
static S32 nidbps = -1;

static void zSceneObjHashtableInit(S32 nobj)
{
    xASSERT_L(6526, nobj > 0);
    scobj_idbps = (IDBasePair*)xMEMALLOC_L(nobj * sizeof(IDBasePair), 0, eMemMgrTag_Scene, 0, 6527);
    xASSERT_L(6528, scobj_idbps);
    memset(scobj_idbps, 0, nobj * 8);
    scobj_size = nobj;
    nidbps = 0;
}

static void zSceneObjHashtableExit()
{
    xASSERT_L(6536, scobj_size > 0);
    xASSERT_L(6537, scobj_idbps);

    scobj_idbps = NULL;
    scobj_size = -1;
    nidbps = -1;
}

static S32 zSceneObjHashtableSize(); // UNUSED

static S32 zSceneObjHashtableUsage() { return nidbps; }

void zSceneObjHashtableAdd(U32 id, xBase* base)
{
    xASSERT_FMT_L(6556, id, "0 is an invalid ID. Did you set up your game object correctly?");
#if DEBUG
    if (!id) {
        S32 haha = 0;
    }
#endif
    S32 k = id & (scobj_size - 1);
    S32 chkd = 0;
    while (chkd < scobj_size) {
        IDBasePair* idbp = &scobj_idbps[k];
        if (!idbp->id) {
            idbp->id = id;
            idbp->base = base;
            nidbps++;
            return;
        }

        if (++k == scobj_size) {
            k = 0;
        }
        chkd++;
    }
    iprintf("zSceneObjHashtableAdd: hash table full!\n");
}

static xBase* zSceneObjHashtableGet(U32 id)
{
    S32 k = id & (scobj_size - 1);
    S32 chkd = 0;
    while (chkd < scobj_size) {
        IDBasePair* idbp = &scobj_idbps[k];
        if (idbp->id == id) {
            return idbp->base;
        }
        if (!idbp->id) {
            return NULL;
        }

        if (++k == scobj_size) {
            k = 0;
        }
        chkd++;
    }

    return NULL;
}

xBase* zSceneFindObject(U32 gameID)
{
    return zSceneObjHashtableGet(gameID);
}

char* zSceneGetName(U32 gameID)
{
    xBase* b = zSceneFindObject(gameID);
    if (b) {
        return zSceneGetName(b);
    }

    const char* n = xSTAssetName(gameID);
    if (n) {
        return (char*)n;
    }
    return "";
}

char* zSceneGetName(xBase* b)
{
    xASSERT_L(6653, b);

    if (b) {
        const char* n = xSTAssetName(b->id);
        if (n) {
            return (char*)n;
        }
    }
    return "";
}

void zSceneForAllBase(zSceneCallback func, void* data)
{
    xASSERT_L(6677, func);

    zScene* s = globals.sceneCur;

    if (s) {
        for (U16 i = 0; i < s->num_base; i++) {
            xASSERT_L(6685, s->base[i]);
            if (!func(s->base[i], s, data)) {
                break;
            }
        }
    }
}

void zSceneForAllBase(zSceneCallback func, S32 baseType, void* data)
{
    xASSERT_L(6705, func);

    zScene* s = globals.sceneCur;
    if (s) {
        for (U16 i = 0; i < s->num_base; i++) {
            xASSERT_L(6712, s->base[i]);
            if (baseType == s->base[i]->baseType) {
                if (!func(s->base[i], s, data)) {
                    break;
                }
            }
        }
    }
}

#if DEBUG
void zSceneDebugModeCB()
{
    static S32 show_loadtime = FALSE;
    static S32 show_allscene = FALSE;

    if (globals.sceneCur) {
        U32 scnid;
        char* sceneStr;
        sceneStr = (char*)&globals.sceneCur->sceneID;
        scnid = globals.sceneCur->sceneID;
        DECOMP_FORCEVREGS(scnid);
        xprintf("SCENE %c%c%c%c\n", sceneStr[3], sceneStr[2], sceneStr[1], sceneStr[0]);

        xprintf("[X]   = RESTART GAME\n");
        xprintf("[O]   = LoadTime - Toggle show current %s\n", show_loadtime ? "Off" : "On");

        xprintf("[Tri] = LoadTime - Toggle show all scenes %s\n", show_allscene ? "Off" : "On");

        xprintf("[Sq]  = LoadTime - Dump full stats\n");

#if RAT || ROTU
        if (zPad::GetDebugPad()->Pressed(k_XPAD_A)) {
            iprintf("...restart game\n");
            show_loadtime = FALSE;
            zGameStateSwitch(eGameState_Dead);
        }
        else if (zPad::GetDebugPad()->Pressed(k_XPAD_B)) {
            show_loadtime = !show_loadtime;
        }
        else if (zPad::GetDebugPad()->Pressed(k_XPAD_C)) {
            show_allscene = !show_allscene;
        }
        else if (zPad::GetDebugPad()->Pressed(k_XPAD_D)) {
            xSTReportLoadTimes(0, FALSE);
        }
#endif

        if (show_loadtime && show_allscene) xSTReportLoadTimes(0, TRUE);
        else if (show_loadtime) xSTReportLoadTimes(scnid, TRUE);
        else {
            xprintf("MemLvl= %d\n", xMemGetBase());
            xprintf("MemLvl SceneStart= %d (HOP begins here if applies)\n", sMemDepthSceneStart);

            xprintf("MemLvl HIPStart= %d\n", sMemDepthJustHIPStart);
            xprintf("DebugSceneSwitchCount= %d\n", sDebugSceneSwitchCount);
        }
    }
}
#endif

static xBase* zSceneExitSoundIteratorCB(xBase* b, zScene*, void*)
{
    xSndMgrStopChildren((xEnt*)b);
    return b;
}

void zSceneMemLvlChkCB()
{
}

U32 zSceneLeavingLevel()
{
    char c;
    char d;
    char current[4] = { 0 };
    char dest[4] = { 0 };
    strncpy(current, xStrupr(xUtil_idtag2string(globals.sceneCur->sceneID)), 4);
    strncpy(dest, xStrupr(xUtil_idtag2string(globals.sceneCur->pendingPortal->passet->sceneID)), 4);
    c = current[0];
    d = dest[0];
    if (c == d) {
        return FALSE;
    }
    return TRUE;
}

const char* zSceneGetLevelName(U32 sceneID)
{
    S32 world, task;

    zDispatcher_FindWorldTask(sceneID, world, task);

    char c1 = sceneID >> 24;
    char c2 = (sceneID >> 16) & 0xFF;
    char c3 = (sceneID >> 8) & 0xFF;
    char c4 = sceneID & 0xFF;
    char name[32];
    sprintf(name, "UI TXT SCENE %c%c%c%c", c1, c2, c3, c4);
    const char* text = xTextFindString(name);
    if (text)
        return text;
    return "????";
}

const char* zSceneGetAreaName(U32 sceneID)
{
    S32 world, task;
    zDispatcher_FindWorldTask(sceneID, world, task);

    if (world > 0 && task > 0) {
        char name[32];

        sprintf(name, "TASK TXT %d-%d", world, task);
        const char* text = xTextFindString(name);
        if (text)
            return text;
    }
    return "????";
}

U32 zSceneGetLevelIndex()
{
    S32 world, task;
    zDispatcher_FindWorldTask(globals.sceneCur->sceneID, world, task);
    return world > 0 ? world - 1 : 0;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("r")
#endif

U32 zSceneCalcProgress()
{
#if IN_JUL19
    return 0;
#else
    return zUIIncrediblesGetGameProgress();
#endif
}

static S32 zSceneCalcProgress_serialTraverseCB(U32 clientID, xSerial* xser); // UNUSED

void zScene_UpdateFlyToInterface(F32 dt)
{
    zPickup::UpdateFlyToInterfaceAll(dt);
}

void zSceneCardCheckStartup_set(S32 needed, S32 available, S32 files)
{
    bytesNeeded = needed;
    availOnDisk = available;
    neededFiles = files;
}

void zSceneEnableVisited(zScene* s)
{
    U32 uiNameID;
    char uiName[64];
    const char* sceneName;
    xASSERT_L(7038, s);

    sceneName = xUtil_idtag2string(s->sceneID);
    xASSERT_L(7043, sceneName);
    strcpy(uiName, sceneName);

    uiName[1] = ' ';
    strcat(uiName, " VISITED");
    uiNameID = xStrHash(uiName);
    for (S32 i = 0; i < s->num_base; i++)
        if (s->base[i] && s->base[i]->baseType == eBaseTypeUI) {
            if (uiNameID == s->base[i]->id)
                s->base[i]->baseFlags |= k_XBASE_IS_ENABLED;
        }
}

void zSceneEnableScreenAdj(U32 enable)
{
    enableScreenAdj = enable;
}

void zSceneSetOldScreenAdj()
{
    oldOffsetx = offsetx;
    oldOffsety = offsety;
}

void zScene_ScreenAdjustMode_SetMenuOffset()
{
    menuOldOffsetx = offsetx;
    menuOldOffsety = offsety;
}

bool zScene_ScreenAdjustMode_WasAdjusted()
{
    return !(menuOldOffsetx == offsetx && menuOldOffsety == offsety);
}

void zScene_ScreenAdjustMode_GetMenuOffset()
{
    offsetx = menuOldOffsetx;
    offsety = menuOldOffsety;
}

void zSceneResetScreenAdj()
{
    zScene_ScreenAdjustMode_GetMenuOffset();
}

U32 zScene_ScreenAdjustMode() { return enableScreenAdj; }

#if IN_JUL19
static void zSceneAutoSave()
{
}
#endif

#define HIP_ASSET_VERSION 0xA000F

bool zSceneLoadPackFile(U32 id, S32 options, bool noLocalized, const char* filename)
{
#if !IN_JUL19
    sLoadingPackFile = true;
#endif

    S32 versionNumber;
    if (filename)
#if RAT || ROTU
        versionNumber = xSTPreLoadScene(id, NULL, options, 0x10, filename);
#else
        versionNumber = xSTPreLoadScene(id, NULL, options, 4, filename);
#endif
    else
        versionNumber = xSTPreLoadScene(id, NULL, options, 0, NULL);

    if (!versionNumber && (options & XST_OPTS_MASKHH)) {
#if !IN_JUL19
        sLoadingPackFile = false;
#endif
        return false;
    }
    xASSERT_FMT_L(7115, versionNumber >= HIP_ASSET_VERSION, "Cannot load hip for scene %c%c%c%c", id >> 24, (id >> 16) & 0xFF, (id >> 8) & 0xFF, id & 0xFF);
    xSTQueueSceneAssets(id, options);

    F32 pdone;
    while ((pdone = xSTLoadStep(id)) < 1.0f) {
    }

    xSTDisconnect(id, options);

    if (!noLocalized && (options & XST_OPTS_MASKHH) == XST_OPTS_HIP) {
        S32 versionNumber;
        char buffer[256];
        if (filename) {
            char* token = strtok((char*)filename, ".");
            if (token)
                sprintf(buffer, "%s%s.HIP", token, xSTGetLocalizationCode());
            else
                sprintf(buffer, "%s%s.HIP", filename, xSTGetLocalizationCode());
#if RAT || ROTU
            versionNumber = xSTPreLoadScene(id, NULL, XST_OPTS_LOCAL, 0x10, buffer);
#else
            versionNumber = xSTPreLoadScene(id, NULL, XST_OPTS_LOCAL, 4, buffer);
#endif
        } else {
            versionNumber = xSTPreLoadScene(id, NULL, XST_OPTS_LOCAL, 0, NULL);
        }

        if (versionNumber >= HIP_ASSET_VERSION) {
            xVALIDATE_L(7147, versionNumber >= HIP_ASSET_VERSION);
            xSTQueueSceneAssets(id, XST_OPTS_LOCAL);

            F32 pdone;
            while ((pdone = xSTLoadStep(id)) < 1.0f) {
            }

            xSTDisconnect(id, XST_OPTS_LOCAL);
        }
    }
#if !IN_JUL19
    sLoadingPackFile = false;
#endif
    return true;
}

#if DEBUG || RELEASE
bool zSceneUpdateAsset(xBase& sceneObject, void* asset, U32 assetSize)
{
    S32 i = 0;

    while (sInitTable[i].name) {
        if (sceneObject.baseType == sInitTable[i].baseType) {
            if (sInitTable[i].objectInitFunc) {
                sInitTable[i].objectInitFunc(&sceneObject, asset);
                return true;
            }
        }
        i++;
    }

    for (i = 0; i < ARRAY_LENGTH(dynamic_types); i++) {
        if (sceneObject.baseType == dynamic_types[i].type && dynamic_types[i].load) {
            dynamic_types[i].load(sceneObject, *(xDynAsset*)asset, assetSize);
            return true;
        }
    }

    return false;
}
#endif

#if DEBUG || RELEASE
const char** all_texture_labels;
U32* all_texture_ids;
U32 all_texture_count;
const char** all_entity_labels;
U32* all_entity_ids;
U32 all_entity_count;
const char** all_models_labels;
U32* all_models_ids;
RpAtomic** all_models_pointers;
S32 all_models_count;

static S32 icompare_strings(const void* e1, const void* e2)
{
    return xStricmp(*(const char**)e1, *(const char**)e2);
}

struct TexKAndL
{
    RwTexture* tex;
    F32 k;
    U32 L;
};

TexKAndL* texKAndL;

static void on_change_k_and_L(const tweak_info&); // UNUSED

static void add_texture_tweaks()
{
    all_texture_count = xSTAssetCountByType('RWTX');
    all_texture_count++;

    char* label_buffer = (char*)xDebugTweak_StaticAlloc(all_texture_count * 128);
    all_texture_labels = (const char**)xDebugTweak_StaticAlloc(all_texture_count * sizeof(char*));
    all_texture_ids = (U32*)xDebugTweak_StaticAlloc(all_texture_count * sizeof(U32));
    char* tweak_buffer = (char*)xDebugTweak_StaticAlloc(all_texture_count * 128);

    all_texture_labels[0] = "<None>";
    all_texture_ids[0] = 0;
    char** labels = (char**)all_texture_labels + 1;
    U32* ids = all_texture_ids + 1;
    S32 size = all_texture_count - 1;
    texKAndL = (TexKAndL*)xMEMALLOC_L(size * sizeof(TexKAndL), 0, eMemMgrTag_Texture, 0, 7266);

    for (S32 i = 0; i < size;) {
        PKRAssetTOCInfo info;
        if (!xSTGetAssetInfoByType('RWTX', i, &info) || !info.aid) {
            size--; continue;
        }
        const char* name = xSTAssetName(info.aid);
        if (!name) sprintf(label_buffer, "\xad\xad%08X", info.aid);
        else sprintf(label_buffer, "%s", name);

        RwTexture* texture = (RwTexture*)info.mempos;

        if (texture) {
            char tweak_name[128];
            sprintf(tweak_name, "Assets|Textures|%s\002", label_buffer);
            sprintf(tweak_buffer,
                    "{f=2}{w*.5}{h*.5}%3dx%3dx%2d\t{c=ffffffff}{tex:0x%08X;scale=screen_height;dst=0,.01,.15,.15;off=.15,.16}", texture->raster->width, texture->raster->height, texture->raster->depth, info.aid);

            xTWEAK_MESSAGE(tweak_name, tweak_buffer, NULL, NULL, 0x2);
            sprintf(tweak_name, "Assets|Texture Settings|%s\002", label_buffer);
            xTWEAK_MESSAGE(tweak_name, tweak_buffer, NULL, NULL, 0x2);
            tweak_buffer += strlen(tweak_buffer) + 1;
        }

        if (name)
            sprintf(label_buffer, "{wrap=char}%s", name);
        labels[i] = label_buffer;
        label_buffer += strlen(label_buffer);
        sprintf(label_buffer, "\n{c=ffffffff}{tex:0x%08X;scale=screen_height;dst=0,0,.2,.2;off=.2,.2}", info.aid);

        label_buffer += strlen(label_buffer) + 1;

        i++;
    }

    qsort(labels, size, sizeof(char*), icompare_strings);
    for (S32 i = 0; i < size; i++) {
        char* s = labels[i];
        if (!memcmp(s, "\xad\xad", 2)) {
            ids[i] = atox(substr::create(s + 2, 8));
            s[0] = '0'; s[1] = 'x';
        } else {
            s += 11;
            char* end = std::strchr(s, '\n');
            size_t size = !end ? strlen(s) : end - s;
            ids[i] = xStrHash(s, size);
        }
    }

    all_texture_count = size + 1;
}

static void add_entity_tweaks()
{
    all_entity_count = 1;

    for (zSceneObjectInstanceDesc* it = sInitTable; it->name; it++)
        if (xEntValidType(it->baseType))
            all_entity_count += xSTAssetCountByType(it->assetType);
    for (const dynamic_type_data* it = dynamic_types, *end = it + ARRAY_LENGTH(dynamic_types); it != end; it++)
        if (it->is_ent)
            all_entity_count += count_dynamic_types(it->name);

    char* label_buffer = (char*)xDebugTweak_StaticAlloc(all_entity_count * 64);
    all_entity_labels = (const char**)xDebugTweak_StaticAlloc(all_entity_count * sizeof(char*));
    all_entity_ids = (U32*)xDebugTweak_StaticAlloc(all_entity_count * sizeof(U32));

    all_entity_labels[0] = "<None>";
    all_entity_ids[0] = 0;
    const char** labels = all_entity_labels + 1;
    U32* ids = all_entity_ids + 1;
    S32 index = 0;

    for (zSceneObjectInstanceDesc* it = sInitTable; it->name; it++) {
        if (!xEntValidType(it->baseType)) continue;
        for (S32 i = 0, end = xSTAssetCountByType(it->assetType); i < end; i++) {
            PKRAssetTOCInfo info;
            if (!xSTGetAssetInfoByType(it->assetType, i, &info) || !info.aid) continue;

            const char* name = xSTAssetName(info.aid);
            if (!name) {
                sprintf(label_buffer, "{c*ffaaaaaa}%s{~:c}\n\xad\xad%08X", it->name, info.aid);
            } else {
                sprintf(label_buffer, "{c*ffaaaaaa}%s{~:c}\n%s", it->name, name);
            }
            labels[index] = label_buffer;
            label_buffer += strlen(label_buffer) + 1;
            index++;
        }
    }
    for (S32 i = 0, end = xSTAssetCountByType('DYNA'); i < end; i++) {
        bool is_ent = false;
        const xDynAsset* a = (const xDynAsset*)xSTFindAssetByType('DYNA', i, NULL);
        const dynamic_type_data* it = dynamic_types;
        const dynamic_type_data* myend = it + ARRAY_LENGTH(dynamic_types);
        for (; it != myend; it++)
            if (a->type == xStrHash(it->name)) {
                is_ent = it->is_ent;
                break;
            }
        if (!is_ent) continue;

        PKRAssetTOCInfo info;
        if (!xSTGetAssetInfoByType('DYNA', i, &info) || !info.aid) continue;

        const char* name = xSTAssetName(info.aid);
        if (!name) {
            sprintf(label_buffer, "{c*ffaaaaaa}%s{~:c}\n\xad\xad%08X", it->name, info.aid);
        } else {
            sprintf(label_buffer, "{c*ffaaaaaa}%s{~:c}\n%s", it->name, name);
        }
        labels[index] = label_buffer;
        label_buffer += strlen(label_buffer) + 1;
        index++;
    }

    qsort(labels, index, sizeof(char*), icompare_strings);
    for (S32 i = 0; i < index; i++) {
        char* s = strchr(labels[i], '\n') + 1;
        if (!memcmp(s, "\xad\xad", 2)) {
            ids[i] = atox(substr::create(s + 2, 8));
            s[0] = '0'; s[1] = 'x';
        } else
            ids[i] = xStrHash(s);
    }

    all_entity_count = index + 1;
}

static void convert_model_to_visibility(const tweak_info& info, void* value)
{
    RpAtomic* input = (RpAtomic*)info.context;
    bool* output = (bool*)value;
    *output = (RpAtomicGetFlags(input) & rpATOMICRENDER) != 0;
}

static void convert_visibility_to_model(const tweak_info& info, void* value)
{
    bool* input = (bool*)value;
    RpAtomic* output = (RpAtomic*)info.context;
    U32 flags = RpAtomicGetFlags(output);
    flags &= ~rpATOMICRENDER;
    if (*input)
        flags |= rpATOMICRENDER;
    RpAtomicSetFlags(output, flags);
}

static void disable_all_models(const tweak_info&)
{

    for (S32 i = 0; i < all_models_count; i++) {
        RpAtomic* model = all_models_pointers[i];
        if (model) {
            U32 flags = RpAtomicGetFlags(model);
            flags &= ~rpATOMICRENDER; RpAtomicSetFlags(model, flags);
        }
    }
}
static void enable_all_models(const tweak_info&)
{

    for (S32 i = 0; i < all_models_count; i++) {
        RpAtomic* model = all_models_pointers[i];
        if (model) {
            U32 flags = RpAtomicGetFlags(model);
            flags |= rpATOMICRENDER; RpAtomicSetFlags(model, flags);
        }
    }
}
static void toggle_all_models(const tweak_info&)
{

    for (S32 i = 0; i < all_models_count; i++) {
        RpAtomic* model = all_models_pointers[i];
        if (model) {
            U32 flags = RpAtomicGetFlags(model);
            flags ^= rpATOMICRENDER; RpAtomicSetFlags(model, flags);
        }
    }
}

struct ModelTweakInit
{
    const char* label;
    U32 id;
    RpAtomic* pointer;
};
static void prepare_model_list()
{
    xTWEAK_REMOVE("Debugging Options|Performance|Model Poly Counts");
    xTWEAK_REMOVE("Debugging Options|Performance|Model Counts");

    S32 modelCount = xSTAssetCountByType('MODL');

    all_models_labels = (const char**)xDebugTweak_StaticAlloc((modelCount + 1) * sizeof(char*));
    all_models_ids = (U32*)xDebugTweak_StaticAlloc((modelCount + 1) * sizeof(U32));
    all_models_pointers = (RpAtomic**)xDebugTweak_StaticAlloc((modelCount + 1) * sizeof(RpAtomic*));

    all_models_count = 0;
    all_models_labels[all_models_count] = "None";
    all_models_ids[all_models_count] = 0;
    all_models_pointers[all_models_count] = NULL;
    all_models_count++;

    ModelTweakInit* tweaks = (ModelTweakInit*)xDebugTweak_StaticAlloc(modelCount * sizeof(ModelTweakInit));
    U32 runningCount = 0;
    for (S32 i = 0; i < modelCount; i++) {
        PKRAssetTOCInfo info;
        if (xSTGetAssetInfoByType('MODL', i, &info) && info.aid) {
            tweaks[runningCount].label = xSceneID2Name(xglobals->sceneCur, info.aid);
            tweaks[runningCount].id = info.aid;
            tweaks[runningCount].pointer = (RpAtomic*)xSTFindAssetByType('MODL', i, NULL);

            char buffer[128];
            sprintf(buffer, "Debugging Options|Performance|Render Individual Models|%s", tweaks[runningCount].label);
            static tweak_callback cb = tweak_callback::create_converter(convert_model_to_visibility, convert_visibility_to_model);
            static bool dummy = true;
            xTWEAK_BOOL(buffer, &dummy, &cb, tweaks[runningCount].pointer, 0x6);

            runningCount++;
        }
    }
    static const tweak_callback cb_disable_all = { disable_all_models };
    xTWEAK_MESSAGE("Debugging Options|Performance|Render Individual Models|\001Disable All", "Go!", &cb_disable_all, NULL, 0x4);
    static const tweak_callback cb_enable_all = { enable_all_models };
    xTWEAK_MESSAGE("Debugging Options|Performance|Render Individual Models|\001Enable All", "Go!", &cb_enable_all, NULL, 0x4);
    static const tweak_callback cb_toggle_all = { toggle_all_models };
    xTWEAK_MESSAGE("Debugging Options|Performance|Render Individual Models|\001Toggle All", "Go!", &cb_toggle_all, NULL, 0x4);

    quicksort_istr(tweaks, runningCount, sizeof(ModelTweakInit));

    for (U32 i = 0; i < runningCount; i++) {
        all_models_labels[all_models_count] = tweaks[i].label;
        all_models_ids[all_models_count] = tweaks[i].id;
        all_models_pointers[all_models_count] = tweaks[i].pointer;
        all_models_count++;
    }
}

static void model_poly_count_helper()
{
}

namespace {
char** asset_map_labels[eBaseTypeCount];
U32* asset_map_ids[eBaseTypeCount];
U32 asset_map_size[eBaseTypeCount];

void create_widget_maps()
{
    S32 i, end, size, type, label_size;
    char* label;
    char** labels;

    static const char* none_label = "<None>";
    static const char** empty_labels = &none_label;
    static const U32 none_id = 0;
    static const U32* empty_ids = &none_id;
    for (type = 0; type < eBaseTypeCount; type++) {
        asset_map_size[type] = 1;
        asset_map_labels[type] = (char**)empty_labels;
        asset_map_ids[type] = (U32*)empty_ids;
    }

    for (zSceneObjectInstanceDesc* it = sInitTable; it->name; it++) {
        type = it->baseType;
        size = xSTAssetCountByType(it->assetType);
        if (size <= 0) continue;
        asset_map_size[type] = size + 1;
        labels = (char**)xDebugTweak_StaticAlloc(asset_map_size[type] * sizeof(char*));

        for (i = 0; i < size; i++) {
            PKRAssetTOCInfo info;
            xSTGetAssetInfoByType(it->assetType, i, &info);
            U32 id = info.aid;
            label = (char*)xSTAssetNameOrID(id);
            label_size = strlen(label) + 1;
            labels[i + 1] = (char*)xDebugTweak_StaticAlloc(label_size);
            memcpy(labels[i + 1], label, label_size);
        }

        asset_map_labels[type] = labels;
    }

    for (const dynamic_type_data* it = dynamic_types, *c_dtd_end = it + ARRAY_LENGTH(dynamic_types); it != c_dtd_end; it++) {
        type = it->type;
        size = count_dynamic_types(it->name);
        if (size <= 0) continue;

        asset_map_size[type] = 1;
        labels = (char**)xDebugTweak_StaticAlloc(size * sizeof(char*));
        asset_map_labels[type] = labels;
    }

    for (i = 0, end = xSTAssetCountByType('DYNA'); i < end; i++) {
        const xDynAsset* a = (const xDynAsset*)xSTFindAssetByType('DYNA', i, NULL);
        const dynamic_type_data* it = dynamic_types;
        const dynamic_type_data* myend = it + ARRAY_LENGTH(dynamic_types);
        for (; it != myend; it++) {
            if (a->type == xStrHash(it->name)) break;
        }
        if (it == myend) continue;

        PKRAssetTOCInfo info;
        if (!xSTGetAssetInfoByType('DYNA', i, &info) || !info.aid) continue;

        labels = asset_map_labels[it->type];
        U32& msize = asset_map_size[it->type];
        label = (char*)xSTAssetNameOrID(info.aid);
        label_size = strlen(label) + 1;
        labels[msize] = (char*)xDebugTweak_StaticAlloc(label_size * sizeof(char*));
        memcpy(labels[msize], label, label_size);
        msize++;
    }

    for (type = 0; type < eBaseTypeCount; type++) {
        size = asset_map_size[type];
        if (size <= 1) continue;

        labels = asset_map_labels[type];
        quicksort_istr(labels + 1, size - 1, sizeof(char*));

        U32* ids = (U32*)xDebugTweak_StaticAlloc(size * sizeof(U32));
        for (i = 1; i < size; i++) {
            label = labels[i];
            if (!imemcmp(label, "0x", 2) && strlen(label) == 10) {
                ids[i] = atox(label);
            } else {
                ids[i] = xStrHash(label);
            }
        }
        asset_map_ids[type] = ids;

        labels[0] = "<None>";
        ids[0] = 0;
    }
}

struct raster_pair
{
    RwRaster* raster;
    U32 id;
};

raster_pair* raster_map;
S32 raster_map_size;

struct compare_raster
{
    S32 operator()(RwRaster* raster, const raster_pair& b) { return (S32)raster - (S32)b.raster; }
};

void create_raster_map()
{
    const char** texture_labels;
    const U32* texture_ids;

    raster_map_size = zSceneGetTextureTweakMap(texture_labels, texture_ids);
    raster_map = new (eMemTweakType_0, eMemMgrTag_Scene) raster_pair[raster_map_size];
    for (S32 i = 0; i < raster_map_size; i++) {
        U32 id = texture_ids[i];
        raster_map[i].id = id;
        RwTexture* texture = !id ? NULL : (RwTexture*)xSTFindAsset(texture_ids[i]);
        raster_map[i].raster = !texture ? NULL : RwTextureGetRaster(texture);
    }
    quicksort_int(raster_map, raster_map_size, sizeof(raster_pair), 0);
}

struct asset_type_tweak_map
{
    U32 type;
    U32 dyn_type;
    union
    {
        S32 temp_index;
        char** labels;
    };
    U32* ids;
    S32 size;
};

asset_type_tweak_map* asset_type_maps;
S32 asset_type_maps_size;

struct temp_asset_info
{
    U32 type;
    U32 dyn_type;
    U32 id;
};

S32 compare_temp_asset_info(const void* e1, const void* e2)
{
    const temp_asset_info& t1 = *(const temp_asset_info*)e1;
    const temp_asset_info& t2 = *(const temp_asset_info*)e2;
    if (t1.type != t2.type) {
        return t1.type - t2.type;
    }

    return t1.dyn_type - t2.dyn_type;
}

struct compare_asset_type_tweak_map
{
    S32 operator()(const asset_type_tweak_map& t1, const asset_type_tweak_map& t2) const
    {
        if (t1.type != t2.type) {
            return t1.type - t2.type;
        }
        return t1.dyn_type - t2.dyn_type;
    }
};
#define MAX_ASSET_TYPES 256 // GUESSED NAME
void create_asset_type_map()
{
    U32* static_types = (U32*)xMEMPUSHTEMP_L(MAX_ASSET_TYPES * sizeof(U32), 0, 7945);
    S32 static_types_size = xSTGetAssetTypes(static_types, MAX_ASSET_TYPES);
    S32 total_assets = 0;
    for (S32 i = 0; i < static_types_size; i++)
        total_assets += xSTAssetCountByType(static_types[i]);

    temp_asset_info* assinfo_buffer = (temp_asset_info*)xMEMPUSHTEMP_L(total_assets * sizeof(temp_asset_info), 0, 7952);
    temp_asset_info* assinfo = assinfo_buffer;
    for (S32 i = 0; i < static_types_size; i++) {
        S32 type_assets = xSTAssetCountByType(static_types[i]);
        for (S32 j = 0; j < type_assets; j++) {
            assinfo->type = static_types[i];
            if (assinfo->type == 'DYNA') {
                xDynAsset* dynass = (xDynAsset*)xSTFindAssetByType('DYNA', j, NULL);
                assinfo->dyn_type = dynass->type;
            } else {
                assinfo->dyn_type = 0;
            }
            PKRAssetTOCInfo ainfo;
            xSTGetAssetInfoByType(assinfo->type, j, &ainfo);
            assinfo->id = ainfo.aid;
            assinfo++;
        }
    }
    xASSERT_L(7975, (assinfo-assinfo_buffer) == total_assets);
    qsort(assinfo_buffer, total_assets, sizeof(temp_asset_info), compare_temp_asset_info);

    U32 last_type = 0;
    U32 last_dyn_type = 0;
    asset_type_maps_size = 0;
    for (S32 i = 0; i < total_assets; i++) {
        const temp_asset_info& info = assinfo_buffer[i];
        if (info.type != last_type || info.dyn_type != last_dyn_type) {
            last_type = info.type;
            last_dyn_type = info.dyn_type;
            asset_type_maps_size++;
        }
    }

    asset_type_maps = new (eMemTweakType_0, eMemMgrTag_Scene) asset_type_tweak_map[asset_type_maps_size];
    S32 type_index = 0;
    asset_type_maps[0].type = assinfo_buffer[0].type;
    asset_type_maps[0].dyn_type = assinfo_buffer[0].dyn_type;
    for (S32 i = 0; i < total_assets; i++) {
        const temp_asset_info& info = assinfo_buffer[i];
        if (info.type != asset_type_maps[type_index].type || info.dyn_type != asset_type_maps[type_index].dyn_type) {
            type_index++;
            xASSERT_L(8005, type_index < asset_type_maps_size);
            asset_type_maps[type_index].type = info.type;
            asset_type_maps[type_index].dyn_type = info.dyn_type;
            asset_type_maps[type_index].size = 0;
            asset_type_maps[type_index].temp_index = i;
        }
        asset_type_maps[type_index].size++;
    }

    for (S32 i = 0; i < asset_type_maps_size; i++) {
        asset_type_tweak_map& atype = asset_type_maps[i];
        S32 temp_index = atype.temp_index;
        atype.labels = new (eMemTweakType_0, eMemMgrTag_Scene) char*[atype.size + 1];

        atype.size++;
        for (S32 j = 1; j < atype.size; j++) {
            const temp_asset_info& info = assinfo_buffer[j - 1 + temp_index];
            char* label = (char*)xSTAssetNameOrID(info.id);
            S32 label_size = strlen(label) + 1;
            atype.labels[j] = new (eMemTweakType_0, eMemMgrTag_Scene) char[label_size];
            memcpy(atype.labels[j], label, label_size);
        }

        quicksort_istr(atype.labels + 1, atype.size - 1, sizeof(char*));

        atype.ids = new (eMemTweakType_0, eMemMgrTag_Scene) U32[atype.size + 1];
        for (S32 j = 1; j < atype.size; j++) {
            const char* label = atype.labels[j];
            if (!imemcmp(label, "0x", 2) && strlen(label) == 10) {
                atype.ids[j] = atox(label);
            } else {
                atype.ids[j] = xStrHash(label);
            }
        }

        atype.labels[0] = "<None>";
        atype.ids[0] = 0;
    }

    xMEMPOPTEMP(assinfo_buffer);
    xMEMPOPTEMP(static_types);
}
} // namespace

static void add_scene_tweaks()
{
    create_widget_maps();
    add_texture_tweaks();
    add_entity_tweaks();
    prepare_model_list();
    create_raster_map();
    create_asset_type_map();
}

U32 zSceneGetTextureTweakMap(const char**& labels, const U32*& ids)
{
    labels = all_texture_labels;
    ids = all_texture_ids;
    return all_texture_count;
}

U32 zSceneGetModelTweakMap(const char**& labels, const U32*& ids)
{
    labels = all_models_labels;
    ids = all_models_ids;
    return all_models_count;
}

U32 zSceneGetEntityTweakMap(const char**& labels, const U32*& ids)
{
    labels = all_entity_labels;
    ids = all_entity_ids;
    return all_entity_count;
}

U32 zSceneGetWidgetTweakMap(const char**& labels, const U32*& ids, S32 type)
{
    xASSERT_L(8095, (type >= 0) && (type < eBaseTypeCount));
    labels = (const char**)asset_map_labels[type];
    ids = asset_map_ids[type];
    return asset_map_size[type];
}

U32 zSceneGetAssetTweakMap(const char**& labels, const U32*& ids, U32 asset_type, U32 dyn_type)
{
    asset_type_tweak_map key;
    key.type = asset_type;
    key.dyn_type = dyn_type;
    asset_type_tweak_map* end = asset_type_maps + asset_type_maps_size;
    asset_type_tweak_map* found = binary_find(asset_type_maps, end, key, compare_asset_type_tweak_map());

    if (found == end) {
        static const char* empty_label = "<None>";
        static const U32 empty_id = 0;
        labels = &empty_label;
        ids = &empty_id;
        return 1;
    }
    labels = (const char**)found->labels;
    ids = found->ids;
    return found->size;
}

U32 zSceneGetTextureIDFromRaster(RwRaster* raster)
{
    raster_pair* raster_map_end = raster_map + raster_map_size;
    raster_pair* found = binary_find(raster_map, raster_map_end, raster, compare_raster());
    if (found != raster_map_end) {
        return found->id;
    }
    return 0;
}
#endif

#if RAT
namespace {
U32 gLastSceneID;
} // namespace

void zSceneSetLastSceneID(U32 value)
{
    gLastSceneID = value;
}
#endif
