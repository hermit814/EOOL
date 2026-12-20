#ifndef ZBRAINTYPES_H
#define ZBRAINTYPES_H

enum eBrainType
{
    eBrainType_Unknown,
    eBrainType_NPC_Thief,
    eBrainType_NPC_Chef,
    eBrainType_NPC_Alarmer,
    eBrainType_NPC_Waiter,
    eBrainType_CMG_StirringPlayer,
    eBrainType_CMG_StirringRemy,
    eBrainType_CMG_LeftArm,
    eBrainType_CMG_RightArm,
    eBrainType_CMG_PourNSwirl,
    eBrainType_NPC_SpringBoard,
    eBrainType_NPC_ContextSensitive,
    eBrainType_NPC_AnimViewer,
    eBrainType_NPC_SwarmOwl,
    eBrainType_NPC_Simpleton,
#if RT_FIRST_PLAYABLE
    eBrainType_NPC_InstaKill,
#endif
    eBrainType_Player_Remy,
    eBrainType_Player_HumanVehicle,
    eBrainType_Player_Ratball,
    eBrainType_Player_MG1,
    eBrainType_Player_MG2_RatOnball,
    eBrainType_Player_MG3_Pufferoids,
    eBrainType_Player_MG4_GrapeStomper,
    eBrainType_Player_MG5_CongaLine,
    eBrainType_Player_MG6_AvoidTheStuff
#if ALLGAMES_SUPPORT
    ,
    // ADDED (evilengine, --allgames): Rise of the Underminer's brains (its en_npctyp), then The Incredibles'.
    // Their names are in g_brainTable (zAssetTypes.cpp); see docs/allgames.md.
    eBrainType_ROTU_First,
    eBrainType_ROTU_NPC_Humanoid = eBrainType_ROTU_First,
    eBrainType_ROTU_NPC_Rat,
    eBrainType_ROTU_NPC_Chicken,
    eBrainType_ROTU_NPC_Driller,
    eBrainType_ROTU_NPC_Shooter,
    eBrainType_ROTU_NPC_Bomber,
    eBrainType_ROTU_NPC_RobotTank,
    eBrainType_ROTU_NPC_Enforcer,
    eBrainType_ROTU_NPC_Scientist,
    eBrainType_ROTU_NPC_BossUnderminerDrill,
    eBrainType_ROTU_NPC_BossUnderminerUM,
    eBrainType_ROTU_Player_MrIncredibleOldFit,
    eBrainType_ROTU_Player_Frozone,
    eBrainType_ROTU_End,

    eBrainType_IN1_First = eBrainType_ROTU_End,
    eBrainType_IN1_NPC_Basic = eBrainType_IN1_First,
    eBrainType_IN1_NPC_Common,
    eBrainType_IN1_NPC_Melee,
    eBrainType_IN1_NPC_MeleeBot,
    eBrainType_IN1_NPC_Mine,
    eBrainType_IN1_NPC_Oracle,
    eBrainType_IN1_NPC_Turret,
    eBrainType_IN1_NPC_SpinTurret,
    eBrainType_IN1_NPC_FlyRocket,
    eBrainType_IN1_NPC_FlyShooter,
    eBrainType_IN1_NPC_FlyLobber,
    eBrainType_IN1_NPC_Shooter,
    eBrainType_IN1_NPC_VioletGun,
    eBrainType_IN1_NPC_SecurityBird,
    eBrainType_IN1_NPC_FireStreamer,
    eBrainType_IN1_NPC_WaterStreamer,
    eBrainType_IN1_NPC_Car,
    eBrainType_IN1_NPC_Friendly,
    eBrainType_IN1_NPC_Tank,
    eBrainType_IN1_NPC_MeleeShielded,
    eBrainType_IN1_NPC_Lobber,
    eBrainType_IN1_NPC_Velocipod,
    eBrainType_IN1_NPC_VelocipodDash,
    eBrainType_IN1_NPC_Viper,
    eBrainType_IN1_NPC_Missile,
    eBrainType_IN1_NPC_Helibot,
    eBrainType_IN1_NPC_BotLobWater,
    eBrainType_IN1_NPC_BotLeap,
    eBrainType_IN1_NPC_BossOmnidroid,
    eBrainType_IN1_NPC_BossOmnidroid10,
    eBrainType_IN1_NPC_BossBombChopper,
    eBrainType_IN1_NPC_Monopod,
    eBrainType_IN1_NPC_IncrediBall,
    eBrainType_IN1_NPC_ElastiGirl, // the Jul 19, 2004 prototype's
    eBrainType_IN1_NPC_Frozone,
    eBrainType_IN1_Player_MrIncredibleDisguised,
    eBrainType_IN1_Player_MrIncredibleOldFatBlue,
    eBrainType_IN1_Player_MrIncredibleYoung,
    eBrainType_IN1_Player_MrIncredibleOldFatRed,
    eBrainType_IN1_Player_MrIncredibleOldFit,
    eBrainType_IN1_Player_ElastiGirlYoung,
    eBrainType_IN1_Player_ElastiGirlOld,
    eBrainType_IN1_Player_DashRegular,
    eBrainType_IN1_Player_DashCostumed,
    eBrainType_IN1_Player_IncrediBall,
    eBrainType_IN1_Player_Violet,
    eBrainType_IN1_End
#if CRASH_SUPPORT
    ,
    // ADDED (evilengine, --allgames --crash): Crash, PLC1 (allgames/zAllGamesCrashPlayer)
    eBrainType_Crash_Player
#endif
#endif
#line 33
};

#endif
#line 36
