#include "xCommon.h"
#include "zAssetTypes.h"

#include "iAsync.h"
#include "iModel.h"
#include "xAnim.h"
#include "xAnimAsset.h"
#include "xFX.h"
#include "xGlobals.h"
#include "xHud.h"
#include "xJSP.h"
#include "xLightKit.h"
#include "xMorph.h"
#include "xMovePoint.h"
#include "xNavigationMeshAsset.h"
#include "xOutputMgr.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "xSplineAsset.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSubTitles.h"
#include "zAnimFx.h"
#include "zBase.h"
#include "zBehavior.h"
#include "zCutsceneMgr.h"
#include "zEnv.h"
#include "zGlobals.h"
#include "zInteraction.h"
#include "zNPCBaseIN2.h"
#include "zNPCCommon.h"
#include "zNPCTypes.h"
#include "zPlatform.h"
#include "zScene.h"
#if RAT
#include "zHumanVehiclePlayer.h"
#include "zMiniGameAvoidTheStuffPlayer.h"
#include "zMiniGameGrapeStomperPlayer.h"
#include "zMiniGamePufferoidsPlayer.h"
#include "zMiniGameRatOnBallPlayer.h"
#include "zNPCManager.h"
#include "zRatBallPlayer.h"
#include "zRemyPlayer.h"
#include "zSpringboard.h"
#else
#include "zNPC.h"
#include "zNPCMgr.h"
#include "zNPCMgrpv.h"
#include "zPlayer.h"
#endif
#if !RAT && !ROTU
#include "xCurveAsset.h"
#include "zDashPlayer.h"
#include "zDashTrack.h"
#include "zElastiGirlPlayer.h"
#include "zIncrediBallPlayer.h"
#include "zMain.h"
#include "zMrIncrediblePlayer.h"
#include "zNPCNavigationMesh.h"
#include "zTurret.h"
#include "zVioletPlayer.h"
#endif

#if !RAT
#include "decomp.h"
#endif

#include <stdio.h>
#include <string.h>

#if ALLGAMES_SUPPORT
#include "allgames/zAllGames.h"
#include "xCurveAsset.h"
#endif

#if CRASH_SUPPORT
#include "crash/zAnimConvert.h"
#include "crash/zCrashAssets.h"
#include "crash/zRwCompat.h"
#endif

#line 71
struct BrainTableEntry
{
    const char* name;
#if RAT
    eBrainType type;
#else
    en_npctyp type;
#endif
    U32 id;
};

typedef xAnimTable*(*AnimTableConstructor)(); // GUESSED NAME

#if !ROTU
struct AnimTableList
{
    const char* name;
    AnimTableConstructor constructor;
    U32 id;
};
#endif

static void* Model_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
#if !RAT && !ROTU
static void* Curve_Read(void*, U32, void* indata, U32 insize, U32* outsize);
#endif
static void* Navigation_Mesh_Read(void*, U32, void* indata, U32 insize, U32* outsize);
#if !RAT && !ROTU
static void* Dash_Track_Read(void*, U32, void* indata, U32 insize, U32* outsize);
#endif
static void Model_Unload(void* userdata, U32);
static void* BSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
static void BSP_Unload(void* userdata, U32);
static void* JSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize);
static void JSP_Unload(void* userdata, U32);
#if !ROTU
static void ATBL_Init();
#endif
static void* ATBL_Read(void*, U32 assetid, void* indata, U32, U32* outsize);
static void Anim_Unload(void* userdata, U32);
static void LightKit_Unload(void* userdata, U32);
static xAnimTable* Anim_ATBL_getTable(AnimTableConstructor func);
static void MovePoint_Unload(void* userdata, U32);
#if ALLGAMES_SUPPORT
static void* Curve_Read(void*, U32, void* indata, U32 insize, U32* outsize);
#endif
#line 114

