#include "xCommon.h"
#include "zNPCTypes.h"

#if RAT
#include "zNPCSwarmMember.h"
#include "zNPCSwarmOwl.h"
#include "zNPCSwarmBug.h"
#include "zNPCThief.h"
#include "zNPCSimpleton.h"
#include "zNPCAlarmer.h"
#include "zNPCWaiter.h"
#include "zNPCStirringPlayer.h"
#include "zNPCStirringRemy.h"
#include "zNPCLeftArm.h"
#include "zNPCRightArm.h"
#include "zNPCPourNSwirl.h"
#include "zNPCSpringBoard.h"
#include "zNPCContextSensitive.h"
#include "zNPCAnimViewer.h"
#include "zNPCInstaKill.h"
#include "zCompLogicSwarmOwl.h"
#include "zCompLogicSimpleton.h"
#include "zCompLogicWaiter.h"
#include "zCompLogicStirringPlayer.h"
#include "zCompLogicStirringRemy.h"
#include "zCompLogicLeftArm.h"
#include "zCompLogicRightArm.h"
#include "zCompLogicPourNSwirl.h"
#include "zCompLogicSpringBoard.h"
#include "zCompLogicContextSensitive.h"
#include "zCompLogicAnimViewer.h"
#include "zICompLogic.h"
#include "zNPCAssetSwarm.h"
#include "zNPCAssetThief.h"
#include "zNPCAssetSimpleton.h"
#include "zNPCAssetAlarmer.h"
#include "zNPCAssetWaiter.h"
#include "zNPCAssetStirringPlayer.h"
#include "zNPCAssetStirringRemy.h"
#include "zNPCAssetLeftArm.h"
#include "zNPCAssetRightArm.h"
#include "zNPCAssetPourNSwirl.h"
#include "zNPCAssetSpringBoard.h"
#include "zNPCAssetContextSensitive.h"
#include "zNPCAssetAnimViewer.h"
#include "zNPCAssetInstaKill.h"
#include "xDynAsset.h"
#include "xEnt.h"
#include "xString.h"

template <class _T>
zNPCBase* zNPCTypes_AllocateNPC(S32 numberOfNPCs)
{
    return xMEMNEW(eMemMgrTag_Enemy) _T[numberOfNPCs];
}

template <class _T>
bool ValidateNPCAsset(const xDynAsset* dynAsset, U32 dynAssetSize, const char* assetTypeName)
{
    xDynAssetValidate_L(117, *dynAsset, dynAssetSize, _T, assetTypeName);
    return (DEBUG || RELEASE) ? dynAsset->version == _T::VERSION : true;
}

