#ifndef ZNPCTYPES_H
#define ZNPCTYPES_H

#include "types.h"
#include "zBrainTypes.h"

struct xFactory;

enum en_npctyp
{
    NPC_TYPE_UNKNOWN,
#if RAT
    NPC_TYPE_THIEF,
    NPC_TYPE_CHEF,
#if ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): Rise of the Underminer's IN2 NPC types, after Ratatouille's
    NPC_TYPE_HUMANOID,
    NPC_TYPE_RAT,
    NPC_TYPE_CHICKEN,
    NPC_TYPE_DRILLER,
    NPC_TYPE_SHOOTER,
    NPC_TYPE_BOMBER,
    NPC_TYPE_ROBOTTANK,
    NPC_TYPE_ENFORCER,
    NPC_TYPE_SCIENTIST,
    NPC_TYPE_BOSSUNDERMINERDRILL,
    NPC_TYPE_BOSSUNDERMINERUM,
#endif
#elif ROTU
#line 16
    NPC_TYPE_HUMANOID,
    NPC_TYPE_RAT,
    NPC_TYPE_CHICKEN,
    NPC_TYPE_DRILLER,
    NPC_TYPE_SHOOTER,
    NPC_TYPE_BOMBER,
    NPC_TYPE_ROBOTTANK,
    NPC_TYPE_ENFORCER,
    NPC_TYPE_SCIENTIST,
    NPC_TYPE_BOSSUNDERMINERDRILL,
    NPC_TYPE_BOSSUNDERMINERUM,
#else
    NME_TYPE_UNKNOWN = NPC_TYPE_UNKNOWN,
    NPC_TYPE_BASIC,
    NPC_TYPE_COMMON,
    NPC_TYPE_MELEE,
    NPC_TYPE_MELEE_BOT,
    NPC_TYPE_MINE,
    NPC_TYPE_ORACLE,
    NPC_TYPE_TURRET,
    NPC_TYPE_SPIN_TURRET,
    NPC_TYPE_SHOOTER,
    NPC_TYPE_VIOLET_GUN,
    NPC_TYPE_SECURITY_BIRD,
    NPC_TYPE_FIRE_STREAMER,
    NPC_TYPE_WATER_STREAMER,
    NPC_TYPE_CAR,
    NPC_TYPE_FRIENDLY,
    NPC_TYPE_TANK,
    NPC_TYPE_MELEE_SHIELDED,
    NPC_TYPE_LOBBER,
    NPC_TYPE_FLY_ROCKET,
    NPC_TYPE_FLY_SHOOTER,
    NPC_TYPE_FLY_LOBBER,
    NPC_TYPE_VELOCIPOD,
    NPC_TYPE_VELOCIPOD_DASH,
    NPC_TYPE_MISSILE,
    NPC_TYPE_HELIBOT,
    NPC_TYPE_VIPER,
    NPC_TYPE_BOT_LOB_WATER,
    NPC_TYPE_BOT_LEAP,
    NPC_TYPE_MONOPOD,
    NPC_TYPE_INCREDIBALL,
    NPC_TYPE_FROZONE,
#if IN_JUL19
    NPC_TYPE_ELASTIGIRL,
#endif
    NPC_TYPE_BOSS_OMNIDROID,
    NPC_TYPE_BOSS_OMNIDROID10,
    NPC_TYPE_BOSS_BOMB_CHOPPER,
    PLAYER_TYPE_MR_INCREDIBLE_YOUNG,
    PLAYER_TYPE_MR_INCREDIBLE_DISGUISED,
    PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE,
    PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED,
    PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT,
    PLAYER_TYPE_ELASTI_GIRL_YOUNG,
    PLAYER_TYPE_ELASTI_GIRL_OLD,
    PLAYER_TYPE_DASH_REGULAR,
    PLAYER_TYPE_DASH_COSTUMED,
    PLAYER_TYPE_INCREDI_BALL,
    PLAYER_TYPE_VIOLET,
    NME_TYPE_COMMON,
    NME_TYPE_TIKI,
    NME_TYPE_TIKI_WOOD,
    NME_TYPE_TIKI_LOVEY,
    NME_TYPE_TIKI_QUIET,
    NME_TYPE_TIKI_THUNDER,
    NME_TYPE_TIKI_STONE,
    NME_TYPE_FIRST_SEE_TYPE,
    NME_TYPE_CRITTER = NME_TYPE_FIRST_SEE_TYPE,
    NME_TYPE_CRITBASIC,
    NME_TYPE_CRITJELLY,
    NME_TYPE_BUCKETJELLY,
    NME_TYPE_TURRET,
    NME_TYPE_TURBARREL_V1,
    NME_TYPE_TURBARREL_V2,
    NME_TYPE_TURBARREL_V3,
    NME_TYPE_TURSPIRAL,
    NME_TYPE_TURPOPUP,
    NME_TYPE_TURTURNER,
    NME_TYPE_TURTRACE,
    NME_TYPE_TURARTY,
    NME_TYPE_STANDARD,
    NME_TYPE_FOGGER_V1,
    NME_TYPE_FOGGER_V2,
    NME_TYPE_FOGGER_V3,
    NME_TYPE_SLAMMER_V1,
    NME_TYPE_SLAMMER_V2,
    NME_TYPE_SLAMMER_V3,
    NME_TYPE_FLINGER_V1,
    NME_TYPE_FLINGER_V2,
    NME_TYPE_FLINGER_V3,
    NME_TYPE_SPINNER_V1,
    NME_TYPE_SPINNER_V2,
    NME_TYPE_SPINNER_V3,
    NME_TYPE_POPPER_V1,
    NME_TYPE_POPPER_V2,
    NME_TYPE_POPPER_V3,
    NME_TYPE_ZAPPER_V1,
    NME_TYPE_ZAPPER_V2,
    NME_TYPE_ZAPPER_V3,
    NME_TYPE_MERVYN_V1,
    NME_TYPE_MERVYN_V2,
    NME_TYPE_MERVYN_V3,
    NME_TYPE_BUCKOTRON_V1,
    NME_TYPE_BUCKOTRON_V2,
    NME_TYPE_BUCKOTRON_V3,
    NME_TYPE_BUCKOTRON_V4,
    NME_TYPE_BUCKOTRON_V5,
    NME_TYPE_BUCKOTRON_V6,
    NME_TYPE_BUCKOTRON_V7,
    NME_TYPE_LAST_SEE_TYPE = NME_TYPE_BUCKOTRON_V7,
    NME_TYPE_FROGFISH,
    NME_TYPE_DENNIS_V1,
    NME_TYPE_DENNIS_V2,
    NME_TYPE_NEPTUNE,
    NME_TYPE_SBBAT,
    NME_TYPE_TONGUESPIN,
    NME_TYPE_MINDY,
    NME_TYPE_SPONGEBOB,
    NME_TYPE_PATRICK,
    NPC_TYPE_NOMORE,
#endif
#line 139
#if RAT || ROTU
    NPC_TYPE_COUNT,
#endif
#if ROTU
    PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT,
    PLAYER_TYPE_FROZONE,
#elif ALLGAMES_SUPPORT
    // Rise of the Underminer's players, as their brains (a zPlayer's brain_id)
    PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT = eBrainType_ROTU_Player_MrIncredibleOldFit,
    PLAYER_TYPE_FROZONE = eBrainType_ROTU_Player_Frozone,
#endif
#line 146
    NPC_TYPE_FORCE_INT = FORCEENUMSIZEINT
};