static PKRAssetType assetTypeHandlers[] = {
    { 'BSP ', 0, 0, BSP_Read, NULL, NULL, NULL, NULL, BSP_Unload, NULL },
    { 'JSP ', 0, 0, JSP_Read, NULL, NULL, NULL, NULL, JSP_Unload, NULL },
    { 'TXD ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MODL', 0, 0, Model_Read, NULL, NULL, NULL, NULL, Model_Unload, NULL },
    { 'ANIM', 0, 0, NULL, NULL, NULL, NULL, NULL, Anim_Unload, NULL },
    { 'RWTX', 0, 0, RWTX_Read, NULL, NULL, NULL, NULL, TextureRW3_Unload, NULL },
    { 'LKIT', 0, 0, NULL, NULL, NULL, NULL, NULL, LightKit_Unload, NULL },
    { 'CAM ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
#if RAT || ROTU
    { 'CCRV', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
#endif
    { 'PLYR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'NPC ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ITEM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PKUP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TRIG', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SDF ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TEX ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TXT ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ENV ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ATBL', 0, 0, ATBL_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MINF', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PICK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PLAT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PEND', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MRKR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MVPT', 0, 0, NULL, NULL, NULL, NULL, NULL, MovePoint_Unload, NULL },
    { 'TIMR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CNTR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PORT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SND ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SNDS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'GRUP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MPHT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SFX ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SNDI', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'HANG', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SIMP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'BUTN', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SURF', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DSTR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'BOUL', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MAPR', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'GUST', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'VOLU', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'UI  ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'UIFT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TEXT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'COND', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DPAT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PRJT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'LOBM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'FOG ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'LITE', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PARE', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PARS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CSN ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CTOC', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CSNM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'EGEN', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ALST', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'RAW ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'LODT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SHDW', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DYNA', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'VIL ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'VILP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'COLL', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PARP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PIPT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DSCO', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'JAW ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SHRP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'FLY ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TRCK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
#if !RAT && !ROTU
    { 'CRV ', 0, 0, Curve_Read, NULL, NULL, NULL, NULL, NULL, NULL },
#endif
    { 'ZLIN', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DUPC', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SLID', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'NGMS', 0, 0, Navigation_Mesh_Read, NULL, NULL, NULL, NULL, NULL, NULL },
#if CRASH_SUPPORT
    // RenderWare animation files, converted to ANIM's format (zAnimConvert)
    { 'SKA ', 0, 0, zAnimConvert_SKA_Read, NULL, NULL, NULL, NULL, zAnimConvert_Unload, NULL },
    { 'ANM ', 0, 0, zAnimConvert_ANM_Read, NULL, NULL, NULL, NULL, zAnimConvert_Unload, NULL },
    // the older EvilEngine ANIM layout, converted to the current one
    { 'BNIM', 0, 0, zAnimConvert_BNIM_Read, NULL, NULL, NULL, NULL, zAnimConvert_Unload, NULL },
    // Crash Bandicoot entries, one per asset, named for their formats (zCrashAssets), and
    // texture pages
    { 'CVTX', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'GOOL', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'IMAG', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'INST', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'IPAL', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MDAT', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'MIDI', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PBAK', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SLST', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SVTX', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TGEO', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'WGEO', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ZDAT', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TPAG', 0, 0, zCrashAsset_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    // Crash entities (zCrashEnt) and Crash environments (zCrashEnv)
    { 'CENT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CENV', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
#endif
#if ALLGAMES_SUPPORT
    // The Incredibles' asset types Ratatouille doesn't have (docs/allgames.md): curves, and dash tracks (their
    // data, as packed; Dash's tracks come with Dash)
    { 'CRV ', 0, 0, Curve_Read, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DTRK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
#endif
#line 198
#if !RAT && !ROTU
    { 'DTRK', 0, 0, Dash_Track_Read, NULL, NULL, NULL, NULL, NULL, NULL },
#endif
    { 'ARNA', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CRDT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ATKT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'ONEL', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SGRP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
#if RAT || ROTU
    { 'SPLN', 0, 0, Spline_Read, NULL, NULL, NULL, NULL, NULL, NULL },
#else
    { 'SPLN', 0, 0, x::Spline_Read, NULL, NULL, NULL, NULL, NULL, NULL },
#endif
    { 'NPCS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SDFX', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'UIM ', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'DEST', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SSET', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SCRP', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'PGRS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TEXS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'CSSS', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SPLP', 0, 0, zAsset::spline_path::init, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'SUBT', 0, 0, xSubTitlesRead, NULL, NULL, NULL, NULL, xSubTitlesUnloaded, NULL },
    { 'GRSM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TRWT', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'RANM', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'TPIK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'WIRE', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 'BINK', 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { 0 }
};

#if RAT
BrainTableEntry g_brainTable[] = {
    { "NPC_TYPE_UNKNOWN", eBrainType_Unknown, 0 },
    { "NPC_TYPE_THIEF", eBrainType_NPC_Thief, 0 },
    { "NPC_TYPE_CHEF", eBrainType_NPC_Chef, 0 },
    { "NPC_TYPE_ALARMER", eBrainType_NPC_Alarmer, 0 },
    { "NPC_TYPE_WAITER", eBrainType_NPC_Waiter, 0 },
    { "NPC_TYPE_STIRRINGPLAYER", eBrainType_CMG_StirringPlayer, 0 },
    { "NPC_TYPE_STIRRINGREMY", eBrainType_CMG_StirringRemy, 0 },
    { "NPC_TYPE_LEFTARM", eBrainType_CMG_LeftArm, 0 },
    { "NPC_TYPE_RIGHTARM", eBrainType_CMG_RightArm, 0 },
    { "NPC_TYPE_POURNSWIRL", eBrainType_CMG_PourNSwirl, 0 },
    { "NPC_TYPE_SPRINGBOARD", eBrainType_NPC_SpringBoard, 0 },
    { "NPC_TYPE_CONTEXTSENSITIVE", eBrainType_NPC_ContextSensitive, 0 },
    { "NPC_TYPE_ANIMVIEWER", eBrainType_NPC_AnimViewer, 0 },
    { "NPC_TYPE_SWARM_OWL", eBrainType_NPC_SwarmOwl, 0 },
    { "NPC_TYPE_SIMPLETON", eBrainType_NPC_Simpleton, 0 },
#if RT_FIRST_PLAYABLE
    { "NPC_TYPE_INSTAKILL", eBrainType_NPC_InstaKill, 0 },
#endif
    { "PLAYER_TYPE_REMY", eBrainType_Player_Remy, 0 },
    { "PLAYER_TYPE_HUMAN_VEHICLE", eBrainType_Player_HumanVehicle, 0 },
    { "PLAYER_TYPE_RATBALL", eBrainType_Player_Ratball, 0 },
    { "PLAYER_TYPE_MG2_RATONBALL", eBrainType_Player_MG2_RatOnball, 0 },
    { "PLAYER_TYPE_MG3_PUFFEROIDS", eBrainType_Player_MG3_Pufferoids, 0 },
    { "PLAYER_TYPE_MG4_STOMPER", eBrainType_Player_MG4_GrapeStomper, 0 },
    { "PLAYER_TYPE_MG5_CONGALINE", eBrainType_Player_MG5_CongaLine, 0 },
    { "PLAYER_TYPE_MG6_AVOIDTHESTUFF", eBrainType_Player_MG6_AvoidTheStuff, 0 }
#if ALLGAMES_SUPPORT
    // Rise of the Underminer's and The Incredibles' brains (--allgames)
#define ALLGAMES_BRAIN(name, brain, player) , { name, brain, 0 }
#include "allgames/zAllGamesBrains.h"
#undef ALLGAMES_BRAIN
#endif
#line 259
};

eBrainType GetBrainType(U32 brainNameHash, U32 assetid)
{
    static bool initialized = false;
    if (!initialized) {
        initialized = true;
        for (S32 i = 0; i < (S32)ARRAY_LENGTH(g_brainTable); i++)
            g_brainTable[i].id = xStrHash(g_brainTable[i].name);
    }

    for (S32 i = 0; i < (S32)ARRAY_LENGTH(g_brainTable); i++) {
        if (brainNameHash == g_brainTable[i].id) {
            return g_brainTable[i].type;
        }
    }

    xASSERT_DESIGN_L(RT_FIRST_PLAYABLE ? 277 : 276, 0, "Can't find brain for npc asset %s!", xSceneID2Name(xglobals->sceneCur, assetid));
    return eBrainType_Unknown;
}
#else
BrainTableEntry g_brainTable[] = {
    { "NPC_TYPE_UNKNOWN", NPC_TYPE_UNKNOWN, 0 },
#if ROTU
    { "NPC_TYPE_HUMANOID", NPC_TYPE_HUMANOID, 0 },
    { "NPC_TYPE_RAT", NPC_TYPE_RAT, 0 },
    { "NPC_TYPE_CHICKEN", NPC_TYPE_CHICKEN, 0 },
    { "NPC_TYPE_DRILLER", NPC_TYPE_DRILLER, 0 },
    { "NPC_TYPE_SHOOTER", NPC_TYPE_SHOOTER, 0 },
    { "NPC_TYPE_BOMBER", NPC_TYPE_BOMBER, 0 },
    { "NPC_TYPE_ROBOTTANK", NPC_TYPE_ROBOTTANK, 0 },
    { "NPC_TYPE_ENFORCER", NPC_TYPE_ENFORCER, 0 },
    { "NPC_TYPE_SCIENTIST", NPC_TYPE_SCIENTIST, 0 },
    { "NPC_TYPE_BOSSUNDERMINERDRILL", NPC_TYPE_BOSSUNDERMINERDRILL, 0 },
    { "NPC_TYPE_BOSSUNDERMINERUM", NPC_TYPE_BOSSUNDERMINERUM, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT", PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT, 0 },
    { "PLAYER_TYPE_FROZONE", PLAYER_TYPE_FROZONE, 0 }
#else
    { "NPC_TYPE_BASIC", NPC_TYPE_BASIC, 0 },
    { "NPC_TYPE_COMMON", NPC_TYPE_COMMON, 0 },
    { "NPC_TYPE_MELEE", NPC_TYPE_MELEE, 0 },
    { "NPC_TYPE_MELEE_BOT", NPC_TYPE_MELEE_BOT, 0 },
    { "NPC_TYPE_MINE", NPC_TYPE_MINE, 0 },
    { "NPC_TYPE_ORACLE", NPC_TYPE_ORACLE, 0 },
    { "NPC_TYPE_TURRET", NPC_TYPE_TURRET, 0 },
    { "NPC_TYPE_SPIN_TURRET", NPC_TYPE_SPIN_TURRET, 0 },
    { "NPC_TYPE_FLY_ROCKET", NPC_TYPE_FLY_ROCKET, 0 },
    { "NPC_TYPE_FLY_SHOOTER", NPC_TYPE_FLY_SHOOTER, 0 },
    { "NPC_TYPE_FLY_LOBBER", NPC_TYPE_FLY_LOBBER, 0 },
    { "NPC_TYPE_SHOOTER", NPC_TYPE_SHOOTER, 0 },
    { "NPC_TYPE_VIOLET_GUN", NPC_TYPE_VIOLET_GUN, 0 },
    { "NPC_TYPE_SECURITY_BIRD", NPC_TYPE_SECURITY_BIRD, 0 },
    { "NPC_TYPE_STREAMER", NPC_TYPE_FIRE_STREAMER, 0 },
    { "NPC_TYPE_WATER_STREAMER", NPC_TYPE_WATER_STREAMER, 0 },
    { "NPC_TYPE_CAR", NPC_TYPE_CAR, 0 },
    { "NPC_TYPE_FRIENDLY", NPC_TYPE_FRIENDLY, 0 },
    { "NPC_TYPE_TANK", NPC_TYPE_TANK, 0 },
    { "NPC_TYPE_MELEE_SHIELDED", NPC_TYPE_MELEE_SHIELDED, 0 },
    { "NPC_TYPE_LOBBER", NPC_TYPE_LOBBER, 0 },
    { "NPC_TYPE_VELOCIPOD", NPC_TYPE_VELOCIPOD, 0 },
    { "NPC_TYPE_VELOCIPOD_DASH", NPC_TYPE_VELOCIPOD_DASH, 0 },
    { "NPC_TYPE_VIPER", NPC_TYPE_VIPER, 0 },
    { "NPC_TYPE_MISSLE", NPC_TYPE_MISSILE, 0 },
    { "NPC_TYPE_HELIBOT", NPC_TYPE_HELIBOT, 0 },
    { "NPC_TYPE_BOT_LOB_WATER", NPC_TYPE_BOT_LOB_WATER, 0 },
    { "NPC_TYPE_BOT_LEAP", NPC_TYPE_BOT_LEAP, 0 },
    { "NPC_TYPE_BOSS_OMNIDROID", NPC_TYPE_BOSS_OMNIDROID, 0 },
    { "NPC_TYPE_BOSS_OMNIDROID10", NPC_TYPE_BOSS_OMNIDROID10, 0 },
    { "NPC_TYPE_BOSS_BOMB_CHOPPER", NPC_TYPE_BOSS_BOMB_CHOPPER, 0 },
    { "NPC_TYPE_MONOPOD", NPC_TYPE_MONOPOD, 0 },
    { "NPC_TYPE_INCREDIBALL", NPC_TYPE_INCREDIBALL, 0 },
#if IN_JUL19
    { "NPC_TYPE_ELASTIGIRL", NPC_TYPE_ELASTIGIRL, 0 },
#endif
    { "NPC_TYPE_FROZONE", NPC_TYPE_FROZONE, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_DISGUISED", PLAYER_TYPE_MR_INCREDIBLE_DISGUISED, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE", PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_YOUNG", PLAYER_TYPE_MR_INCREDIBLE_YOUNG, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED", PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED, 0 },
    { "PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT", PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT, 0 },
    { "PLAYER_TYPE_ELASTI_GIRL_YOUNG", PLAYER_TYPE_ELASTI_GIRL_YOUNG, 0 },
    { "PLAYER_TYPE_ELASTI_GIRL_OLD", PLAYER_TYPE_ELASTI_GIRL_OLD, 0 },
    { "PLAYER_TYPE_DASH_REGULAR", PLAYER_TYPE_DASH_REGULAR, 0 },
    { "PLAYER_TYPE_DASH_COSTUMED", PLAYER_TYPE_DASH_COSTUMED, 0 },
    { "PLAYER_TYPE_INCREDI_BALL", PLAYER_TYPE_INCREDI_BALL, 0 },
    { "PLAYER_TYPE_VIOLET", PLAYER_TYPE_VIOLET, 0 }
#endif
};

en_npctyp GetBrainID(U32 brainNameHash, U32 assetid)
{
    static bool initialized = false;
    if (!initialized) {
        initialized = true;
        for (S32 i = 0; i < (S32)ARRAY_LENGTH(g_brainTable); i++)
            g_brainTable[i].id = xStrHash(g_brainTable[i].name);
    }

    for (S32 i = 0; i < (S32)ARRAY_LENGTH(g_brainTable); i++) {
        if (brainNameHash == g_brainTable[i].id) {
            return g_brainTable[i].type;
        }
    }

#if ROTU
    return NPC_TYPE_UNKNOWN;
#else
    return NPC_TYPE_COMMON;
#endif
}

DECOMP_FORCEACTIVE("<unknown>")
#endif
#line 372

#if DEBUG || RELEASE
const char* GetBrainName(eBrainType brainType)
{
    for (S32 i = 0; i < (S32)ARRAY_LENGTH(g_brainTable); i++) {
        if (brainType == g_brainTable[i].type) {
            return g_brainTable[i].name;
        }
    }
    char buff[5];
    memcpy(buff, &brainType, 4);
    buff[4] = '\0';
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 292 : 291, 0, "Can't find brain for npc type %s!", buff);
    return "ERROR";
}
#endif

void zAssetStartup()
{
    xSTStartup(assetTypeHandlers);
#if !ROTU
    ATBL_Init();
#endif
}
void zAssetShutdown()
{
    xSTShutdown();
}

#if DEBUG || RELEASE
U32 gModelReadAssetIDDebug;
#endif

static void DBG_ModelIntegrityCheck(); // UNUSED

static void* Model_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 410 : 409, indata != NULL, "Asset 0x%08X (%s) is missing it's data. Did you pack it right?", assetid, xSTAssetNameOrID(assetid));
    if (!indata) {
        return NULL;
    }

#if DEBUG || RELEASE
    gModelReadAssetIDDebug = assetid;
#endif

#if CRASH_SUPPORT
    // a clump from RenderWare 3.0 to 3.4, rewritten for this one (zRwClump)
    U32 convertedSize;
    void* converted = zRwCompat_ConvertClump(indata, insize, assetid, &convertedSize);
    RpAtomic* model = iModelFileNew(converted ? converted : indata, converted ? convertedSize : insize);
    zRwCompat_Free(converted);
#else
#line 418
    RpAtomic* model = iModelFileNew(indata, insize);
#endif
#line 419
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 425 : 424, model != NULL, "Unable to find asset 0x%08X (%s)", assetid, xSceneID2Name(xglobals->sceneCur, assetid));
    *outsize = sizeof(RpAtomic);

#if !IN_JUL19
    iAsyncLockRW();
#endif
    RpClump* pClump = RpAtomicGetClump(model);
    RwFrame* pRootFrame = RpClumpGetFrame(pClump);
    RwFrameSetIdentity(pRootFrame);
#if !IN_JUL19
    iAsyncUnlockRW();
#endif

    return model;
}

#if ALLGAMES_SUPPORT
// The Incredibles' curve asset: its points follow it (from The Incredibles' zAssetTypes.cpp)
static void* Curve_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    xCurveAsset* curve_asset = (xCurveAsset*)indata;
    *outsize = insize;
    curve_asset->points = (F32*)(curve_asset + 1);
    return curve_asset;
}
#endif
#line 434

#if !RAT && !ROTU
static void* Curve_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    xCurveAsset* curve_asset = (xCurveAsset*)indata;
    *outsize = insize;
    curve_asset->points = (F32*)(curve_asset + 1);
    return curve_asset;
}
#endif

#if RAT || ROTU
void* Spline_Read(void*, U32, void* indata, U32 insize, U32* outsize)
#else
void* x::Spline_Read(void*, U32, void* indata, U32 insize, U32* outsize)
#endif
{
    xNurbs* nurbs = (xNurbs*)indata;
    *outsize = insize;
    nurbs->control = (xVec3*)(nurbs + 1);
    nurbs->knot = (F32*)(nurbs->control + nurbs->controlMaxIndex + 1);
    return nurbs;
}

template <int align>
inline void advance_to_type_size(void*& packed_mem_addr)
{
    packed_mem_addr = (void*)(((U32)packed_mem_addr + align - 1) & ~(align - 1));
}

template <class T, int align>
inline T* get_next_packed_mem(void*& packed_mem_addr, S32 array_len)
{
    if (array_len == 0) {
        return NULL;
    }

    advance_to_type_size<align>(packed_mem_addr);
    T* ret = (T*)packed_mem_addr;
    packed_mem_addr = ret + array_len;
    return ret;
}

#if RAT || ROTU
static void* Navigation_Mesh_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    xNavigationMeshAsset* meshAsset = get_next_packed_mem<xNavigationMeshAsset, 4>(indata, 1);
    xASSERT_L(RT_FIRST_PLAYABLE ? 504 : 503, meshAsset->numSubMeshes > 0);

    meshAsset->subMeshes = get_next_packed_mem<xNavigationMeshAssetSubMesh, 4>(indata,
                                                                               meshAsset->numSubMeshes);

    for (S32 m = 0; m < meshAsset->numSubMeshes; m++) {
        xNavigationMeshAssetSubMesh* sub_mesh = &meshAsset->subMeshes[m];
        S32 portal_lookup_size = (xsqr(sub_mesh->numTriangles) + 3) >> 2;
        sub_mesh->portalLookup = get_next_packed_mem<U8, 1>(indata, portal_lookup_size);
        sub_mesh->portal = get_next_packed_mem<U8, 1>(indata, sub_mesh->numTriangles * 3);
        sub_mesh->edgeShift = get_next_packed_mem<F32, 4>(indata, sub_mesh->numTriangles * 3);
        sub_mesh->exits = get_next_packed_mem<xNavigationMeshAssetSubMesh::Exit, 4>(indata,
                                                                                    sub_mesh->numExits);
        sub_mesh->vertices = get_next_packed_mem<xVec3, 4>(indata, sub_mesh->numVertices);
        sub_mesh->triangles = get_next_packed_mem<xNavigationMeshAssetSubMesh::Triangle, 4>(indata,
                                                                                            sub_mesh->numTriangles);
        sub_mesh->objects = get_next_packed_mem<U32, 4>(indata, sub_mesh->numObjects);
        sub_mesh->levelTwoRouteExits = get_next_packed_mem<U8, 1>(indata, meshAsset->numSubMeshes);
    }

    meshAsset->Init();
    *outsize = insize;
    return meshAsset;
}
#else
static void* Navigation_Mesh_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    xAsset::navigation_mesh* mesh_asset = get_next_packed_mem<xAsset::navigation_mesh, 4>(indata, 1);

    mesh_asset->sub_meshes = get_next_packed_mem<xAsset::navigation_mesh::sub_mesh, 4>(indata, mesh_asset->num_sub_meshes);

    for (S32 m = 0; m < mesh_asset->num_sub_meshes; m++) {
        xAsset::navigation_mesh::sub_mesh* sub_mesh = &mesh_asset->sub_meshes[m];
        S32 portal_lookup_size = (xsqr(sub_mesh->num_triangles) + 3) >> 2;
        sub_mesh->portal_lookup = get_next_packed_mem<U8, 1>(indata, portal_lookup_size);
        sub_mesh->portal = get_next_packed_mem<U8, 1>(indata, sub_mesh->num_triangles * 3);
        sub_mesh->edge_shift = get_next_packed_mem<F32, 4>(indata, sub_mesh->num_triangles * 3);
        sub_mesh->exits = get_next_packed_mem<xAsset::navigation_mesh::sub_mesh::exit, 4>(indata, sub_mesh->num_exits);
        sub_mesh->vertices = get_next_packed_mem<xVec3, 4>(indata, sub_mesh->num_vertices);
        sub_mesh->triangles = get_next_packed_mem<xAsset::navigation_mesh::sub_mesh::triangle, 4>(indata, sub_mesh->num_triangles);
        sub_mesh->objects = get_next_packed_mem<U32, 4>(indata, sub_mesh->num_objects);
        sub_mesh->level_two_route_exits = get_next_packed_mem<U8, 1>(indata, mesh_asset->num_sub_meshes);
    }

    zNPC::navigation_mesh* mesh = new (xMEMALLOC(sizeof(zNPC::navigation_mesh), 0, eMemMgrTag_NavigationMesh, 0)) zNPC::navigation_mesh(mesh_asset);
    *outsize += sizeof(zNPC::navigation_mesh);
    return mesh;
}

static void* Dash_Track_Read(void*, U32, void* indata, U32 insize, U32* outsize)
{
    zDash::track_asset* asset = (zDash::track_asset*)indata;
    *outsize = insize;

    asset->vertex = (xVec3*)(asset + 1);
    asset->vertex = (xVec3*)(((U32)asset->vertex + 3) & ~3);
    asset->triangle_list = (zDash::track_asset::triangle*)(asset->vertex + asset->num_vertices);
    asset->triangle_list = (zDash::track_asset::triangle*)(((U32)asset->triangle_list + 3) & ~3);
    asset->portal = (U16*)(asset->triangle_list + asset->num_triangles);
    asset->portal = (U16*)(((U32)asset->portal + 3) & ~3);

    zDash::track* new_track = new (xMEMALLOC(sizeof(zDash::track), 0, eMemMgrTag_Player, 0)) zDash::track(asset);
    xBaseInit(new_track, asset);
    *outsize += sizeof(zDash::track);
    zDash::track_system::add_track(new_track);
    return asset;
}
#endif

void* zAsset::spline_path::init(void*, U32, void* indata, U32 insize, U32* outsize)
{
    *outsize = insize;
    spline_path* path = (spline_path*)indata;
    path->spline = (xNurbs*)xSTFindAsset(path->spline_id);
    path->used = 0;

    U32* forward_ids = (U32*)(path + 1);
    U32* backward_ids = forward_ids + path->forwards_count;
    path->forward_paths = (spline_path**)(path + 1);
    path->backward_paths = path->forward_paths + path->forwards_count;

    for (S32 i = 0; i < path->forwards_count; i++) {
        path->forward_paths[i] = (spline_path*)xSTFindAsset(forward_ids[i]);
    }

    for (S32 i = 0; i < path->backwards_count; i++) {
        path->backward_paths[i] = (spline_path*)xSTFindAsset(backward_ids[i]);
    }

    return path;
}

static void Model_Unload(void* userdata, U32)
{
    if (userdata)
        iModelUnload((RpAtomic*)userdata);
}

static void* BSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    printf("BSP_Read BEGIN\n");

    RwStream* stream;
    RwMemory rwmem = { 0 };

    xASSERT_L(RT_FIRST_PLAYABLE ? 660 : 659, indata);

    rwmem.start = (RwUInt8*)indata;
    rwmem.length = insize;

    stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &rwmem);
    if (!stream) {
        printf("BSP_Read RwStreamOpen failed\n");
    }
    xASSERT_L(RT_FIRST_PLAYABLE ? 670 : 669, stream);

    if (!RwStreamFindChunk(stream, rwID_WORLD, NULL, NULL)) {
        printf("BSP_Read RwStreamFindChunk failed\n");
        RwChunkHeaderInfo chunkHeaderInfo;
        RwStreamReadChunkHeaderInfo(stream, &chunkHeaderInfo);
        iprintf("chunkHeaderInfo version= 0x%x  ( > 0x%x?)\n", chunkHeaderInfo.version, rwLIBRARYCURRENTVERSION);
        xFAIL_L(RT_FIRST_PLAYABLE ? 681 : 680);
        *outsize = 0;
        return NULL;
    }

    RpWorld* bsp = RpWorldStreamRead(stream);
    if (!bsp) {
        printf("BSP_Read RpWorldStreamRead failed\n");
    }
    xASSERT_L(RT_FIRST_PLAYABLE ? 693 : 692, bsp);

    xOutInfo("BSP", "BSP_Read(BSP AID:0x%08X):%s\n", assetid, bsp ? "Ok" : "BAD!");

    RwStreamClose(stream, NULL);
    *outsize = sizeof(RpWorld*);

    printf("BSP_Read END %d\n", *outsize);
    return bsp;
}