static zNPCTypesTable gNPCTypesTable[] = {
    {
        eNPCType_SwarmMember,
        eBrainType_Unknown,
        "",
        eNPCType_None,
        true,
        zNPCTypes_AllocateNPC<zNPCSwarmMember>,
        NULL,
#if DEBUG || RELEASE
        "Swarm Member",
#endif
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_Swarm_Owl,
        eBrainType_NPC_SwarmOwl,
        "Enemy:RATS:Swarm:Owl",
        eNPCType_SwarmMember,
        false,
        zNPCTypes_AllocateNPC<zNPCSwarmOwl>,
        ValidateNPCAsset<zNPCAssetSwarmOwl>,
#if DEBUG || RELEASE
        "Swarm Owl",
#endif
        NULL,
        zCompLogicSwarmOwl::CreateAnimTable,
        NULL,
        NULL,
        zNPCSwarmOwl::CountChildrenInAsset,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_Swarm_Bug,
        eBrainType_Unknown,
        "Enemy:RATS:Swarm:Bug",
        eNPCType_SwarmMember,
        false,
        zNPCTypes_AllocateNPC<zNPCSwarmBug>,
        ValidateNPCAsset<zNPCAssetSwarmBug>,
#if DEBUG || RELEASE
        "Swarm Bug",
#endif
        NULL,
        zICompLogic::CreateAnimTable,
        NULL,
        NULL,
        zNPCSwarmBug::CountChildrenInAsset,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_Thief,
        eBrainType_NPC_Thief,
        "Enemy:RATS:Thief",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCThief>,
        ValidateNPCAsset<zNPCAssetThief>,
#if DEBUG || RELEASE
        "Thief",
#endif
#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
        zNPCThief::AddTweaks,
#else
        NULL,
#endif
        zNPCThief::CreateAnimTable,
        zNPCThief::InitCombatDamage,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_Simpleton,
        eBrainType_NPC_Simpleton,
        "Enemy:RATS:Simpleton",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCSimpleton>,
        ValidateNPCAsset<zNPCAssetSimpleton>,
#if DEBUG || RELEASE
        "Simpleton",
#endif
        NULL,
        zCompLogicSimpleton::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_Alarmer,
        eBrainType_NPC_Alarmer,
        "Enemy:RATS:Alarmer",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCAlarmer>,
        ValidateNPCAsset<zNPCAssetAlarmer>,
#if DEBUG || RELEASE
        "Alarmer",
#endif
        NULL,
        zNPCAlarmer::CreateAnimTable,
        NULL,
#if RT_FIRST_PLAYABLE
        zNPCAlarmer::CompParametersInit,
#else
        NULL,
#endif
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_Waiter,
        eBrainType_NPC_Waiter,
        "Enemy:RATS:Waiter",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCWaiter>,
        ValidateNPCAsset<zNPCAssetWaiter>,
#if DEBUG || RELEASE
        "Waiter",
#endif
        NULL,
        zCompLogicWaiter::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_CMG_StirringPlayer,
        eBrainType_CMG_StirringPlayer,
        "Enemy:RATS:StirringPlayer",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCStirringPlayer>,
        ValidateNPCAsset<zNPCAssetStirringPlayer>,
#if DEBUG || RELEASE
        "Stirring Player",
#endif
        NULL,
        zCompLogicStirringPlayer::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_CMG_StirringRemy,
        eBrainType_CMG_StirringRemy,
        "Enemy:RATS:StirringRemy",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCStirringRemy>,
        ValidateNPCAsset<zNPCAssetStirringRemy>,
#if DEBUG || RELEASE
        "Stirring Remy",
#endif
        NULL,
        zCompLogicStirringRemy::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_CMG_LeftArm,
        eBrainType_CMG_LeftArm,
        "Enemy:RATS:LeftArm",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCLeftArm>,
        ValidateNPCAsset<zNPCAssetLeftArm>,
#if DEBUG || RELEASE
        "CMG Left Arm",
#endif
        NULL,
        zCompLogicLeftArm::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_CMG_RightArm,
        eBrainType_CMG_RightArm,
        "Enemy:RATS:RightArm",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCRightArm>,
        ValidateNPCAsset<zNPCAssetRightArm>,
#if DEBUG || RELEASE
        "CMG Right Arm",
#endif
        NULL,
        zCompLogicRightArm::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_CMG_PourNSwirl,
        eBrainType_CMG_PourNSwirl,
        "Enemy:RATS:PourNSwirl",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCPourNSwirl>,
        ValidateNPCAsset<zNPCAssetPourNSwirl>,
#if DEBUG || RELEASE
        "CMG PourNSwirl",
#endif
        NULL,
        zCompLogicPourNSwirl::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_SpringBoard,
        eBrainType_NPC_SpringBoard,
        "Enemy:RATS:SpringBoard",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCSpringBoard>,
        ValidateNPCAsset<zNPCAssetSpringBoard>,
#if DEBUG || RELEASE
        "SpringBoard",
#endif
        NULL,
        zCompLogicSpringBoard::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_ContextSensitive,
        eBrainType_NPC_ContextSensitive,
        "Enemy:RATS:ConSensitive",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCContextSensitive>,
        ValidateNPCAsset<zNPCAssetContextSensitive>,
#if DEBUG || RELEASE
        "Context Sensitive",
#endif
        NULL,
        zCompLogicContextSensitive::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_AnimViewer,
        eBrainType_NPC_AnimViewer,
        "Enemy:RATS:AnimViewer",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCAnimViewer>,
        ValidateNPCAsset<zNPCAssetAnimViewer>,
#if DEBUG || RELEASE
        "Anim Viewer",
#endif
        NULL,
        zCompLogicAnimViewer::CreateAnimTable,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCType_InstaKill,
#if RT_FIRST_PLAYABLE
        eBrainType_NPC_InstaKill,
#else
        eBrainType_Unknown,
#endif
        "Enemy:RATS:InstaKill",
        eNPCType_None,
        false,
        zNPCTypes_AllocateNPC<zNPCInstaKill>,
        ValidateNPCAsset<zNPCAssetInstaKill>,
#if DEBUG || RELEASE
        "Insta Kill",
        zNPCInstaKill::AddTweaks,
#else
        NULL,
#endif
#if RT_FIRST_PLAYABLE
        zNPCInstaKill::CreateAnimTable,
        zNPCInstaKill::InitCombatDamage,
#else
        NULL,
        NULL,
#endif
        zNPCInstaKill::CompParametersInit,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        0
    },
    {
        eNPCTypeCount
    }
};
static bool gNPCTypesTableInitialized;
zNPCTypesTable* zNPCTypes_GetTable()
{
    return gNPCTypesTable;
}

