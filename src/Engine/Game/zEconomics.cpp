#include "xCommon.h"
#include "zEconomics.h"

#include "xGlobals.h"
#include "xutil.h"
#include "zCommonPlayer.h"
#include "zGlobals.h"
#include "zScene.h"
#if ROTU || ALLGAMES_SUPPORT
#include "zCheat.h"
#include "zConfiguration.h"
#include "zHashes.h"
#include "zNPCBehavior.h"
#include "zPickup.h"
#endif

#include <stdio.h>

S32 zEconomics::instanceCount;
S32 zEconomics::lastUpgradeValue;

void zEconomics::Init(xIniFile* ini)
{
    static zEconomics economics;
    globals.economics = &economics;
    economics.ParseINI(ini);
    economics.CalcLastUpgradeValue();
}

zEconomics::zEconomics()
{
    instanceCount++;
    xASSERT_FMT_L(29, instanceCount == 1, "Only one instance of zEconomics allowed");
}

void zEconomics::ParseINI(xIniFile* ini)
{
    char normal[64], below[64], above[64], low[64], high[64], upgrade[64], bonus[64];
#if ROTU || ALLGAMES_SUPPORT
    char healthReward[64];
#endif

    for (S32 i = 0; i < MAX_COMBOS; i++) {
        sprintf(normal, "Combo%d.Normal", i);
        sprintf(below, "Combo%d.Below", i);
        sprintf(above, "Combo%d.Above", i);

        NPCCombo[i].normal = xIniGetInt(ini, normal, 0);
        NPCCombo[i].below = xIniGetInt(ini, below, 0);
        NPCCombo[i].above = xIniGetInt(ini, above, 0);
#if ROTU || ALLGAMES_SUPPORT
        NPCCombo[i].healthReward = 0;
#endif
    }

    for (S32 level = 0; level < MAX_LEVELS; level++) {
        const char* levelName = GetLevelName(level);
        for (S32 npc = 1; npc < eNPCTypeCount; npc++) {
            const char* NPCName = GetNPCName(npc);
            sprintf(normal, "%s.%s.Normal", NPCName, levelName);
            sprintf(below, "%s.%s.Below", NPCName, levelName);
            sprintf(above, "%s.%s.Above", NPCName, levelName);
#if ROTU || ALLGAMES_SUPPORT
            sprintf(healthReward, "%s.%s.HealthReward", NPCName, levelName);
#endif

            NPCAwardXP[npc][level].normal = xIniGetInt(ini, normal, 0);
            NPCAwardXP[npc][level].below = xIniGetInt(ini, below, 0);
            NPCAwardXP[npc][level].above = xIniGetInt(ini, above, 0);
#if ROTU || ALLGAMES_SUPPORT
            NPCAwardXP[npc][level].healthReward = xIniGetInt(ini, healthReward, 5);
#endif
        }

        sprintf(low, "%s.threshold.low", levelName);
        sprintf(high, "%s.threshold.high", levelName);

        thresholdPointsRange[level].low = xIniGetInt(ini, low, 0);
        thresholdPointsRange[level].high = xIniGetInt(ini, high, 0);

        sprintf(bonus, "%s.bonus", levelName);

        missionCompleteBonus[level] = xIniGetInt(ini, bonus, 0);
    }

    for (S32 i = 0; i < MAX_UPGRADES; i++) {
        sprintf(upgrade, "Upgrade%d", i + 1);
        upgrades[i] = xIniGetInt(ini, upgrade, 0);
    }
}

void zEconomics::CalcLastUpgradeValue()
{
    lastUpgradeValue = 0;
    for (S32 i = 0; i < MAX_UPGRADES; i++) {
        lastUpgradeValue += upgrades[i];
    }
}

S32 zEconomics::GetPointsToUpgrade(S32 curPoints)
{
    S32 points = 0;
    S32 i = 0;

    while (points <= curPoints && i < MAX_UPGRADES) {
        points += upgrades[i];
        i++;
    }

    return points - curPoints;
}

S32 zEconomics::GetUpgradesEarned(S32 expPoints)
{
    S32 points = 0;
    S32 earnedUpgrades = 0;

    for (S32 i = 0; i < MAX_UPGRADES; i++) {
#if RAT
        if (points + upgrades[i] > expPoints)
#else
        if (upgrades[i] == 0 || points + upgrades[i] > expPoints)
#endif
            break;
        points += upgrades[i];
        earnedUpgrades++;
    }

    return earnedUpgrades;
}