static void BSP_Unload(void* userdata, U32)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 727 : 726, userdata);
    xASSERT_L(RT_FIRST_PLAYABLE ? 728 : 727, globals.sceneCur);
    xEnvFree(globals.sceneCur->env);
}

static xJSPHeader sDummyEmptyJSP;
static xJSPHeader* sTempJSP;

static bool isRealJSP(void* addr); // UNUSED

static void* JSP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    xJSPHeader* retjsp = &sDummyEmptyJSP;
    *outsize = sizeof(xJSPHeader);

#if CRASH_SUPPORT
    // a clump from RenderWare 3.0 to 3.4, rewritten for this one (zRwClump)
    U32 convertedSize;
    S32 keepConverted;
    void* converted = zRwCompat_ConvertJSP(indata, insize, assetid, &convertedSize, &keepConverted);
    if (converted) {
        indata = converted;
        insize = convertedSize;
    }
#endif

#line 639
    xJSP_MultiStreamRead(indata, insize, &sTempJSP, assetid);
#if CRASH_SUPPORT
    if (converted) {
        if (keepConverted && sTempJSP) // the JSP points into it: freed with the JSP
            zRwCompat_KeepForJSP(sTempJSP, converted);
        else
            zRwCompat_Free(converted);
    }
#endif
#line 640
    if (sTempJSP->jspNodeList) {
        retjsp = sTempJSP;
        sTempJSP = NULL;
        *outsize = sizeof(xJSPHeader*);
    }

    return retjsp;
}