enum eNPCType
{
    eNPCType_None = -1,
    eNPCType_Unknown = -1,
    eNPCType_First = 0,
#if RAT
    eNPCType_SwarmMember = 0,
    eNPCType_Swarm_Owl,
    eNPCType_Swarm_Bug,
    eNPCType_Thief,
    eNPCType_Simpleton,
    eNPCType_Alarmer,
    eNPCType_Waiter,
    eNPCType_CMG_StirringPlayer,
    eNPCType_CMG_StirringRemy,
    eNPCType_CMG_LeftArm,
    eNPCType_CMG_RightArm,
    eNPCType_CMG_PourNSwirl,
    eNPCType_SpringBoard,
    eNPCType_ContextSensitive,
    eNPCType_AnimViewer,
    eNPCType_InstaKill,
#else
    // GUESSED NAMES
    eNPCType_Common = 0,
    eNPCType_Humanoid,
    eNPCType_Rat,
    eNPCType_Chicken,
    eNPCType_Driller,
    eNPCType_Shooter,
    eNPCType_Bomber,
    eNPCType_RobotTank,
    eNPCType_Enforcer,
    eNPCType_Scientist,
    eNPCType_BossUnderminerDrill,
    eNPCType_BossUnderminerUM,
#endif
    eNPCTypeCount,
    eNPCTypeForceInt = FORCEENUMSIZEINT
};