zNPCTypesTable* zNPCTypes_GetTableEntry(eNPCType npcType)
{
#if DEBUG || RELEASE
    if (npcType < eNPCType_First || npcType >= eNPCTypeCount) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 487 : 471,
                    "zNPCTypes_GetTableEntry function is called with an invalid npcType.");
        return NULL;
    }
#endif

    return &gNPCTypesTable[npcType];
}

eNPCType zNPCTypes_GetNPCType(eBrainType brainType)
{
    const zNPCTypesTable* npcTypesTableEntry = zNPCTypes_GetTable();
    while (npcTypesTableEntry->npcType != eNPCTypeCount) {
        if (npcTypesTableEntry->brainType == brainType)
            return npcTypesTableEntry->npcType;
        npcTypesTableEntry++;
    }
    return eNPCType_Unknown;
}

void zNPCTypes_Prepare()
{
    if (gNPCTypesTableInitialized) {
        return;
    }
    zNPCTypesTable* npcTypesTableEntry = gNPCTypesTable;
    S32 i = 0;
    while (npcTypesTableEntry->npcType != eNPCTypeCount) {
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 532 : 516, (eNPCType)i==npcTypesTableEntry->npcType,
                      "NPC Types table is not in the same order with the npc enums. This will cause problems!");
        npcTypesTableEntry++;
        i++;
    }

    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 538 : 522, (eNPCType)i==eNPCTypeCount,
                  "NPC Types table is not complete. NPC enums number doesn't match the NPC types table entries!");

    npcTypesTableEntry = gNPCTypesTable;
    while (npcTypesTableEntry->npcType != eNPCTypeCount) {
        npcTypesTableEntry->hashDynAssetTypeName = xStrHash(npcTypesTableEntry->dynAssetTypeName);
        npcTypesTableEntry++;
    }

    gNPCTypesTableInitialized = true;
}
#else
#include "xEntMotion.h"
#include "xPad.h"
#include "xPtankPool.h"
#if ROTU
#include "zNPCBomber.h"
#else
#include "zNPCBehavior.h"
#include "zNPCBehaviorFX.h"
#include "zNPCBossBombChopper.h"
#include "zNPCBossOmnidroid.h"
#include "zNPCBossOmnidroid10.h"
#include "zNPCBotLeap.h"
#include "zNPCBotLob.h"
#include "zNPCCar.h"
#include "zNPCFlyShooter.h"
#include "zNPCFriendly.h"
#include "zNPCHelibot.h"
#include "zNPCInvisAware.h"
#include "zNPCLobber.h"
#include "zNPCMelee.h"
#include "zNPCMeleeBot.h"
#include "zNPCMeleeShielded.h"
#include "zNPCMine.h"
#include "zNPCOracle.h"
#include "zNPCPlayers.h"
#include "zNPCShooter.h"
#include "zNPCStreamer.h"
#include "zNPCTank.h"
#include "zNPCTurret.h"
#include "zNPCVelocipod.h"
#include "zNPCWaterhose.h"
#include "zNPCWeapon.h"
#endif

#if !ROTU
void zNPCTypes_StartupTypes()
{
}

void zNPCTypes_ShutdownTypes()
{
}