static void JSP_Unload(void* userdata, U32)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 804 : 803, userdata);
    xASSERT_L(RT_FIRST_PLAYABLE ? 805 : 804, globals.sceneCur);
    if (userdata != &sDummyEmptyJSP) {
        xJSP_Destroy((xJSPHeader*)userdata);
#if CRASH_SUPPORT
        zRwCompat_FreeForJSP(userdata);
#endif
    }
}

#line 657
static RwTexture* TexCB(RwTexture* texture, void* data)
{
    RwTexture** texFound = (RwTexture**)data;
    if (!*texFound) {
        *texFound = texture;
    }
    return texture;
}

void* RWTX_Read(void* context, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    RwTexDictionary* txd;
    RwMemory rwmem;
    RwStream* stream;
    RwTexture* tex = NULL;

#if CRASH_SUPPORT
    // a texture dictionary from RenderWare 3.0 to 3.4, restamped for this one (zRwClump)
    {
        U32 convertedSize;
        void* converted = zRwCompat_ConvertTXD(indata, insize, assetid, &convertedSize);
        if (converted) {
            void* result = RWTX_Read(context, assetid, converted, convertedSize, outsize);
            if (!result) {
                zRwCompat_ReportTXD(converted, convertedSize, assetid);
                *outsize = insize;
            }
            zRwCompat_Free(converted);
            return result;
        }
    }
#endif
#line 672

#if !IN_JUL19
    iAsyncLockRWSentry rw_sentry;
#endif

    if (insize) {
        rwmem.start = (RwUInt8*)indata;
        rwmem.length = insize;
        stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &rwmem);
        if (!stream) {
            iDebugBreak();
            goto failed;
        }

        if (!RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
            RwError error;
            RwErrorGet(&error);
            RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL);
            RwStreamClose(stream, NULL);
            iDebugBreak();
            goto failed;
        }

        txd = RwTexDictionaryStreamRead(stream);
        RwStreamClose(stream, NULL);
        if (!txd) {
            iDebugBreak();
            goto failed;
        }

        RwTexDictionaryForAllTextures(txd, TexCB, &tex);
        if (!tex) {
            RwTexDictionaryDestroy(txd);
            iDebugBreak();
            goto failed;
        }

        RwTexDictionaryRemoveTexture(tex);
        RwTexDictionaryDestroy(txd);
        RwTextureAddRef(tex);
        RwTextureSetFilterMode(tex, rwFILTERLINEARMIPLINEAR);
        *outsize = sizeof(RwTexture);
        return tex;
    }