#if RAT && ALLGAMES_SUPPORT
// ADDED (evilengine, --allgames): Rise of the Underminer's IN2 NPC classes say what they are (GetNPCType) with these,
// and the IN2 NPC manager's tables are indexed by them, so here they're the NPC_TYPEs above (as they are in their own
// game, where they line up)
enum
{
    eNPCType_Humanoid = NPC_TYPE_HUMANOID,
    eNPCType_Rat = NPC_TYPE_RAT,
    eNPCType_Chicken = NPC_TYPE_CHICKEN,
    eNPCType_Driller = NPC_TYPE_DRILLER,
    eNPCType_Shooter = NPC_TYPE_SHOOTER,
    eNPCType_Bomber = NPC_TYPE_BOMBER,
    eNPCType_RobotTank = NPC_TYPE_ROBOTTANK,
    eNPCType_Enforcer = NPC_TYPE_ENFORCER,
    eNPCType_Scientist = NPC_TYPE_SCIENTIST,
    eNPCType_BossUnderminerDrill = NPC_TYPE_BOSSUNDERMINERDRILL,
    eNPCType_BossUnderminerUM = NPC_TYPE_BOSSUNDERMINERUM
};
#endif
#line 189

#if RAT
class zNPCBase;
struct xAnimTable;
struct xDynAsset;

struct zNPCTypesTable
{
    eNPCType npcType;
    eBrainType brainType;
    const char* dynAssetTypeName;
    eNPCType childrenType;
    bool isChildNPC;
    zNPCBase* (*allocateNPCFunction)(S32);
    bool (*validateAssetFunction)(const xDynAsset*, U32, const char*);
#if DEBUG || RELEASE
    const char* name;
#endif
    void (*addDebugTweaksFunction)(const char*);
    void (*createAnimTableFunction)(xAnimTable*);
    void (*combatDamageInitFunction)();
    void (*compParametersInitFunction)();
    S32 (*countChildrenInAsset)(const xDynAsset*, U32, const char*);
    void (*sceneInitFunction)();
    void (*scenePrepareFunction)();
    void (*sceneSetupFunction)();
    void (*sceneResetFunction)();
    void (*sceneExitFunction)();
    U32 hashDynAssetTypeName;
};

zNPCTypesTable* zNPCTypes_GetTable();
zNPCTypesTable* zNPCTypes_GetTableEntry(eNPCType npcType);
eBrainType zNPCTypes_GetNPCBrainType(eNPCType npcType); // UNUSED
eNPCType zNPCTypes_GetNPCType(eBrainType brainType);
void zNPCTypes_Prepare();
#else
struct zNPCTypeInfo
{
    U32 id;
    void(*scene_init)();
    void(*scene_enter)();
    void(*setup)();
    void(*reset)();
#if ROTU
    void(*scene_exit)();
#endif
};

#if !ROTU
void zNPCTypes_StartupTypes();
void zNPCTypes_ShutdownTypes();
void zNPCTypes_RegisterTypes(xFactory* fac);
#endif
const zNPCTypeInfo* zNPCTypesGetInfo();
#endif

#endif
#line 247