void zNPCTypes_RegisterTypes(xFactory* fac)
{
    XGOFTypeInfo typelist[] = {
        { NPC_TYPE_MELEE, zNPC::create_npc<zNPC::melee>, zNPC::destroy_npc },
        { NPC_TYPE_MELEE_BOT, zNPC::create_npc<zNPC::melee_bot>, zNPC::destroy_npc },
        { NPC_TYPE_TURRET, zNPC::create_npc<zNPC::turret>, zNPC::destroy_npc },
        { NPC_TYPE_SPIN_TURRET, zNPC::create_npc<zNPC::spin_turret>, zNPC::destroy_npc },
        { NPC_TYPE_MINE, zNPC::create_npc<zNPC::mine>, zNPC::destroy_npc },
        { NPC_TYPE_ORACLE, zNPC::create_npc<zNPC::oracle>, zNPC::destroy_npc },
        { NPC_TYPE_FLY_ROCKET, zNPC::create_npc<zNPC::flying_rocket>, zNPC::destroy_npc },
        { NPC_TYPE_FLY_SHOOTER, zNPC::create_npc<zNPC::flying_shooter>, zNPC::destroy_npc },
        { NPC_TYPE_FLY_LOBBER, zNPC::create_npc<zNPC::flying_lobber>, zNPC::destroy_npc },
        { NPC_TYPE_SHOOTER, zNPC::create_npc<zNPC::shooter>, zNPC::destroy_npc },
        { NPC_TYPE_MONOPOD, zNPC::create_npc<zNPC::monopod>, zNPC::destroy_npc },
        { NPC_TYPE_INCREDIBALL, zNPC::create_npc<zNPC::incrediball>, zNPC::destroy_npc },
#if IN_JUL19
        { NPC_TYPE_ELASTIGIRL, zNPC::create_npc<zNPC::elastigirl>, zNPC::destroy_npc },
#endif
        { NPC_TYPE_FROZONE, zNPC::create_npc<zNPC::frozone>, zNPC::destroy_npc },
        { NPC_TYPE_VIOLET_GUN, zNPC::create_npc<zNPC::violet_gun>, zNPC::destroy_npc },
        { NPC_TYPE_SECURITY_BIRD, zNPC::create_npc<zNPC::security_bird>, zNPC::destroy_npc },
        { NPC_TYPE_FIRE_STREAMER, zNPC::create_npc<zNPC::streamer<zNPC::flame_bone> >, zNPC::destroy_npc },
        { NPC_TYPE_WATER_STREAMER, zNPC::create_npc<zNPC::streamer<zNPC::water_bone> >, zNPC::destroy_npc },
        { NPC_TYPE_CAR, zNPC::create_npc<zNPC::car>, zNPC::destroy_npc },
        { NPC_TYPE_FRIENDLY, zNPC::create_npc<zNPC::friendly>, zNPC::destroy_npc },
        { NPC_TYPE_MELEE_SHIELDED, zNPC::create_npc<zNPC::melee_shielded>, zNPC::destroy_npc },
        { NPC_TYPE_TANK, zNPC::create_npc<zNPC::tank>, zNPC::destroy_npc },
        { NPC_TYPE_LOBBER, zNPC::create_npc<zNPC::lobber>, zNPC::destroy_npc },
        { NPC_TYPE_VELOCIPOD, zNPC::create_npc<zNPC::velocipod>, zNPC::destroy_npc },
        { NPC_TYPE_VELOCIPOD_DASH, zNPC::create_npc<zNPC::dash_velocipod>, zNPC::destroy_npc },
        { NPC_TYPE_MISSILE, zNPC::create_npc<zNPC::missile>, zNPC::destroy_npc },
        { NPC_TYPE_VIPER, zNPC::create_npc<zNPC::viper>, zNPC::destroy_npc },
        { NPC_TYPE_HELIBOT, zNPC::create_npc<zNPC::helibot>, zNPC::destroy_npc },
        { NPC_TYPE_BOT_LOB_WATER, zNPC::create_npc<zNPC::bot_lob_water>, zNPC::destroy_npc },
        { NPC_TYPE_BOT_LEAP, zNPC::create_npc<zNPC::bot_leap>, zNPC::destroy_npc },
        { NPC_TYPE_BOSS_OMNIDROID, zNPC::create_npc<zNPCBossOmnidroid>, zNPC::destroy_npc },
        { NPC_TYPE_BOSS_OMNIDROID10, zNPC::create_npc<zNPC::Om10>, zNPC::destroy_npc },
        { NPC_TYPE_BOSS_BOMB_CHOPPER, zNPC::boss_bomb_chopper::create, zNPC::destroy_npc },
        {}
    };

    fac->RegItemType(typelist);
}