failed:
    *outsize = insize;
    return NULL;
}

void TextureRW3_Unload(void* userdata, U32)
{
    RwTexture* tex = (RwTexture*)userdata;
    if (tex) {
        tex->refCount = 1;
        RwTextureDestroy(tex);
    }
}

#if RAT
AnimTableList animTable[] = {
    { "Springboard", zSpringboard::CreateAnimTable, 0 },
    { "zLaunch_AnimTable", zLaunch::CreateAnimTable, 0 }
};
#elif INCREDIBLES
AnimTableList animTable[] = {
    { "zTurret_AnimTable", zTurret::create_anim_table, 0 },
    { "zLaunch_AnimTable", zLaunch_CreateAnimTable, 0 }
};
#endif

static AnimTableConstructor tableFuncList[] = { NULL };

#if !ROTU
static void ATBL_Init()
{
    for (S32 i = 0; i < (S32)ARRAY_LENGTH(animTable); i++) {
        animTable[i].id = xStrHash(animTable[i].name);
    }
}
#endif

static U32 dummyEffectCB(U32, xAnimActiveEffect*, xAnimSingle*, void*)
{
    return 0;
}
static U32 soundEffectCB(U32 cbenum, xAnimActiveEffect* acteffect, xAnimSingle*, void* object)
{
    U32 sndhandle = 0;
    xEnt* ent_tmp = NULL;

    xASSERT_L(RT_FIRST_PLAYABLE ? 988 : 987, acteffect);
    xASSERT_L(RT_FIRST_PLAYABLE ? 989 : 988, acteffect->Effect);

    if (cbenum == AnimEffectCB_Start) {
        if (xrand_RandomChoice(100) < acteffect->Effect->Probability) {
            zAnimFxSoundGroup* snd = (zAnimFxSoundGroup*)(acteffect->Effect + 1);
            ent_tmp = (xEnt*)object;
            if (ent_tmp && ent_tmp->baseType == eBaseTypeNPC) {
#if RAT || ROTU
                zNPC::zNPCBaseIN2* npc = (zNPC::zNPCBaseIN2*)ent_tmp;
#else
                zNPC::base* npc = (zNPC::base*)ent_tmp;
#endif
                sndhandle = npc->play_sound(snd);
            } else {
                xEnt* EntObject = (xEnt*)object;
#if RAT || ROTU
                sndhandle = xSndMgrPlay(xSndMgrGetSoundGroup(snd->ID), xSnd_FOLLOW, NULL, NULL, EntObject);
#else
                sndhandle = xSndMgrPlay(xSndMgrGetSoundGroup(snd->ID), 0, NULL, NULL, EntObject);
#endif
            }
        }
    }
    if (cbenum == AnimEffectCB_End) {
        xSndMgrStop(acteffect->SndHandle);
    }

    return sndhandle;
}

