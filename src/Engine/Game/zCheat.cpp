#include "xCommon.h"
#include "zCheat.h"

#include "xCam.h"
#include "xEntMotion.h"
#include "xFXHighDynamicRange.h"
#include "xHud.h"
#include "xRand.h"
#include "xScrFx.h"
#include "xutil.h"
#include "zBomb.h"
#include "zBrainTypes.h"
#include "zCheckpoint.h"
#include "zCommonPlayer.h"
#include "zEvent.h"
#include "zFMV.h"
#include "zGlobals.h"
#include "zNPCTypes.h"
#include "zScene.h"
#include "zUICustomArtworkManager.h"
#include "zUIImage.h"
#include "zUIIncredibles.h"
#if RAT || ROTU
#include "xSpacePartitionTree.h"
#else
#include "zCombatLaser.h"
#include "zMain.h"
#include "zUICustomBattleModeSelectScene.h"
#endif
#if ROTU
#include "zNPCBossUnderminerDrill.h"
#include "zUICustomHUD.h"
#include "zUICustomStatsScreen.h"
#endif

#include <string.h>

zCheats gCheats;
bool gCheatBouncyHenchmen;
bool gCheatExtraShrapnel;

namespace {

F32 cheatTimer;
F32 headScale = 1.0f;
F32 targetHead = 1.0f;
F32 discoTimer;
#if RAT || ROTU
const char* cheatName;
#endif
xFXHighDynamicRangeConfiguration defaultConfig;

bool MrsI();
bool MrI();
bool IncrediBall();
bool Dash();
bool Violet();
void newDiscoColor();

#if !IN_JUL19
void zCheatRemoveTimed()
{
    gCheats.halfDamage = false;
    gCheats.incredipower = false;
    gCheats.chronos = false;
#if !RAT && !ROTU
    gCheats.noDashDamage = false;
    gCheats.gazerbeam = false;
#endif
    gCheats.noFriction = false;
    cheatTimer = 0.0f;
}
#endif

#if IN_JUL19
bool Cheat_DanielTheFlash()
{
    globals.player.g.TakeDamage = FALSE;
    ZPLAYER->chronosTimer = 1000.0f;
    ZPLAYER->unkF8 = 0.0f;
    gInfinitePower = true;
    return true;
}
#else
zCheatStatus Cheat_DanielTheFlash()
{
    if (MrI() || MrsI()) {
        if (globals.sceneCur->sceneID != IDTAG('N','J','0','3') &&
            globals.sceneCur->sceneID != IDTAG('N','I','0','3')) {
            zCheatRemoveTimed();
            gCheats.chronos = true;
            gCheats.halfDamage = true;
            cheatTimer = 30.0f;
            gCheats.incredipower = true;
            return zCheatStatus_Ok;
        }
    }
    return zCheatStatus_Bad;
}
#endif

bool MrsI()
{
#if RAT || ROTU
    return false;
#else
    return ZPLAYER->brain_id == PLAYER_TYPE_ELASTI_GIRL_YOUNG || ZPLAYER->brain_id == PLAYER_TYPE_ELASTI_GIRL_OLD;
#endif
}

bool MrI()
{
#if RAT
    return CURPLAYERS[0]->brain_id == eBrainType_Player_Remy;
#elif ROTU
    return CURPLAYERS[0]->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT;
#else
    return ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_DISGUISED ||
           ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE ||
           ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_YOUNG ||
           ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED ||
           ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT;
#endif
}

#if !IN_JUL19
zCheatStatus Cheat_HalfDamage()
{
    if (MrI() || MrsI() || IncrediBall()) {
        zCheatRemoveTimed();
        cheatTimer = 30.0f;
        gCheats.halfDamage = true;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}
#endif

bool IncrediBall()
{
#if RAT || ROTU
    return false;
#else
    return ZPLAYER->brain_id == PLAYER_TYPE_INCREDI_BALL;
#endif
}

bool Cheat_JustinBailey()
{
    return false;
}

#if IN_JUL19
bool Cheat_Kronos()
{
    ZPLAYER->chronosTimer = 180.0f;
    ZPLAYER->unkF8 = 0.0f;
    return true;
}
#else
zCheatStatus Cheat_Kronos()
{
    if (MrI() || MrsI()) {
        zCheatRemoveTimed();
        cheatTimer = 180.0f;
        gCheats.chronos = true;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}
#endif

#if IN_JUL19
bool Cheat_Smartbomb()
{
    sphere_damage(ZPLAYER, ZPLAYER->frame->mat.pos, 25.0f, 0, 1000, 5.0f, 1.0f);
    return true;
}
#else
zCheatStatus Cheat_Smartbomb()
{
    if (MrI() || MrsI()) {
        if (globals.sceneCur->sceneID != IDTAG('O','M','0','4') &&
            globals.sceneCur->sceneID != IDTAG('N','J','0','3') &&
            globals.sceneCur->sceneID != IDTAG('N','I','0','3') &&
            globals.sceneCur->sceneID != IDTAG('H','S','0','1')) {
#if RAT || ROTU
            sphere_damage(CURPLAYERS[0], CURPLAYERS[0]->frame->mat.pos, 25.0f, 0, 1000, 5.0f, 1.0f,
                          zHS_EXPLOSION, zHT_GENERAL);
#else
            sphere_damage(ZPLAYER, ZPLAYER->frame->mat.pos, 25.0f, 0, 1000, 5.0f, 1.0f);
#endif
        } else {
#if RAT || ROTU
            sphere_damage(CURPLAYERS[0], CURPLAYERS[0]->frame->mat.pos, 25.0f, 0, 1, 5.0f, 1.0f,
                          zHS_EXPLOSION, zHT_GENERAL);
#else
            sphere_damage(ZPLAYER, ZPLAYER->frame->mat.pos, 25.0f, 0, 1, 5.0f, 1.0f);
#endif
        }
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}
#endif

#if !RAT && !ROTU
#if IN_JUL19
bool Cheat_Labombe()
#else
zCheatStatus Cheat_Labombe()
#endif
{
    z::bomb::weak_bombs = true;
    return zCheatStatus_Ok;
}
#endif

#if IN_JUL19
bool Cheat_DashLikes()
{
    if (ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR || ZPLAYER->brain_id == PLAYER_TYPE_DASH_COSTUMED) {
        ZPLAYER->GiveHealth(10000);
        return true;
    }
    return false;
}
#else
zCheatStatus Cheat_DashLikes()
{
    if (Dash()) {
        zCheatRemoveTimed();
        cheatTimer = 30.0f;
        gCheats.noFriction = true;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}
#endif

bool Dash()
{
#if RAT || ROTU
    return false;
#else
    return ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR || ZPLAYER->brain_id == PLAYER_TYPE_DASH_COSTUMED;
#endif
}

#if RAT
zCheatStatus Cheat_DoneA(); // UNUSED
zCheatStatus Cheat_DoneB(); // UNUSED
#elif ROTU
zCheatStatus Cheat_DoneA()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    zUISetCreditsType(2);
    zNPCBossUnderminerDrill_KillMe();
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_DoneB()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    zUISetCreditsType(1);
    zNPCBossUnderminerDrill_KillMe();
    return zCheatStatus_Ok;
}
#endif

zCheatStatus Cheat_ShowMe()
{
    pUICustomArtworkManager->UnlockAll();
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_LevelLocksmith()
{
    zUIIncrediblesUnlock(Unlock_Scenes);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_LevelLocksmithLL()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    zUIIncrediblesUnlock(Unlock_Scenes);
    return zCheatStatus_Ok;
}

#if !RAT && !ROTU
zCheatStatus Cheat_UnlockMarketting()
{
    zUIIncrediblesUnlock(Unlock_Scenes);
    return zCheatStatus_Ok;
}
#endif

#if IN_JUL19
bool Cheat_UnlockScenes()
#else
zCheatStatus Cheat_UnlockScenes()
#endif
{
#if !IN_JUL19
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }
#endif

    zUIIncrediblesUnlock(Unlock_Scenes);
    return zCheatStatus_Ok;
}

#if !RAT && !ROTU
bool Cheat_Fly()
{
    globals.player.bCheatMode = 1;
    return true;
}

#if IN_JUL19
bool Cheat_HUD()
#else
zCheatStatus Cheat_HUD()
#endif
{
    zPlayerGlobals::ENABLE_HUD = !zPlayerGlobals::ENABLE_HUD;
    return zCheatStatus_Ok;
}

bool Cheat_NoFly()
{
    globals.player.bCheatMode = 0;
    return true;
}
#endif

#if !IN_JUL19
zCheatStatus Cheat_IncrediPower()
{
    if (!Dash() && !IncrediBall()) {
        zCheatRemoveTimed();
        cheatTimer = 30.0f;
        gCheats.incredipower = true;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}
#endif

#if IN_JUL19
bool Cheat_Showtime()
{
    if (ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_DISGUISED ||
        ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_YOUNG ||
        ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE ||
        ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED ||
        ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
        gInfinitePower = !gInfinitePower;
        return true;
    }
    return false;
}
#else
zCheatStatus Cheat_Showtime()
{
    if (MrI()) {
        return Cheat_IncrediPower();
    }
    return zCheatStatus_Bad;
}
#endif

#if IN_JUL19
bool Cheat_Flexible()
{
    if (ZPLAYER->brain_id == PLAYER_TYPE_ELASTI_GIRL_YOUNG || ZPLAYER->brain_id == PLAYER_TYPE_ELASTI_GIRL_OLD) {
        gInfinitePower = !gInfinitePower;
        return true;
    }
    return false;
}
#else
zCheatStatus Cheat_Flexible()
{
    if (MrsI()) {
        return Cheat_IncrediPower();
    }
    return zCheatStatus_Bad;
}
#endif

#if IN_JUL19
bool Cheat_TonyLoaf()
{
    if (ZPLAYER->brain_id == PLAYER_TYPE_VIOLET) {
        gInfinitePower = !gInfinitePower;
        return true;
    }
    return false;
}
#else
zCheatStatus Cheat_TonyLoaf()
{
    if (Violet()) {
        return Cheat_IncrediPower();
    }
    return zCheatStatus_Bad;
}
#endif

bool Violet()
{
#if RAT || ROTU
    return false;
#else
    return ZPLAYER->brain_id == PLAYER_TYPE_VIOLET;
#endif
}

zCheatStatus Cheat_CarsTrailer(); // UNUSED

zCheatStatus Cheat_BoaPlace()
{
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_InvertTurret()
{
    globals.invertJoystick = !globals.invertJoystick;
    return zCheatStatus_Ok;
}

#if !RAT && !ROTU
zCheatStatus Cheat_InvertCameraY()
{
    globals.invertCameraY = !globals.invertCameraY;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_InvertCameraX()
{
    globals.invertCameraX = !globals.invertCameraX;
    return zCheatStatus_Ok;
}
#endif

#if !IN_JUL19
zCheatStatus Cheat_KonamiCode()
{
    if (!Violet() && !Dash()) {
#if RAT || ROTU
        if (CURPLAYERS[0]->GetCombat()->currentHitPoints > 0) {
            CURPLAYERS[0]->GetCombat()->currentHitPoints = MIN(
                CURPLAYERS[0]->GetCombat()->currentHitPoints + 30, CURPLAYERS[0]->GetCombat()->maximumHitPoints);
        }
#else
        if (ZPLAYER->GetCombat()->currentHitPoints > 0) {
            ZPLAYER->GetCombat()->currentHitPoints = MIN(
                ZPLAYER->GetCombat()->currentHitPoints + 30, ZPLAYER->GetCombat()->maximumHitPoints);
        }
#endif
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}
#endif

zCheatStatus Cheat_NoDashDamage(); // UNUSED

zCheatStatus Cheat_BouncyHenchmen()
{
    gCheatBouncyHenchmen = !gCheatBouncyHenchmen;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_ExtraShrapnel()
{
    gCheatExtraShrapnel = !gCheatExtraShrapnel;
    return zCheatStatus_Ok;
}

#if RAT || ROTU
zCheatStatus Cheat_SlowMo()
{
    if (globals.timeMultiplierTarget == 0.5f) {
        globals.timeMultiplierTarget = 1.0f;
    } else {
        globals.timeMultiplierTarget = 0.5f;
    }
    return zCheatStatus_Ok;
}
#else
#if !IN_JUL19
zCheatStatus Cheat_FastMo()
{
    if (globals.timeMultiplier == 2.0f) {
        globals.timeMultiplier = 1.0f;
    } else {
        globals.timeMultiplier = 2.0f;
    }
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_SlowMo()
{
    if (globals.timeMultiplier == 0.5f) {
        globals.timeMultiplier = 1.0f;
    } else {
        globals.timeMultiplier = 0.5f;
    }
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_Gazerbeam()
{
    if (MrI()) {
        zCheatRemoveTimed();
        cheatTimer = 30.0f;
        gCheats.gazerbeam = true;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}
#endif

zCheatStatus Cheat_HeadRescale(F32 scale)
{
    if (!IncrediBall()) {
        gCheats.scaleHead = true;
        if (targetHead != scale) {
            targetHead = scale;
        } else {
            targetHead = 1.0f;
        }
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_BigHeadMode()
{
    return Cheat_HeadRescale(3.0f);
}
zCheatStatus Cheat_SmallHeadMode()
{
    return Cheat_HeadRescale(0.5f);
}
#endif

zCheatStatus Cheat_FlamingPlants()
{
    gCheats.firePlants = !gCheats.firePlants;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_DiscoMode()
{
    gCheats.discoMode = !gCheats.discoMode;
    if (gCheats.discoMode) {
        newDiscoColor();
    } else {
        xFXHighDynamicRangeSetColorize(1.0f, 1.0f, 1.0f);
    }
    return zCheatStatus_Ok;
}

void newDiscoColor()
{
    F32 val = xrand_RandomFloatRange(1.0f, 2.0f);

    switch (xrand_RandomChoice(4)) {
    case 0:
        xFXHighDynamicRangeSetColorize(val, 0.0f, 0.0f);
        break;
    case 1:
        xFXHighDynamicRangeSetColorize(0.0f, 0.0f, val);
        break;
    case 2:
        xFXHighDynamicRangeSetColorize(0.0f, val, 0.0f);
        break;
    case 3:
        xFXHighDynamicRangeSetColorize(val, val, 0.0f);
        break;
    }
    discoTimer = xrand_RandomFloatRange(0.5f, 3.0f);
}

zCheatStatus Cheat_FlamingFeet()
{
    if (globals.sceneCur->sceneID == IDTAG('C','I','0','3') ||
        globals.sceneCur->sceneID == IDTAG('F','T','0','1') ||
        globals.sceneCur->sceneID == IDTAG('L','D','0','4')) {
        return zCheatStatus_Bad;
    }

    gCheats.flamingFeet = !gCheats.flamingFeet;
    return zCheatStatus_Ok;
}

#if RAT || ROTU
zCheatStatus Cheat_MakeHarder()
{
    gCheats.makeEasier = false;
    gCheats.makeHarder = !gCheats.makeHarder;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_MakeEasier()
{
    gCheats.makeHarder = false;
    gCheats.makeEasier = !gCheats.makeEasier;
    return zCheatStatus_Ok;
}
#endif

zCheatStatus Cheat_Blurry(); // UNUSED

zCheatStatus Cheat_Ethereal()
{
    if (gCheats.ethereal) {
        xFXHighDynamicRangeSetConfiguration(defaultConfig);
#if !IN_SEP12 && !IN_SEP13
        xFXHighDynamicRangeSetBackgroundDefault(defaultConfig.glow, defaultConfig.darken, true);
#endif
        gCheats.ethereal = false;
    } else {
        if (!gCheats.blurry) {
            xFXHighDynamicRangeGetConfiguration(defaultConfig);
        }
        gCheats.ethereal = true;

        xFXHighDynamicRangeConfiguration config = defaultConfig;
        config.darken = 85;
        config.glow = 60;
        xFXHighDynamicRangeSetConfiguration(config);
#if !IN_SEP12 && !IN_SEP13
        xFXHighDynamicRangeSetBackgroundDefault(config.glow, config.darken, true);
#endif
    }
    gCheats.blurry = false;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GlowingSwimmer(); // UNUSED

#if RAT || ROTU
zCheatStatus Cheat_HeadRescale(F32 scale)
{
    if (!IncrediBall()) {
        gCheats.scaleHead = true;
        if (targetHead != scale) {
            targetHead = scale;
        } else {
            targetHead = 1.0f;
        }
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_BigHeadMode()
{
    return Cheat_HeadRescale(3.0f);
}
zCheatStatus Cheat_SmallHeadMode()
{
    return Cheat_HeadRescale(0.5f);
}

zCheatStatus Cheat_BigMouth()
{
    gCheats.bigMouth = !gCheats.bigMouth;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_BigCritters()
{
    gCheats.bigCritters = !gCheats.bigCritters;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_HUD()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }
    globals.enableHUD = !globals.enableHUD;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_FastMo()
{
    if (globals.timeMultiplierTarget == 2.0f) {
        globals.timeMultiplierTarget = 1.0f;
    } else {
        globals.timeMultiplierTarget = 2.0f;
    }
    return zCheatStatus_Ok;
}
#endif

zCheatStatus Cheat_HILogo()
{
    return zCheatStatus_HILogo;
}

#if !RAT && !ROTU
zCheatStatus Cheat_UnlockBattle()
{
    gBattleCheat = true;
    return zCheatStatus_Ok;
}
#endif

zCheatStatus Cheat_CreditCode()
{
    return zCheatStatus_CreditCode;
}

#if RAT || ROTU
zCheatStatus Cheat_Nukes2()
{
    globals.UnlimitedNukes = !globals.UnlimitedNukes;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_Nukes()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }
    globals.UnlimitedNukes = !globals.UnlimitedNukes;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_Invincible()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }
    globals.settings.TakeDamage = !globals.settings.TakeDamage;
    return zCheatStatus_Ok;
}

#if RAT
void Cheat_GiveXP(S32); // UNUSED
#else
void Cheat_GiveXP(S32 points)
{
    ((zCommonPlayer*)CURPLAYERS.GetMrI())->GiveExperiencePoints(points);
    ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GiveExperiencePoints(points);
}
#endif

zCheatStatus Cheat_GiveXP1()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(1);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GiveXP10()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(10);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GiveXP100()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(100);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GiveXP1000()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(1000);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GiveXP10000()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    Cheat_GiveXP(10000);
    return zCheatStatus_Ok;
}

#if RAT
zCheatStatus Cheat_MrIXP(); // UNUSED
zCheatStatus Cheat_FrozoneXP(); // UNUSED
zCheatStatus Cheat_MrIGiveNuke(); // UNUSED
zCheatStatus Cheat_FrozoneGiveNuke(); // UNUSED
#else
zCheatStatus Cheat_MrIXP()
{
    ((zCommonPlayer*)CURPLAYERS.GetMrI())->GiveExperiencePoints(1000);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_FrozoneXP()
{
    ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GiveExperiencePoints(1000);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_MrIGiveNuke()
{
    U32 nukes = ((zCommonPlayer*)CURPLAYERS.GetMrI())->GetNukes();
    if (nukes < ((zCommonPlayer*)CURPLAYERS.GetMrI())->GetNukeCapacity()) {
        ((zCommonPlayer*)CURPLAYERS.GetMrI())->GiveNuke(1);
        pUICustomHUDManager->PowerUpMRIAdd(nukes + 1);
    }
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_FrozoneGiveNuke()
{
    U32 nukes = ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetNukes();
    if (nukes < ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetNukeCapacity()) {
        ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GiveNuke(1);
        pUICustomHUDManager->PowerUpFROAdd(nukes + 1);
    }
    return zCheatStatus_Ok;
}
#endif

zCheatStatus Cheat_Checkpoint()
{
    U32 checkpointNumber = cheatName[1] - 'A' + 1;
    if (!globals.bAllowMasterCheats || checkpointNumber > zCheckpoint::lastCheckpointNumber) {
        return zCheatStatus_Bad;
    }

    zCheckpoint::currentActive = checkpointNumber;
    zEntEvent(CURPLAYERS[0], eEventKill);
    zEntEvent(CURPLAYERS[1], eEventKill);
    return zCheatStatus_Ok;
}

#if RAT
void UpgradePlayer(zCommonPlayer* player); // UNUSED
zCheatStatus Cheat_MrIUpgrades(); // UNUSED
zCheatStatus Cheat_FroUpgrades(); // UNUSED
#else
void UpgradePlayer(zCommonPlayer* player)
{
    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++) {
        player->SetUpgrade((zCommonPlayerUpgradeType)i, ezCommonPlayerUpgradeLevel_Level2);
    }
    player->LoadUpgrades();
}

zCheatStatus Cheat_MrIUpgrades()
{
    UpgradePlayer((zCommonPlayer*)CURPLAYERS.GetMrI());
    pUICustomHUDManager->SetHealthBars();
    pUICustomHUDManager->SetPowerUps(0);
    pUICustomHUDManager->SetExpPointsRatioMRI(1.0f);
    pUICustomHUDManager->SetMRIMasterCheat(true);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_FroUpgrades()
{
    UpgradePlayer((zCommonPlayer*)CURPLAYERS.GetFrozone());
    pUICustomHUDManager->SetHealthBars();
    pUICustomHUDManager->SetPowerUps(1);
    pUICustomHUDManager->SetExpPointsRatioFRO(1.0f);
    pUICustomHUDManager->SetFROMasterCheat(true);
    return zCheatStatus_Ok;
}
#endif

zCheatStatus Cheat_DoubleXP()
{
    if (globals.XPMultiplier != 2.0f)
        globals.XPMultiplier = 2.0f;
    else
        globals.XPMultiplier = 1.0f;

    return zCheatStatus_Ok;
}
#endif

struct Cheat
{
    const char* name;
#if IN_JUL19
    bool (*callback)();
#else
    zCheatStatus (*callback)();
#endif
};

#if RAT
Cheat cheats[] = {
    { "ChaChing", Cheat_DoubleXP },
    { "EgoProblem", Cheat_BigHeadMode },
    { "FunkyChicken", Cheat_BigCritters },
    { "Headroom", Cheat_SmallHeadMode },
    { "HUDBeGone", Cheat_HUD },
    { "ICantHearYou", Cheat_BigMouth },
    { "InAHurry", Cheat_FastMo },
    { "Nuke", Cheat_Nukes },
    { "RollCall", Cheat_CreditCode },
    { "Shamless", Cheat_HILogo },
    { "Unstoppable", Cheat_Invincible },
};
#elif ROTU
Cheat cheats[] = {
    { "CA", Cheat_Checkpoint },
    { "CB", Cheat_Checkpoint },
    { "CC", Cheat_Checkpoint },
    { "CD", Cheat_Checkpoint },
    { "CE", Cheat_Checkpoint },
    { "CF", Cheat_Checkpoint },
    { "CG", Cheat_Checkpoint },
    { "CH", Cheat_Checkpoint },
    { "CI", Cheat_Checkpoint },
    { "CJ", Cheat_Checkpoint },
    { "CK", Cheat_Checkpoint },
    { "CL", Cheat_Checkpoint },
    { "CM", Cheat_Checkpoint },
    { "CN", Cheat_Checkpoint },
    { "CO", Cheat_Checkpoint },
    { "DoneA", Cheat_DoneA },
    { "DoneB", Cheat_DoneB },
    { "EgoProblem", Cheat_BigHeadMode },
    { "FrozBoom", Cheat_FrozoneGiveNuke },
    { "FrozMaster", Cheat_FroUpgrades },
    { "FrozProf", Cheat_FrozoneXP },
    { "Headroom", Cheat_SmallHeadMode },
    { "HUDBeGone", Cheat_HUD },
    { "ICantHearYou", Cheat_BigMouth },
    { "InAHurry", Cheat_FastMo },
    { "LevelLocksmith", Cheat_LevelLocksmith },
    { "LL", Cheat_LevelLocksmithLL },
    { "Maximillion", Cheat_DoubleXP },
    { "MrIBoom", Cheat_MrIGiveNuke },
    { "MrIMaster", Cheat_MrIUpgrades },
    { "MrIProf", Cheat_MrIXP },
    { "Nuke", Cheat_Nukes },
    { "RollCall", Cheat_CreditCode },
    { "Shameless", Cheat_HILogo },
    { "ShowMe", Cheat_ShowMe },
    { "ThisIsTooEasy", Cheat_MakeHarder },
    { "ThisIsTooHard", Cheat_MakeEasier },
    { "Unstoppable", Cheat_Invincible },
    { "whymustwefight", Cheat_Nukes2 },
    { "X", Cheat_GiveXP1 },
    { "XX", Cheat_GiveXP10 },
    { "XXX", Cheat_GiveXP100 },
    { "XXXX", Cheat_GiveXP1000 },
    { "XXXXX", Cheat_GiveXP10000 },
};
#else
Cheat cheats[] = {
#if !IN_JUL19
    { "AthletesFoot", Cheat_FlamingFeet },
#endif
    { "bHUD", Cheat_HUD },
#if !IN_JUL19
    { "BoaPlace", Cheat_BoaPlace },
    { "BWTheMovie", Cheat_SlowMo },
    { "Dandruff", Cheat_ExtraShrapnel },
#endif
    { "DanielTheFlash", Cheat_DanielTheFlash },
    { "DashLikes", Cheat_DashLikes },
#if !IN_JUL19
    { "DeEvolve", Cheat_SmallHeadMode },
    { "DiscoRules", Cheat_DiscoMode },
    { "Einsteinium", Cheat_BigHeadMode },
    { "EMode", Cheat_Ethereal },
#endif
    { "Flexible", Cheat_Flexible },
#if IN_JUL19
    { "Fly", Cheat_Fly },
    { "JustinBailey", Cheat_JustinBailey },
#else
    { "GazerBeam", Cheat_Gazerbeam },
    { "HI", Cheat_HILogo },
    { "", Cheat_UnlockMarketting },
    { "InvertCameraX", Cheat_InvertCameraX },
    { "InvertCameraY", Cheat_InvertCameraY },
    { "InvertTurret", Cheat_InvertTurret },
#endif
    { "Kronos", Cheat_Kronos },
    { "Labombe", Cheat_Labombe },
#if IN_JUL19
    { "NoFly", Cheat_NoFly },
#else
    { "McTravis", Cheat_IncrediPower },
    { "PinkSlip", Cheat_FlamingPlants },
    { "RotAIDalg", Cheat_UnlockBattle },
    { "SassMode", Cheat_FastMo },
#endif
    { "Showtime", Cheat_Showtime },
    { "SmartBomb", Cheat_Smartbomb },
#if !IN_JUL19
    { "SpringBreak", Cheat_BouncyHenchmen },
    { "TheDudeAbides", Cheat_HalfDamage },
#endif
    { "TonyLoaf", Cheat_TonyLoaf },
    { "Unlock", Cheat_UnlockScenes },
#if !IN_JUL19
    { "UUDDLRLRBAS", Cheat_KonamiCode },
    { "YourNameInLights", Cheat_CreditCode },
#endif
};
#endif

#define NUM_CHEATS (sizeof(cheats) / sizeof(cheats[0])) // GUESSED NAME

} // namespace

#if !IN_JUL19
void zCheatInit()
{
    U32 UNLOCK_INDEX = 0;
    while (UNLOCK_INDEX < NUM_CHEATS) {
#if !RAT && !ROTU
        if (cheats[UNLOCK_INDEX].callback == Cheat_UnlockMarketting) {
            break;
        }
#endif
        UNLOCK_INDEX++;
    }

    if (UNLOCK_INDEX < NUM_CHEATS) {
        static char unlock_clear[32] = "";
        char* uncrypt = unlock_clear;
        const char* crypt = "x\024\024\035\031\025\031\037\tf";

        char last = 0;
        do {
            *uncrypt = *crypt ^ (last ^ 0x11);
            last = *uncrypt;
            crypt++;
            uncrypt++;
            *uncrypt = '\0';
        } while (last);

        cheats[UNLOCK_INDEX].name = unlock_clear;
    }
    zCheatRemoveAll();
}
void zCheatRemoveAll()
{
    cheatTimer = 0.0f;
    memset(&gCheats, 0, sizeof(gCheats));
    headScale = 1.0f;
    targetHead = 1.0f;
#if !RAT && !ROTU
    z::bomb::weak_bombs = false;
#endif
    gCheatExtraShrapnel = false;
    gCheatBouncyHenchmen = false;
#if ROTU
    globals.timeMultiplier = 1.0f;
    globals.timeMultiplierTarget = 1.0f;
#elif !RAT
    zPlayerGlobals::ENABLE_HUD = true;
    globals.invertCameraX = false;
    globals.invertCameraY = false;
#endif
}
void zCheatReset()
{
    if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
        zCheatRemoveAll();
    } else {
        zCheatRemoveTimed();
        if (globals.sceneCur->sceneID == IDTAG('C','I','0','3') ||
            globals.sceneCur->sceneID == IDTAG('F','T','0','1') ||
            globals.sceneCur->sceneID == IDTAG('L','D','0','4')) {
            gCheats.flamingFeet = false;
        }
    }
}
void zCheatUpdate(F32 dt)
{
    if (cheatTimer > 0.5f && cheatTimer - dt <= 0.5f) {
        xColor color = { 0xFF, 0xFF, 0xFF, 0x80 };
        xScrFxFade(&color, &color, 0.5f, 0);
    }
#if !RAT && !ROTU
    if (gCheats.gazerbeam && (S32)(cheatTimer / 0.2f) != (S32)((cheatTimer - dt) / 0.2f)) {
        xVec3 pos;
        zCommonPlayer* player = (zCommonPlayer*)ZPLAYER;
        player->GetBonePos(&pos, 13, &xVec3::m_Null, (xMat4x3*)player->model->Mat);

        z::laser gazerLaser(
            ZPLAYER, pos, ZPLAYER->frame->mat.at, 20.0f, 2.0f, 0.1f, 10, 1.0f, 50.0f, 7.0f, 0, true, g_WHITE);
        z::laser::add(gazerLaser);
    }
#endif
    if (gCheats.scaleHead && targetHead != headScale) {
        if (headScale > targetHead) {
            headScale -= dt;
            if (headScale <= targetHead) {
                headScale = targetHead;
            }
        } else {
            headScale += dt;
            if (headScale >= targetHead) {
                headScale = targetHead;
            }
        }
        if (headScale == 1.0f && targetHead == 1.0f) {
            gCheats.scaleHead = false;
        }
    }
    if (gCheats.discoMode) {
        discoTimer -= dt;
        if (discoTimer <= 0.0f) {
            newDiscoColor();
        }
    }
    cheatTimer -= dt;
    if (cheatTimer < 0.0f) {
        zCheatRemoveTimed();
    }
}
F32 zCheatGetHeadScale()
{
    return headScale;
}
#endif

#if IN_JUL19
bool zCheatProcess(const char* name)
#else
zCheatStatus zCheatProcess(const char* name)
#endif
{
#if RAT || ROTU
    cheatName = name;
#endif

    S32 low = 0, high = NUM_CHEATS;
    while (low < high) {
        S32 mid = (low + high) / 2;
        S32 compare = stricmp(name, cheats[mid].name);
        if (compare == 0)
            return cheats[mid].callback();
        else if (compare < 0)
            high = mid;
        else
            low = mid + 1;
    }
    return zCheatStatus_Bad;
}