static void human_setup()
{
    zNPC::Weapon::initial_scene_setup();
    zNPC::setup_teeth();
}

static void shielded_setup()
{
#if IN_JUL19
    zNPC::ElectricitySystem::scene_setup();
#else
    zNPC::ElectricitySystem::setup();
#endif
    zNPC::setup_teeth();
}

static void lobber_setup()
{
#if IN_JUL19
    zNPC::ElectricitySystem::scene_setup();
#else
    zNPC::ElectricitySystem::setup();
#endif
    zNPC::Weapon::initial_scene_setup();
    zNPC::setup_teeth();
}
#endif

const zNPCTypeInfo* zNPCTypesGetInfo()
{
    static const zNPCTypeInfo info[] = {
#if ROTU
        { eNPCType_Humanoid, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Rat, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Chicken, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Driller, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Shooter, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Bomber, NULL, NULL, zNPC::zNPCBomber::StaticSceneSetup, NULL, zNPC::zNPCBomber::SceneExit },
        { eNPCType_RobotTank, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Enforcer, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_Scientist, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_BossUnderminerDrill, NULL, NULL, NULL, NULL, NULL },
        { eNPCType_BossUnderminerUM, NULL, NULL, NULL, NULL, NULL },
#else
        { NPC_TYPE_MELEE, NULL, human_setup, NULL, NULL },
        { NPC_TYPE_MELEE_BOT, NULL, zNPC::melee_bot::type_scene_enter, zNPC::melee_bot::type_setup, zNPC::melee_bot::type_reset },
        { NPC_TYPE_TURRET, NULL, zNPC::turret::static_scene_setup, NULL, NULL },
        { NPC_TYPE_SPIN_TURRET, NULL, zNPC::spin_turret::static_scene_setup, NULL, NULL },
        { NPC_TYPE_MISSILE, NULL, zNPC::missile::static_scene_setup, NULL, NULL },
#if IN_JUL19
        { NPC_TYPE_MINE, NULL, NULL, NULL, NULL },
#else
        { NPC_TYPE_MINE, NULL, NULL, zNPC::mine::type_setup, NULL },
#endif
        { NPC_TYPE_ORACLE, NULL, NULL, NULL, NULL },
        { NPC_TYPE_SHOOTER, NULL, zNPC::shooter::static_scene_setup, NULL, NULL },
        { NPC_TYPE_VIOLET_GUN, NULL, zNPC::violet_gun::static_scene_setup, NULL, NULL },
        { NPC_TYPE_SECURITY_BIRD, NULL, NULL, NULL, NULL },
        { NPC_TYPE_FIRE_STREAMER, NULL, human_setup, NULL, NULL },
        { NPC_TYPE_WATER_STREAMER, NULL, human_setup, NULL, NULL },
        { NPC_TYPE_CAR, NULL, NULL, NULL, NULL },
        { NPC_TYPE_FRIENDLY, NULL, NULL, NULL, NULL },
        { NPC_TYPE_MONOPOD, NULL, NULL, NULL, NULL },
        { NPC_TYPE_MELEE_SHIELDED, NULL, shielded_setup, NULL, NULL },
        { NPC_TYPE_TANK, NULL, zNPC::tank::static_scene_setup, NULL, NULL },
        { NPC_TYPE_LOBBER, NULL, lobber_setup, NULL, NULL },
        { NPC_TYPE_FLY_LOBBER, NULL, lobber_setup, NULL, NULL },
        { NPC_TYPE_VELOCIPOD, zNPC::muzzel_flash::setup, NULL, NULL, NULL },
        { NPC_TYPE_BOT_LOB_WATER, NULL, NULL, NULL, NULL },
        { NPC_TYPE_BOT_LEAP, NULL, zNPC::bot_leap::static_scene_setup, NULL, NULL },
        { NPC_TYPE_HELIBOT, NULL, zNPC::helibot::static_scene_setup, NULL, NULL },
        { NPC_TYPE_BOSS_OMNIDROID, NULL, NULL, NULL, NULL },
        { NPC_TYPE_BOSS_OMNIDROID10, NULL, NULL, NULL, NULL },
        { NPC_TYPE_BOSS_BOMB_CHOPPER, zNPC::boss_bomb_chopper::static_scene_init, NULL, NULL, NULL },
#endif
        {}
    };

    return info;
}
#endif