static xAnimEffectCallback effectFuncList[] = { dummyEffectCB, soundEffectCB, soundEffectCB };

static void* FindAssetCB(U32 ID, char*)
{
    U32 size;
    return xSTFindAsset(ID, &size);
}
#define MAX_ANIMATION_IDS 256 // GUESSED NAME
static void* ATBL_Read(void*, U32 assetid, void* indata, U32, U32* outsize)
{
    U32 i, j, debugNum = 0;
    U32 tmpsize;
    xAnimTable* table;
    xAnimState* astate;

    U8* zaBytes = (U8*)indata;
    xAnimAssetTable* zaTbl = (xAnimAssetTable*)indata;
    void** zaRaw = (void**)(zaTbl + 1);
    xAnimAssetFile* zaFile = (xAnimAssetFile*)(zaRaw + zaTbl->NumRaw);
    xAnimAssetState* zaState = (xAnimAssetState*)(zaFile + zaTbl->NumFiles);

    U32 raw_animation_ids[MAX_ANIMATION_IDS];
    U32 file_used_animation[MAX_ANIMATION_IDS];
    U32 num_used_file_used_animations = 0;
    S32 file_first_index[MAX_ANIMATION_IDS];
    for (i = 0; i < zaTbl->NumRaw; i++) {
#if DEBUG || RELEASE
        if (i < MAX_ANIMATION_IDS) {
            raw_animation_ids[i] = (U32)zaRaw[i];
        }
#endif
        zaRaw[i] = xSTFindAsset((U32)zaRaw[i], &tmpsize);
    }

    for (i = 0; i < zaTbl->NumRaw; i++) {
        if (!zaRaw[i]) {
            xOutWarn("ANIM", "Animation file not found on animtable id 0x%x\n", assetid);
            for (j = 0; j < zaTbl->NumRaw; j++) {
                if (zaRaw[j]) {
                    zaRaw[i] = zaRaw[j];
                    break;
                }
            }
            xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1080 : 1079, j != zaTbl->NumRaw, "There are no valid animations in this file");
        }
    }

    for (i = 0; i < zaTbl->NumRaw; i++) {
        if (*(U32*)zaRaw[i] == IDTAG('Q','S','P','M')) {
            xMorphSeqSetup(zaRaw[i], FindAssetCB);
        }
    }

    for (i = 0; i < zaTbl->NumFiles; i++) {
        zaFile[i].RawData = (void**)(zaBytes + (U32)zaFile[i].RawData);
        S32 k;
        S32 num_raw_data = zaFile[i].NumAnims[0] * zaFile[i].NumAnims[1];
#if DEBUG || RELEASE
        if (num_raw_data + num_used_file_used_animations < MAX_ANIMATION_IDS) {
            file_first_index[i] = num_used_file_used_animations;
            num_used_file_used_animations += num_raw_data;
        } else {
            file_first_index[i] = -1;
        }
#endif
        for (k = 0; k < num_raw_data; k++) {
#if DEBUG || RELEASE
            if (file_first_index[i] != -1) {
                file_used_animation[file_first_index[i] + k] = (U32)zaFile[i].RawData[k];
            }
#endif
            zaFile[i].RawData[k] = zaRaw[(U32)zaFile[i].RawData[k]];
        }
    }

    xAnimFile** fList = (xAnimFile**)zaFile;
    for (i = 0; i < zaTbl->NumFiles; i++) {
        const char* animation_name = "";
#if DEBUG || RELEASE
        U32 animation_name_id = 0;
        if (file_first_index[i] != -1 && file_used_animation[file_first_index[i]] < MAX_ANIMATION_IDS) {
            animation_name_id = raw_animation_ids[file_used_animation[file_first_index[i]]];
        }
#endif

        fList[i] = xAnimFileNewBilinear(zaFile[i].RawData, animation_name,
#if DEBUG || RELEASE
                                        animation_name_id,
#else
                                        0,
#endif
                                        zaFile[i].FileFlags, NULL, zaFile[i].NumAnims[0], zaFile[i].NumAnims[1]);
        if (zaFile[i].TimeOffset >= 0.0f) {
            xAnimFileSetTime(fList[i], zaFile[i].Duration, zaFile[i].TimeOffset);
        }

        xASSERT_L(RT_FIRST_PLAYABLE ? 1146 : 1145, zaFile[i].Physics < 0);
        xASSERT_L(RT_FIRST_PLAYABLE ? 1147 : 1146, zaFile[i].StartPose < 0);
    }

    AnimTableConstructor constructor = NULL;
    if (zaTbl->ConstructFunc < ARRAY_LENGTH(tableFuncList)) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 1156 : 1155, "Using old-style function list in Incredibles!");
        constructor = tableFuncList[zaTbl->ConstructFunc];
    }