#if ROTU || ALLGAMES_SUPPORT // ADDED (evilengine, --allgames): Rise of the Underminer's code uses these
void zEconomics::GivePlayerXPFromNPC(S32 NPCtype, xEnt* owner, xEnt* killer)
{
    S32 level, currentExp, expPoints, low, high;
    SplitXP splitXP;

    level = GetLevelNumber();

    if (killer && killer->baseType == eBaseTypePlayer) {
        currentExp = ((zCommonPlayer*)killer)->GetExperiencePoints();
        low = thresholdPointsRange[level].low;
        high = thresholdPointsRange[level].high;

        if (currentExp < low) {
            expPoints = NPCAwardXP[NPCtype][level].below;
        } else if (currentExp <= high) {
            expPoints = NPCAwardXP[NPCtype][level].normal;
        } else {
            expPoints = NPCAwardXP[NPCtype][level].above;
        }

        if (gCheats.makeEasier) {
            expPoints *= 2;
        } else if (gCheats.makeHarder) {
            expPoints = 0.5f * expPoints + 0.5f;
        }

        S32 deathType = -1;

        switch (((zNPC::zNPCCommon*)owner)->GetNPCType()) {
        case eNPCType_Humanoid:
        case eNPCType_Driller:
        case eNPCType_Shooter:
        case eNPCType_Bomber:
        case eNPCType_Enforcer:
            deathType = ((zNPC::npc_death*)((zNPC::zNPCCommon*)owner)->manager.getDeathBehavior())->GetDeathType();
            break;

        case eNPCType_RobotTank:
            deathType = 3;
            break;
        }

        switch (deathType) {
        case 1:
        case 2:
            if (killer == CURPLAYERS.GetMrI()) {
                splitXP = eSplitXP;
            } else {
                splitXP = eNoSplitXP;
            }
            break;

        case 3:
            splitXP = eSplitXP;
            break;

        case 4:
            splitXP = eNoSplitXP;
            break;

        default:
            splitXP = eNoSplitXP;
            break;
        }
    } else {
        expPoints = NPCAwardXP[NPCtype][level].normal;
        splitXP = eSplitXP;
    }

    if (expPoints) {
        xVec3 loc = { owner->frame->mat.pos.x, owner->frame->mat.pos.y, owner->frame->mat.pos.z };
        zPickup::SpawnExtra(HASH_IncrediPower1, eExperience, loc, killer, eFlyToHUD, expPoints, splitXP);
    }
}