#if !ROTU
    else {
        for (S32 i = 0; i < (S32)ARRAY_LENGTH(animTable); i++) {
            if (zaTbl->ConstructFunc == animTable[i].id) {
                constructor = animTable[i].constructor;
                break;
            }
        }
    }
#endif

    gxAnimUseGrowAlloc = 1;
    if (!constructor) {
#if RAT
        eBrainType brainType = GetBrainType(zaTbl->ConstructFunc, assetid);
#elif ROTU
        en_npctyp brainType = GetBrainID(zaTbl->ConstructFunc, assetid);
#else
        S32 brainType = GetBrainID(zaTbl->ConstructFunc, assetid);
#endif
        xASSERT_DESIGN_L(RT_FIRST_PLAYABLE ? 1188 : 1187, brainType != NPC_TYPE_UNKNOWN,
                         "ATBL %s has no associated brain!", xSceneID2Name(xglobals->sceneCur, assetid));

#if RAT
        zBehaviorManager* npc_manager = NULL;
#endif
        static zPlayer* player = NULL;

        switch (brainType) {
#if RAT
        case eBrainType_Player_Remy:
        {
            zPlayer* newPlayer = xMEMNEW(eMemMgrTag_Player) zRemyPlayer;
            CURPLAYERS.PushBack(newPlayer);
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = CURPLAYERS.size() - 1;
            break;
        }
        case eBrainType_Player_HumanVehicle:
        {
            zPlayer* newPlayer = xMEMNEW(eMemMgrTag_Player) zHumanVehiclePlayer;
            CURPLAYERS.PushBack(newPlayer);
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = CURPLAYERS.size() - 1;
            break;
        }
        case eBrainType_Player_Ratball:
        {
            zPlayer* newPlayer = xMEMNEW(eMemMgrTag_Player) zRatBallPlayer;
            CURPLAYERS.PushBack(newPlayer);
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = CURPLAYERS.size() - 1;
            break;
        }
        case eBrainType_Player_MG2_RatOnball:
        {
            zPlayer* newPlayer = xMEMNEW(eMemMgrTag_Player) zMiniGameRatOnBallPlayer;
            CURPLAYERS.PushBack(newPlayer);
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = CURPLAYERS.size() - 1;
            break;
        }
        case eBrainType_Player_MG3_Pufferoids:
        {
            zPlayer* newPlayer = xMEMNEW(eMemMgrTag_Player) zMiniGamePufferoidsPlayer;
            CURPLAYERS.PushBack(newPlayer);
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = CURPLAYERS.size() - 1;
            break;
        }
        case eBrainType_Player_MG4_GrapeStomper:
        {
            zPlayer* newPlayer = xMEMNEW(eMemMgrTag_Player) zMiniGameGrapeStomperPlayer;
            CURPLAYERS.PushBack(newPlayer);
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = CURPLAYERS.size() - 1;
            break;
        }
        case eBrainType_Player_MG6_AvoidTheStuff:
        {
            zPlayer* newPlayer = xMEMNEW(eMemMgrTag_Player) zMiniGameAvoidTheStuffPlayer;
            CURPLAYERS.PushBack(newPlayer);
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = CURPLAYERS.size() - 1;
            break;
        }
#elif ROTU
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
        {
            zPlayer* newPlayer = CURPLAYERS.GetMrI();
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = 0;
            break;
        }
        case PLAYER_TYPE_FROZONE:
        {
            zPlayer* newPlayer = CURPLAYERS.GetFrozone();
            newPlayer->brain_id = brainType;
            table = newPlayer->CreateAnimTable();
            newPlayer->index = 1;
            break;
        }
#else
        case PLAYER_TYPE_MR_INCREDIBLE_YOUNG:
        case PLAYER_TYPE_MR_INCREDIBLE_DISGUISED:
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE:
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED:
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
            ZPLAYER = xMEMNEW(eMemMgrTag_Player) zMrIncrediblePlayer;
            table = ZPLAYER->CreateAnimTable();
            ZPLAYER->brain_id = brainType;
            break;
        case PLAYER_TYPE_ELASTI_GIRL_YOUNG:
        case PLAYER_TYPE_ELASTI_GIRL_OLD:
            ZPLAYER = xMEMNEW(eMemMgrTag_Player) zElastiGirlPlayer;
            table = ZPLAYER->CreateAnimTable();
            ZPLAYER->brain_id = brainType;
            break;
        case PLAYER_TYPE_DASH_REGULAR:
        case PLAYER_TYPE_DASH_COSTUMED:
            ZPLAYER = xMEMNEW(eMemMgrTag_Player) zDash::dash;
            table = create_anim_table((zDash::player*)ZPLAYER, eBaseTypePlayer);
            ZPLAYER->brain_id = brainType;
            break;
        case PLAYER_TYPE_INCREDI_BALL:
            if (!ZPLAYER) {
                ZPLAYER = xMEMNEW(eMemMgrTag_Player) zIncrediBall::incrediball;
            }
            table = create_anim_table((zIncrediBall::player*)ZPLAYER, eBaseTypePlayer);
            ZPLAYER->brain_id = brainType;
            break;
        case PLAYER_TYPE_VIOLET:
            ZPLAYER = xMEMNEW(eMemMgrTag_Player) zVioletPlayer;
            table = ZPLAYER->CreateAnimTable();
            ZPLAYER->brain_id = brainType;
            break;
#endif
        default:
#if RAT
#if ALLGAMES_SUPPORT
            if (zAllGames_IsForeignBrain(brainType)) {
                // another game's brain: its player, or its NPC's table (zAllGames)
                zPlayer* foreignPlayer = zAllGames_IsPlayerBrain(brainType) ? zAllGames_CreatePlayer(brainType) : NULL;
                table = foreignPlayer ? zAllGames_CreatePlayerAnimTable(foreignPlayer) : zAllGames_CreateAnimTable(brainType);
                break;
            }
#endif
#line 1045
            table = zNPCManagerCreateAnimTable(brainType);
#elif ROTU
            table = zNPCMgrSelf()->CreateAnimTable(brainType);
#else
        {
            zNPCMgr* npcmgr = zNPCMgrSelf();
            npcmgr->FirstAllocMode(TRUE);
            zNPC::common* npc = (zNPC::common*)npcmgr->EarlyNPCInst(brainType);
            npcmgr->FirstAllocMode(FALSE);
            if (npc) {
                table = create_anim_table(npc, eBaseTypeNPC);
            } else {
                return NULL;
            }
        }
#endif
#line 1061
        }
    } else {
        table = Anim_ATBL_getTable(constructor);
    }

#if RAT || ROTU
    for (i = 0; table && i < zaTbl->NumStates; i++) {
#else
    for (i = 0; i < zaTbl->NumStates; i++) {
#endif
        astate = xAnimTableAddFileID(table, fList[zaState[i].FileIndex], zaState[i].StateID,
                                     zaState[i].SubStateID, zaState[i].SubStateCount);
        if (!astate) {
#if INCREDIBLES || DEBUG || RELEASE
#if RAT || ROTU || DEBUG || RELEASE
            const char* assetName = xSTAssetName(assetid);
            xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1343 : 1342, false,
                          "The anim table '%s' has a state with ID 0x%08x (file index %i) that is unused. This is a waste in MASTER and can potentially cause problems in DEBUG and RELEASE. Please remove it. Thanks!", assetName ? assetName : "<unknown>", zaState[i].StateID, zaState[i].FileIndex);
#endif
            xAnimTransition* atran;
            char* tmpstr = (char*)xMEMALLOC_L(8, 0, eMemMgrTag_Anim, 0, 1344);
            xOutWarn("ANIM", "Unknown anim state - AnimTable '%s' StateID: 0x%08X (Idx: %d)\n",
                     (table && table->Name) ? table->Name : "<name not available>", zaState[i].StateID, zaState[i].FileIndex);
            xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1351 : 1350, debugNum < 100,
                          "Increase the size of the memory allocation for this string");
            sprintf(tmpstr, "Debug%02d", debugNum++);
            astate = xAnimTableNewState(table, tmpstr, AnimState_EndTransition, 0x80000000, 1.0f,
                                        NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
            atran = xAnimTableNewTransition(table, tmpstr, NULL, NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.2f);
            atran->Dest = table->StateList;
            xAnimTableAddFileID(table, fList[zaState[i].FileIndex], astate->ID, 0, 0);
#else
            continue;
#endif
        }

        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1378 : 1377, astate,
                      "You have something in the ini file that doesn't have a state defined for it");
        astate->Speed = zaState[i].Speed;
    }

#if RAT || ROTU
    if (table) {
#endif
        xAnimFile* foundFile = NULL;
        astate = table->StateList;
        while (astate) {
            if (!foundFile && astate->Data)
                foundFile = astate->Data;
            astate = astate->Next;
        }

        astate = table->StateList;
        while (astate) {
            if (!astate->Data) {
                astate->Data = foundFile;
                astate->UserFlags |= 0x40000000;
            }
            astate = astate->Next;
        }
#if RAT || ROTU
    }

    astate = table ? table->StateList : NULL;
#else
    astate = table->StateList;
#endif
    while (astate) {
        if (astate->MultiFile) {
            xAnimState* endState = NULL;
            xAnimFile* endPose = NULL;
            if (astate->Default) {
                endState = astate->Default->T->Dest;
            }
            for (U32 i = 0; i < astate->MultiFile->Count; i++) {
                endPose = NULL;
                xAnimFile* file = astate->MultiFile->Files[i].File;
                if (endState) {
                    if (endState->MultiFile) {
                        for (U32 j = 0; j < endState->MultiFile->Count; j++) {
                            if (astate->MultiFile->Files[i].ID == endState->MultiFile->Files[j].ID) {
                                endPose = endState->MultiFile->Files[j].File;
                                break;
                            }
                        }
                    } else {
                        endPose = endState->Data;
                    }
                }
                if (file->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw)) {
                    xAnimCalcPhysicsData(file, endPose);
                }
            }
        } else if (astate->Data->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw)) {
            xAnimFile* endPose = NULL;
            if (astate->Default) {
                endPose = astate->Default->T->Dest->Data;
            }
            xAnimCalcPhysicsData(astate->Data, endPose);
        }

        astate = astate->Next;
    }

    for (i = 0; i < zaTbl->NumStates; i++) {
        if (!zaState[i].EffectCount)
            continue;
        xAnimState* state = xAnimTableGetStateID(table, zaState[i].StateID);
        xAnimAssetEffect* zaEffect = (xAnimAssetEffect*)(zaBytes + zaState[i].EffectOffset);

        if (state)
            for (j = 0; j < zaState[i].EffectCount; j++) {
                xAnimEffect* effect = xAnimStateNewEffect(state, zaEffect->Flags,
                                                          zaEffect->Probability, zaEffect->StartTime, zaEffect->EndTime, effectFuncList[zaEffect->EffectType], zaEffect->UserDataSize);
                memcpy(effect + 1, zaEffect + 1, zaEffect->UserDataSize);
                zaEffect = (xAnimAssetEffect*)((U8*)zaEffect + zaEffect->UserDataSize + sizeof(xAnimAssetEffect));
            }
    }

    gxAnimUseGrowAlloc = 0;
    *outsize = sizeof(xAnimTable);
    return table;
}

static void Anim_Unload(void* userdata, U32)
{
    xVALIDATE_L(1508, userdata);
}

static void LightKit_Unload(void* userdata, U32)
{
    xLightKit* lkit = (xLightKit*)userdata;
    xLightKit_Destroy(lkit);
}

static xAnimTable* Anim_ATBL_getTable(AnimTableConstructor func)
{
    xAnimTable* table = NULL;
    table = func();
    xVALIDATE_L(1543, table);
    return table;
}

static void MovePoint_Unload(void* userdata, U32)
{
    xMovePointSplineDestroy((xMovePoint*)userdata);
}