void zEconomics::GivePlayersHealthFromNPC(S32 NPCtype, xEnt* owner)
{
    struct
    {
        // GUESSED NAMES
        S32 available;
        zPlayer* player;
        S32 health;
        S32 hitPoints;

        void Init(S32 index)
        {
            player = CURPLAYERS[index];
            zCombat* combat = player->GetCombat();
            hitPoints = combat->currentHitPoints;
            health = 0;
            available = player->Get_defeated() ? 0 : combat->maximumHitPoints - combat->currentHitPoints;
#if RAT && ALLGAMES_SUPPORT
            if (index >= CURPLAYERS.size()) {
                available = 0; // ADDED (evilengine, --allgames): one player here; CURPLAYERS[1] is that one again
            }
#endif
#line 225
        }

        S32 AccumulateHealth(S32 amount)
        {
            S32 given = MIN(amount, available - health);
            health += given;
            hitPoints += given;
            return given;
        }

        void SendHealthToPlayer(xEnt* owner)
        {
            if (health > 0) {
                zPickup::GenerateExtra(HASH_Health1, eHealth, owner->frame->mat.pos, health, player);
            }
        }
    } players[PLAYER_COUNT];

    S32 health = NPCAwardXP[NPCtype][GetLevelNumber()].healthReward;

    if (gCheats.makeEasier) {
        health *= 2;
    }

    players[0].Init(0);
    players[1].Init(1);

    S32 remaining = health;
    remaining -= players[0].AccumulateHealth(health >> 2);
    remaining -= players[1].AccumulateHealth(health >> 2);

#if RAT && ALLGAMES_SUPPORT
    for (S32 i = 0; i < 2; i++) { // ADDED (evilengine, --allgames): Ratatouille's PLAYER_COUNT counts its player kinds
#else
#line 256
    for (S32 i = 0; i < PLAYER_COUNT; i++) {
#endif
#line 257
        S32 diff = players[1 - i].hitPoints - players[i].hitPoints;
        if (diff > 0) {
            remaining -= players[i].AccumulateHealth(MIN(diff, remaining));
            break;
        }
    }

    remaining -= players[0].AccumulateHealth(remaining >> 1);
    remaining -= players[1].AccumulateHealth(remaining);
    remaining -= players[0].AccumulateHealth(remaining);

    players[0].SendHealthToPlayer(owner);
    players[1].SendHealthToPlayer(owner);
}
#endif
#line 272

S32 zEconomics::GetLevelCompletionBonus()
{
    S32 level = GetLevelNumber();

    return missionCompleteBonus[level];
}

void zEconomics::GiveLevelCompletionBonus()
{
#if RAT
    return;
#endif

    S32 level = GetLevelNumber();
    S32 expBonus = missionCompleteBonus[level];
    S32 expBonusToGive;
#if RAT
    xASSERT(CURPLAYERS.size() == 1);
    S32 currentExp = ((zCommonPlayer*)CURPLAYERS[0])->GetExperiencePoints();
#else
    S32 currentExp = ((zCommonPlayer*)CURPLAYERS.GetMrI())->GetExperiencePoints();
#endif
    if (currentExp + expBonus > lastUpgradeValue) {
        expBonusToGive = lastUpgradeValue - currentExp;
    } else {
        expBonusToGive = expBonus;
    }
#if RAT
    ((zCommonPlayer*)CURPLAYERS[0])->GiveExperiencePoints(expBonusToGive);
#else
    ((zCommonPlayer*)CURPLAYERS.GetMrI())->GiveExperiencePoints(expBonusToGive);

    currentExp = ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetExperiencePoints();
    if (currentExp + expBonus > lastUpgradeValue) {
        expBonusToGive = lastUpgradeValue - currentExp;
    } else {
        expBonusToGive = expBonus;
    }
    ((zCommonPlayer*)CURPLAYERS.GetFrozone())->GiveExperiencePoints(expBonusToGive);
#endif
}

void zEconomics::GiveComboPoints(S32 enemyKilledCombo, zPlayer* player, xVec3)
{
    S32 level, currentExp, expPoints, low, high;

    return;

    level = GetLevelNumber();
    currentExp = ((zCommonPlayer*)player)->GetExperiencePoints();
    low = thresholdPointsRange[level].low;
    high = thresholdPointsRange[level].high;

    xASSERT(enemyKilledCombo >= 0 && enemyKilledCombo < MAX_COMBOS);

    if (currentExp < low) {
        expPoints = NPCCombo[enemyKilledCombo].below;
    } else if (currentExp > high) {
        expPoints = NPCCombo[enemyKilledCombo].above;
    } else {
        expPoints = NPCCombo[enemyKilledCombo].normal;
    }

    {
        S32 currentExp = ((zCommonPlayer*)player)->GetExperiencePoints();
        if (currentExp + expPoints > lastUpgradeValue) {
            expPoints = lastUpgradeValue - currentExp;
        }
        ((zCommonPlayer*)player)->GiveExperiencePoints(expPoints);
    }
}

const char* zEconomics::GetLevelName(S32 level)
{
    const char* name;

    switch (level) {
    case 0:
        name = "UT";
        break;

    case 1:
        name = "DD";
        break;

    case 2:
        name = "MT";
        break;

    case 3:
        name = "BB";
        break;

    case 4:
        name = "B1";
        break;

    case 5:
        name = "MM";
        break;

    case 6:
        name = "RF";
        break;

    case 7:
        name = "B2";
        break;

    case 8:
        name = "UW";
        break;

    case 9:
        name = "CC";
        break;

    case 10:
        name = "B3";
        break;

    case 11:
        name = "A1";
        break;

    case 12:
        name = "A2";
        break;

    case 13:
        name = "A3";
        break;

    default:
        name = "??";
        break;
    }

    return name;
}

const char* zEconomics::GetNPCName(S32 npc)
{
    const char* name;

    switch (npc) {
#if ROTU
    case eNPCType_Humanoid:
        name = "moleman";
        break;

    case eNPCType_Rat:
        name = "rat";
        break;

    case eNPCType_Chicken:
        name = "chicken";
        break;

    case eNPCType_Driller:
        name = "driller";
        break;

    case eNPCType_Shooter:
        name = "grubbot";
        break;

    case eNPCType_Bomber:
        name = "excavator";
        break;

    case eNPCType_RobotTank:
        name = "warkerbot";
        break;

    case eNPCType_Enforcer:
        name = "enforcer";
        break;

    case eNPCType_Scientist:
        name = "scientist";
        break;

    case eNPCType_BossUnderminerDrill:
        name = "boss";
        break;

    case eNPCType_BossUnderminerUM:
        name = "boss";
        break;
#endif

    default:
        name = "??";
        break;
    }

    return name;
}

S32 zEconomics::GetLevelNumber()
{
    S32 level;
    U32 sceneID = globals.sceneCur->sceneID >> 16;

    switch (sceneID) {
    case IDTAG(0, 0, 'U', 'T'):
        level = 0;
        break;

    case IDTAG(0, 0, 'D', 'D'):
        level = 1;
        break;

    case IDTAG(0, 0, 'M', 'T'):
        level = 2;
        break;

    case IDTAG(0, 0, 'B', 'B'):
        level = 3;
        break;

    case IDTAG(0, 0, 'B', '1'):
        level = 4;
        break;

    case IDTAG(0, 0, 'M', 'M'):
        level = 5;
        break;

    case IDTAG(0, 0, 'R', 'F'):
        level = 6;
        break;

    case IDTAG(0, 0, 'B', '2'):
        level = 7;
        break;

    case IDTAG(0, 0, 'U', 'W'):
        level = 8;
        break;

    case IDTAG(0, 0, 'C', 'C'):
        level = 9;
        break;

    case IDTAG(0, 0, 'B', '3'):
        level = 10;
        break;

    case IDTAG(0, 0, 'A', '1'):
        level = 11;
        break;

    case IDTAG(0, 0, 'A', '2'):
        level = 12;
        break;

    case IDTAG(0, 0, 'A', '3'):
        level = 13;
        break;

    default:
        level = 14;
        break;
    }

    return level;
}

#if DEBUG || RELEASE
S32 zEconomics::GetTotalPoints2UpgradeLevel(S32 level)
{
    xASSERT_L(468, level <= MAX_UPGRADES);

    S32 count = 0;

    for (S32 i = 0; i < level; i++)
        count += upgrades[i];

    return count;
}
#endif
