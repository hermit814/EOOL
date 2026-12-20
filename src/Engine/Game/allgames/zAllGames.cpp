#include "xCommon.h"
#include "allgames/zAllGames.h"

#if ALLGAMES_SUPPORT

#include "xAnim.h"
#include "zGlobals.h"
#include "zICompLogic.h"
#include "zNPCMgr.h"
#include "zNPCMgrpv.h"
#include "zNPCTypes.h"
#include "zConfiguration.h"
#include "xString.h"
#include "zPlayer.h"
#include "zPlayerContainer.h"
#include "allgames/in2/zIN2MrIncrediblePlayer.h"
#include "allgames/in2/zIN2FrozonePlayer.h"
#include "xMath.h"
#include "zCam.h"
#include "zEntTrigger.h"
#include "zGame.h"
#include "zGameState.h"
#include "zMeshPosition.h"
#include "zPad.h"
#include "zPlayerInput.h"
#include "zEconomics.h"
#include "in2/zUICustomHUD.h"
#if CRASH_SUPPORT
#include "crash/cGool.h"
#include "crash/zGoolObject.h"
#endif
#include <stdio.h>

namespace
{
struct BrainInfo
{
    const char* name;
    eBrainType brain;
    bool player;
};

const BrainInfo sBrains[] = {
#define ALLGAMES_BRAIN(name, brain, player) { name, brain, player },
#include "allgames/zAllGamesBrains.h"
#undef ALLGAMES_BRAIN
};

// Rise of the Underminer's players, on its player layer (allgames/in2)
zPlayer* CreateMrIncredible()
{
    return xMEMNEW(eMemMgrTag_Player) in2::zMrIncrediblePlayer;
}

zPlayer* CreateFrozone()
{
    return xMEMNEW(eMemMgrTag_Player) in2::zFrozonePlayer;
}

// A ported brain's code. Filled in as each game's players and NPCs are ported (docs/allgames.md).
struct PortedBrain
{
    eBrainType brain;
    void (*createAnimTable)(xAnimTable* table); // NPCs: adds the brain's states to a new table
    zPlayer* (*createPlayer)();                 // players: a new player of this brain
};

const PortedBrain sPorted[] = {
    { eBrainType_ROTU_Player_MrIncredibleOldFit, NULL, CreateMrIncredible },
    { eBrainType_ROTU_Player_Frozone, NULL, CreateFrozone },
    { eBrainType_Unknown, NULL, NULL }
};

// Rise of the Underminer's NPCs: its IN2 NPC types, run by the IN2 NPC manager Ratatouille already has (zNPCMgr)
struct IN2Brain
{
    eBrainType brain;
    en_npctyp type;
};

const IN2Brain sIN2Brains[] = {
    { eBrainType_ROTU_NPC_Humanoid, NPC_TYPE_HUMANOID },
    { eBrainType_ROTU_NPC_Rat, NPC_TYPE_RAT },
    { eBrainType_ROTU_NPC_Chicken, NPC_TYPE_CHICKEN },
    { eBrainType_ROTU_NPC_Driller, NPC_TYPE_DRILLER },
    { eBrainType_ROTU_NPC_Shooter, NPC_TYPE_SHOOTER },
    { eBrainType_ROTU_NPC_Bomber, NPC_TYPE_BOMBER },
    { eBrainType_ROTU_NPC_RobotTank, NPC_TYPE_ROBOTTANK },
    { eBrainType_ROTU_NPC_Enforcer, NPC_TYPE_ENFORCER },
    { eBrainType_ROTU_NPC_Scientist, NPC_TYPE_SCIENTIST },
    { eBrainType_ROTU_NPC_BossUnderminerDrill, NPC_TYPE_BOSSUNDERMINERDRILL },
    { eBrainType_ROTU_NPC_BossUnderminerUM, NPC_TYPE_BOSSUNDERMINERUM }
};

const BrainInfo* FindBrain(eBrainType brain)
{
    for (U32 i = 0; i < sizeof(sBrains) / sizeof(sBrains[0]); i++) {
        if (sBrains[i].brain == brain) {
            return &sBrains[i];
        }
    }
    return NULL;
}

const PortedBrain* FindPorted(eBrainType brain)
{
    for (U32 i = 0; i < sizeof(sPorted) / sizeof(sPorted[0]); i++) {
        if (sPorted[i].brain == brain && brain != eBrainType_Unknown) {
            return &sPorted[i];
        }
    }
    return NULL;
}

// Each unported brain is reported once per run
U8 sReported[eBrainType_IN1_End];

void ReportUnported(eBrainType brain, const char* what)
{
    if (brain < 0 || brain >= eBrainType_IN1_End || sReported[brain]) {
        return;
    }
    sReported[brain] = 1;
    OSReport("allgames: %s's %s isn't ported yet (%s game); it loads without one\n", zAllGames_BrainName(brain), what,
             zAllGames_BrainGame(brain) == eAllGamesGame_ROTU ? "Rise of the Underminer" : "The Incredibles");
}
} // namespace

eAllGamesGame zAllGames_BrainGame(eBrainType brain)
{
#if CRASH_SUPPORT
    if (brain == eBrainType_Crash_Player) {
        return eAllGamesGame_Crash;
    }
#endif
    if (brain >= eBrainType_ROTU_First && brain < eBrainType_ROTU_End) {
        return eAllGamesGame_ROTU;
    }
    if (brain >= eBrainType_IN1_First && brain < eBrainType_IN1_End) {
        return eAllGamesGame_IN1;
    }
    return eAllGamesGame_RAT;
}

bool zAllGames_IsPlayerBrain(eBrainType brain)
{
    const BrainInfo* info = FindBrain(brain);
    return info && info->player;
}

S32 zAllGames_IN2NPCType(eBrainType brain)
{
    for (U32 i = 0; i < sizeof(sIN2Brains) / sizeof(sIN2Brains[0]); i++) {
        if (sIN2Brains[i].brain == brain) {
            return sIN2Brains[i].type;
        }
    }
    return NPC_TYPE_UNKNOWN;
}

bool zAllGames_IsPorted(eBrainType brain)
{
    return FindPorted(brain) != NULL || zAllGames_IN2NPCType(brain) != NPC_TYPE_UNKNOWN;
}

const char* zAllGames_BrainName(eBrainType brain)
{
#if CRASH_SUPPORT
    if (brain == eBrainType_Crash_Player) {
        return "PLAYER_TYPE_CRASH";
    }
#endif
    const BrainInfo* info = FindBrain(brain);
    return info ? info->name : "NPC_TYPE_UNKNOWN";
}

xAnimTable* zAllGames_CreateAnimTable(eBrainType brain)
{
    zAllGames_Trace("allgames: anim table for %s\n", zAllGames_BrainName(brain));
    S32 in2Type = zAllGames_IN2NPCType(brain);
    if (in2Type != NPC_TYPE_UNKNOWN) {
        // as Rise of the Underminer's ATBL_Read does
        xAnimTable* in2Table = zNPCMgrSelf()->CreateAnimTable((en_npctyp)in2Type);
        if (in2Table) {
            return in2Table;
        }
    }

    xAnimTable* table = xAnimTableNew(zAllGames_BrainName(brain), 0x2b);
    const PortedBrain* ported = FindPorted(brain);

    if (ported && ported->createAnimTable) {
        ported->createAnimTable(table);
    } else {
        // the plain table every Ratatouille brain without one of its own gets
        zICompLogic::CreateAnimTable(table);
        ReportUnported(brain, zAllGames_IsPlayerBrain(brain) ? "player" : "NPC");
    }
    return table;
}

xAnimTable* zAllGames_CreatePlayerAnimTable(zPlayer* player)
{
    in2::zPlayer* rotu = in2::AsPlayer(player);
    xAnimTable* table = rotu ? rotu->CreateAnimTable() : player->CreateAnimTable();
    S32 states = 0, transitions = 0;
    if (table) {
        for (xAnimState* st = table->StateList; st; st = st->Next) {
            states++;
        }
        for (xAnimTransition* tr = table->TransitionList; tr; tr = tr->Next) {
            transitions++;
        }
    }
    zAllGames_Trace("allgames: anim table for player %s: %d states, %d transitions\n",
                    zAllGames_BrainName((eBrainType)player->brain_id), states, transitions);
    return table;
}

zPlayer* zAllGames_CreatePlayer(eBrainType brain)
{
    const PortedBrain* ported = FindPorted(brain);
    zPlayer* player;

    if (!ported || !ported->createPlayer) {
        ReportUnported(brain, "player");
        return NULL;
    }
    player = ported->createPlayer();
    zAllGames_Trace("allgames: made player %s\n", zAllGames_BrainName(brain));
    if (player) {
        CURPLAYERS.PushBack(player);
        player->brain_id = brain;
        player->index = CURPLAYERS.size() - 1;
    }
    return player;
}

void zAllGames_SetPlayerModel(zPlayer* player, xEntAsset* asset)
{
    PLAYER_ENUM which;
    switch (player->brain_id) {
    case eBrainType_ROTU_Player_MrIncredibleOldFit:
        which = MR_INCREDIBLE_OLD_FIT;
        break;
    case eBrainType_ROTU_Player_Frozone:
        which = FROZONE;
        break;
#if CRASH_SUPPORT
    case eBrainType_Crash_Player:
        // the GOOL object is what's drawn: the stand-in gets an invisible model of its own (zCrashPlayer::Init)
        asset->modelInfoID = 0;
        player->SetLorezModelID(0);
        return;
#endif
    default:
        return;
    }
    U32 tag = zConfig_getPlayerTagFromEnum(which);
    asset->modelInfoID = xStrHash(zConfig_getPlayerModelInfoString(tag, 0));
    player->SetLorezModelID(zConfig_getPlayerLorezModelID(tag));
}

namespace
{
zPlayer* FindPlayer(eBrainType brain)
{
    for (S32 i = 0; i < (S32)CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i] && CURPLAYERS[i]->brain_id == brain) {
            return CURPLAYERS[i];
        }
    }
    return NULL;
}
} // namespace

// Rise of the Underminer's NPCs look for its two players
bool zPlayer::IsUsingRightHUD()
{
    in2::zPlayer* player = in2::AsPlayer(this);
    if (player) {
        return player->IsUsingRightHUD();
    }
    return this != CURPLAYERS.GetMrI();
}

zPlayer* zPlayerContainer::GetMrI()
{
    zPlayer* player = FindPlayer(eBrainType_ROTU_Player_MrIncredibleOldFit);
    return player ? player : (size() > 0 ? (*this)[0] : NULL);
}

zPlayer* zPlayerContainer::GetFrozone()
{
    zPlayer* player = FindPlayer(eBrainType_ROTU_Player_Frozone);
    if (player) {
        return player;
    }
    return size() > 1 ? (*this)[1] : (size() > 0 ? (*this)[0] : NULL);
}

// The other of two players (Rise of the Underminer's zPlayer::GetOtherPlayer); itself when it's the only one
zPlayer* zPlayer::GetOtherPlayer() const
{
    // Rise of the Underminer's players: the other of the two, wherever they are among the scene's players
    if (in2::AsPlayer(const_cast<zPlayer*>(this))) {
        zPlayer* partner = in2::GetPartner(this);
        if (partner) {
            return partner;
        }
    }
    S32 other = index == 0;
    return other < (S32)CURPLAYERS.size() ? CURPLAYERS[other] : (zPlayer*)this;
}

// As in Rise of the Underminer (zVar.cpp), for its players in the scene; a scene without that player answers 0
U32 zAllGames_ROTUUpgradeLevel(eBrainType player, eAllGamesUpgrade upgrade)
{
    static const zCommonPlayerUpgradeType types[] = {
        ezCommonPlayerUpgradeType_Melee, ezCommonPlayerUpgradeType_AirMelee, ezCommonPlayerUpgradeType_Distance,
        ezCommonPlayerUpgradeType_Health, ezCommonPlayerUpgradeType_NukeCnt
    };
    in2::zPlayer* p = in2::AsPlayer(FindPlayer(player));
    return p ? static_cast<in2::zCommonPlayer*>(p)->GetUpgradeLevel(types[upgrade]) : 0;
}

void zAllGames_ROTUSetFrozenThrowDamage(U32 enable)
{
    in2::zPlayer* player = in2::AsPlayer(FindPlayer(eBrainType_ROTU_Player_MrIncredibleOldFit));
    if (player) {
        static_cast<in2::zMrIncrediblePlayer*>(player)->SetFrozenThrowDamage(enable);
    }
}

bool zAllGames_ROTUSuperSlamming(zPlayer* player)
{
    in2::zPlayer* mri = in2::AsPlayer(FindPlayer(eBrainType_ROTU_Player_MrIncredibleOldFit));
    return mri && player == mri && static_cast<in2::zMrIncrediblePlayer*>(mri)->SuperSlamming();
}

bool zAllGames_ROTUTextWanted()
{
    return FindPlayer(eBrainType_ROTU_Player_MrIncredibleOldFit) || FindPlayer(eBrainType_ROTU_Player_Frozone);
}

// As Rise of the Underminer's var_text_Experience0 and the rest (zVar.cpp), with Mr. Incredible as 0 and Frozone as
// 1 (its UpgradePoints0 and 1 read CURPLAYERS[0] and [1], which were them there; here the party reorders CURPLAYERS)
const char* zAllGames_ROTUVarText(eAllGamesText text)
{
    static char buffer[6][10];
    char* out = buffer[text];
    bool frozone = text == eAllGamesText_Experience1 || text == eAllGamesText_XPtoUpgrade1 ||
                   text == eAllGamesText_UpgradePoints1;
    zCommonPlayer* player =
        (zCommonPlayer*)FindPlayer(frozone ? eBrainType_ROTU_Player_Frozone : eBrainType_ROTU_Player_MrIncredibleOldFit);
    in2::zUICustomHUDManager* hud = in2::pUICustomHUDManager;
    bool fullUpgraded = hud && (frozone ? hud->IsFROFullUpgraded() : hud->IsMRIFullUpgraded());

    if (!player) {
        sprintf(out, "0");
        return out;
    }

    switch (text) {
    case eAllGamesText_Experience0:
    case eAllGamesText_Experience1:
        sprintf(out, "%d", fullUpgraded ? MAX_EXP_POINTS : player->GetExperiencePoints());
        break;
    case eAllGamesText_XPtoUpgrade0:
    case eAllGamesText_XPtoUpgrade1:
        sprintf(out, "%d", fullUpgraded ? 0 : player->GetExperiencePointsToUpgrade());
        break;
    default:
        if (hud && (frozone ? hud->GetFROMasterCheat() : hud->GetMRIMasterCheat())) {
            sprintf(out, "0");
        } else {
            sprintf(out, "%d", player->GetAvailableUpgradePoints());
        }
        break;
    }
    return out;
}

U32 zAllGames_ROTUIsAI(eBrainType player)
{
    zPlayer* p = FindPlayer(player);
    return p && !p->Get_humanPlayer();
}

// The helper AI's state: the first of Rise of the Underminer's players that isn't human controlled
eAllGamesHelper zAllGames_ROTUHelperState()
{
    for (S32 i = 0; i < (S32)CURPLAYERS.size(); i++) {
        in2::zPlayer* p = in2::AsPlayer(CURPLAYERS[i]);
        if (p && !p->Get_humanPlayer()) {
            switch (p->GetHelperAI().GetCurrentState()) {
            case in2::zHelperAIState::eHelperAIState_Follow:
                return eAllGamesHelper_Follow;
            case in2::zHelperAIState::eHelperAIState_CloseFollow:
                return eAllGamesHelper_CloseFollow;
            case in2::zHelperAIState::eHelperAIState_Guard:
                return eAllGamesHelper_Guard;
            default:
                return eAllGamesHelper_None;
            }
        }
    }
    return eAllGamesHelper_None;
}

S32 zAllGames_HumanPlayerCount()
{
    S32 count = 0;
    for (S32 i = 0; i < (S32)CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i] && CURPLAYERS[i]->Get_humanPlayer()) {
            count++;
        }
    }
    return count;
}

zAllGamesN100FState gAllGamesN100F;

void zAllGames_N100FNewGame()
{
    memset(&gAllGamesN100F, 0, sizeof(gAllGamesN100F));
}

// ---------------------------------------------------------------------------------------------------------------------
// The party: one person plays every one of the scene's players, one at a time (see zAllGames.h)
// ---------------------------------------------------------------------------------------------------------------------

namespace
{
const F32 PARTY_FOLLOW_START = 3.5f;    // a follower sets off when the leader is this far away (2D)...
const F32 PARTY_FOLLOW_STOP = 2.0f;     // ...and stops this close
const F32 PARTY_JUMP_HEIGHT = 1.0f;     // a follower jumps when the leader is this much higher and close
const F32 PARTY_JUMP_HOLD = 0.35f;      // how long it holds jump
const F32 PARTY_STUCK_TIME = 0.6f;      // a follower that gets no closer for this long jumps
const F32 PARTY_STRAGGLER_DIST = 25.0f; // a follower this far from the leader...
const F32 PARTY_STRAGGLER_FALL = 10.0f; // ...or this far below it...
const F32 PARTY_STRAGGLER_TIME = 1.5f;  // ...for this long is brought back to the leader
const F32 PARTY_SWITCH_DELAY = 0.3f;    // between switches
const F32 PARTY_START_DIST = 6.0f;      // at the start, a follower further than this from the leader joins it at once

struct PartyFollower
{
    zPlayer* player;
    F32 stragglerTimer;
    F32 stuckTimer;
    F32 stuckDist;
    F32 jumpTimer;     // > 0: holding jump
    F32 jumpCooldown;
    bool moving;
};

bool sPartyActive;
zPlayer* sPartyLeader;
zPad* sPartyPad; // the person's pad, which the leader holds
S32 sPartyCount;
zPlayer* sPartyOrder[MAX_PLAYERS_PER_SCENE];  // the order D-pad up goes through
zPlayer* sPartyLoaded[MAX_PLAYERS_PER_SCENE]; // CURPLAYERS as loaded (zGameInitPlayer matches them to PLYR assets)
PartyFollower sPartyFollowers[MAX_PLAYERS_PER_SCENE];
F32 sPartySwitchTimer;
bool sPartyJustStarted; // the followers join the leader on the party's first frame
zMeshPosition sPartyLeaderMeshPos;      // the leader's position on the navigation mesh, when it isn't one of Rise of
zMeshPosition sPartyLeaderValidMeshPos; // the Underminer's players (whose helper AI follows it there)

// D-pad up goes Ratatouille's players first, then Mr. Incredible, Frozone, then the rest, each in loading order
S32 PartyRank(const zPlayer* player)
{
    switch (zAllGames_BrainGame((eBrainType)player->brain_id)) {
    case eAllGamesGame_RAT:
        return 0;
    case eAllGamesGame_ROTU:
        return player->brain_id == eBrainType_ROTU_Player_MrIncredibleOldFit ? 1 :
               player->brain_id == eBrainType_ROTU_Player_Frozone ? 2 : 3;
#if CRASH_SUPPORT
    case eAllGamesGame_Crash:
        return 4; // Crash comes last
#endif
    default:
        return 3;
    }
}

PartyFollower* PartyFollowerOf(const zPlayer* player)
{
    for (S32 i = 0; i < sPartyCount; i++) {
        if (sPartyFollowers[i].player == player) {
            return &sPartyFollowers[i];
        }
    }
    return NULL;
}

void PartyMakeFollower(zPlayer* player)
{
    in2::zPlayer* rotu = in2::AsPlayer(player);
    if (rotu) {
        if (rotu->GetPad() == sPartyPad) {
            rotu->TakePad();
        }
        if (rotu->Get_humanPlayer() || rotu->IsHumanControlled()) {
            rotu->MakeAIPlayer(); // Rise of the Underminer's helper AI
        }
    } else {
        if (player->GetPad() == sPartyPad) {
            player->SetPad(NULL);
        }
        player->GetPlayerInput().SetHumanControl(false, NULL, NULL); // zAllGames_PartyFollowInput
        player->Set_humanPlayer(false);
    }
    player->Set_cameraFocus(false);

    PartyFollower* f = PartyFollowerOf(player);
    if (f) {
        f->stragglerTimer = 0.0f;
        f->stuckTimer = 0.0f;
        f->stuckDist = HUGE;
        f->jumpTimer = 0.0f;
        f->jumpCooldown = 0.5f;
        f->moving = false;
    }
}

void PartyMakeLeader(zPlayer* player)
{
    in2::zPlayer* rotu = in2::AsPlayer(player);
    if (rotu) {
        // MakeHumanPlayer releases the pad the player has before taking the new one: not the person's own
        rotu->MakeHumanPlayer(rotu->GetPad() == sPartyPad ? NULL : sPartyPad, false);
        if (rotu->GetPad() != sPartyPad || !rotu->IsHumanControlled()) {
            rotu->SetHumanController(sPartyPad);
        }
    } else {
        player->SetPad(sPartyPad);
        player->GetPlayerInput().SetHumanControl(true, sPartyPad, NULL);
        player->Set_humanPlayer(true);
    }
    player->Set_cameraFocus(true);
}

void PartySetLeader(zPlayer* leader)
{
    S32 at = 0;
    for (S32 i = 0; i < sPartyCount; i++) {
        if (sPartyOrder[i] == leader) {
            at = i;
        } else {
            PartyMakeFollower(sPartyOrder[i]);
        }
    }
    PartyMakeLeader(leader);

    // The leader goes first in CURPLAYERS, where Ratatouille's camera and code look for the player; the followers
    // after it, in switching order
    zPlayer* order[MAX_PLAYERS_PER_SCENE];
    for (S32 i = 0; i < sPartyCount; i++) {
        order[i] = sPartyOrder[(at + i) % sPartyCount];
    }
    CURPLAYERS.AllGamesReorder(order, sPartyCount);

    sPartyLeader = leader;
    sPartyLeaderMeshPos.Invalidate();
    sPartyLeaderValidMeshPos.Invalidate();
    zAllGames_Trace("allgames: party leader is now %s\n", zAllGames_BrainName((eBrainType)leader->brain_id));
}

bool PartyCanSwitchFrom(zPlayer* player)
{
    if (player->Get_defeated() || !player->IsControlOn()) {
        return false;
    }
    in2::zPlayer* rotu = in2::AsPlayer(player);
    return !rotu || rotu->IsOkToSwitchPlayers();
}

bool PartyCanSwitchTo(zPlayer* player)
{
    if (player->Get_defeated()) {
        return false;
    }
#if CRASH_SUPPORT
    if (zAllGames_IsCrashPlayer(player) && !zGoolObject_CrashAlive()) {
        return false; // he's down
    }
#endif
    in2::zPlayer* rotu = in2::AsPlayer(player);
    return !rotu || rotu->IsOkToSwitchPlayers();
}

// Puts a follower down behind the leader
void PartyBringBack(zPlayer* player, S32 slot)
{
    const xMat4x3& lead = sPartyLeader->frame->mat;
    xVec3 pos;
    F32 side = (slot & 1) ? 1.0f : -1.0f;
    pos.x = lead.pos.x - 1.5f * lead.at.x + side * lead.right.x;
    pos.y = lead.pos.y + 0.1f;
    pos.z = lead.pos.z - 1.5f * lead.at.z + side * lead.right.z;

    in2::zPlayer* rotu = in2::AsPlayer(player);
    if (rotu) {
        rotu->AllGamesTeleportTo(pos);
    } else {
        player->frame->mat.pos = pos;
        xMat4x3Copy(&player->frame->oldmat, &player->frame->mat);
        xMat4x3Copy((xMat4x3*)player->model->Mat, &player->frame->mat);
    }
    zAllGames_Trace("allgames: party: %s brought back to the leader\n", zAllGames_BrainName((eBrainType)player->brain_id));
}

void PartyUpdateLeaderMeshPos()
{
    if (in2::AsPlayer(sPartyLeader)) {
        return; // keeps its own
    }
    const xVec3& pos = sPartyLeader->frame->mat.pos;
    if (sPartyLeaderMeshPos.Valid() && sPartyLeaderMeshPos.IsMeshEnabled()) {
        sPartyLeaderMeshPos.UpdatePositionAutoY(pos, ePlayerJumpVolume);
    } else {
        sPartyLeaderMeshPos.FindAnyValidAutoY(pos, ePlayerJumpVolume, false);
    }
    if (sPartyLeaderMeshPos.Valid()) {
        sPartyLeaderValidMeshPos = sPartyLeaderMeshPos;
    } else if (!sPartyLeaderValidMeshPos.IsMeshEnabled()) {
        sPartyLeaderValidMeshPos.Invalidate();
    }
}
} // namespace

void zPlayerContainer::AllGamesReorder(zPlayer* const* order, S32 count)
{
    if (count != numPlayers) {
        return;
    }
    for (S32 i = 0; i < count; i++) {
        playerArray[i] = order[i];
        playerArray[i]->index = i;
    }
}

bool zAllGames_PartyWanted()
{
    if (CURPLAYERS.size() < 2) {
        return false;
    }
    for (S32 i = 0; i < (S32)CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i] && zAllGames_IsForeignBrain((eBrainType)CURPLAYERS[i]->brain_id)) {
            return true;
        }
    }
    return false;
}

bool zAllGames_PartyActive()
{
    return sPartyActive;
}

zPlayer* zAllGames_PartyLeader()
{
    return sPartyActive ? sPartyLeader : NULL;
}

bool zAllGames_IsPartyLeader(const zPlayer* player)
{
    return sPartyActive && player == sPartyLeader;
}

void zAllGames_PartyStart()
{
    sPartyActive = false;
    sPartyLeader = NULL;
    sPartyCount = 0;
    if (!zAllGames_PartyWanted()) {
        return;
    }

    S32 count = CURPLAYERS.size();
    for (S32 i = 0; i < count; i++) {
        sPartyLoaded[i] = CURPLAYERS[i];
    }

    // Switching order: by rank, then loading order
    S32 n = 0;
    for (S32 rank = 0; rank <= 4; rank++) {
        for (S32 i = 0; i < count; i++) {
            if (PartyRank(sPartyLoaded[i]) == rank) {
                sPartyOrder[n++] = sPartyLoaded[i];
            }
        }
    }
    sPartyCount = n;
    for (S32 i = 0; i < n; i++) {
        memset(&sPartyFollowers[i], 0, sizeof(PartyFollower));
        sPartyFollowers[i].player = sPartyOrder[i];
        sPartyFollowers[i].stuckDist = HUGE;
    }

    // The scene's first player leads, with the pad it took
    zPlayer* leader = CURPLAYERS[0];
    sPartyPad = leader->GetPad();
    for (S32 i = 0; !sPartyPad && i < count; i++) {
        if (CURPLAYERS[i]->Get_humanPlayer()) {
            sPartyPad = CURPLAYERS[i]->GetPad();
        }
    }
    if (!sPartyPad) {
        zAllGames_Trace("allgames: party: no player has a pad, so there's no party\n");
        sPartyCount = 0;
        return;
    }

    sPartyActive = true;
    sPartyJustStarted = true;
    sPartySwitchTimer = PARTY_SWITCH_DELAY;
    PartySetLeader(leader);
    zAllGames_Trace("allgames: party of %d started; D-pad up switches\n", sPartyCount);
}

void zAllGames_PartyEnd()
{
    if (sPartyCount > 0 && sPartyCount == (S32)CURPLAYERS.size()) {
        bool same = true;
        for (S32 i = 0; i < sPartyCount && same; i++) {
            same = CURPLAYERS.IsPlayer(sPartyLoaded[i]);
        }
        if (same) {
            CURPLAYERS.AllGamesReorder(sPartyLoaded, sPartyCount);
        }
    }
    sPartyActive = false;
    sPartyLeader = NULL;
    sPartyCount = 0;
    sPartyPad = NULL;
}

// Only the leader has the camera's attention (Ratatouille's camera frames every player with it); again after the
// scene's update, where Rise of the Underminer's players give it to themselves at times
void zAllGames_PartyFocus()
{
    if (!sPartyActive || !sPartyLeader || sPartyCount != (S32)CURPLAYERS.size()) {
        return;
    }
    for (S32 i = 0; i < sPartyCount; i++) {
        zPlayer* p = sPartyOrder[i];
        if (p->Get_cameraFocus() != (p == sPartyLeader)) {
            p->Set_cameraFocus(p == sPartyLeader);
        }
    }
}

void zAllGames_PartyUpdate(F32 dt)
{
    if (!sPartyActive || !sPartyLeader || sPartyCount != (S32)CURPLAYERS.size()) {
        return;
    }
    if (zGameIsPaused() || zGameStateGet() != eGameState_Play) {
        return;
    }

    if (sPartySwitchTimer > 0.0f) {
        sPartySwitchTimer -= dt;
    }

    // Someone else took the pad (Rise of the Underminer's code hands it on in places): they lead now
    if (sPartyLeader->GetPad() != sPartyPad || !sPartyLeader->Get_humanPlayer()) {
        for (S32 i = 0; i < sPartyCount; i++) {
            zPlayer* p = sPartyOrder[i];
            if (p != sPartyLeader && p->GetPad() == sPartyPad && p->Get_humanPlayer()) {
                PartySetLeader(p);
                break;
            }
        }
    }

    // A Rise of the Underminer leader that's knocked out hands over to the next one standing
    if (in2::AsPlayer(sPartyLeader) && sPartyLeader->Get_defeated()) {
        S32 at = 0;
        for (S32 i = 0; i < sPartyCount; i++) {
            if (sPartyOrder[i] == sPartyLeader) {
                at = i;
            }
        }
        for (S32 i = 1; i < sPartyCount; i++) {
            zPlayer* next = sPartyOrder[(at + i) % sPartyCount];
            if (!next->Get_defeated()) {
                PartySetLeader(next);
                sPartySwitchTimer = PARTY_SWITCH_DELAY;
                break;
            }
        }
    }

    // D-pad up: the next character that can take over
    if (sPartySwitchTimer <= 0.0f && sPartyPad->Pressed(k_XPAD_UP) && PartyCanSwitchFrom(sPartyLeader)) {
        S32 at = 0;
        for (S32 i = 0; i < sPartyCount; i++) {
            if (sPartyOrder[i] == sPartyLeader) {
                at = i;
            }
        }
        for (S32 i = 1; i < sPartyCount; i++) {
            zPlayer* next = sPartyOrder[(at + i) % sPartyCount];
            if (PartyCanSwitchTo(next)) {
                PartySetLeader(next);
                sPartySwitchTimer = PARTY_SWITCH_DELAY;
                break;
            }
        }
    }

    PartyUpdateLeaderMeshPos();

    zAllGames_PartyFocus();

    // The first frame, once the leader stands at the scene's start: followers whose own PLYR assets put them
    // elsewhere join it at once, and don't wait to be stragglers
    if (sPartyJustStarted) {
        sPartyJustStarted = false;
        S32 startSlot = 0;
        for (S32 i = 0; i < sPartyCount; i++) {
            zPlayer* p = sPartyOrder[i];
            if (p == sPartyLeader) {
                continue;
            }
            startSlot++;
            if (xVec3Dist(&sPartyLeader->frame->mat.pos, &p->frame->mat.pos) > PARTY_START_DIST) {
                PartyBringBack(p, startSlot);
            }
        }
    }

    // Followers left far behind (or fallen) come back to the leader once it's on the ground
    S32 slot = 0;
    for (S32 i = 0; i < sPartyCount; i++) {
        PartyFollower& f = sPartyFollowers[i];
        zPlayer* p = f.player;
        if (p == sPartyLeader) {
            continue;
        }
        slot++;
        const xVec3& lp = sPartyLeader->frame->mat.pos;
        const xVec3& pp = p->frame->mat.pos;
        F32 dist = xVec3Dist(&lp, &pp);
        if (!p->Get_defeated() && (dist > PARTY_STRAGGLER_DIST || pp.y < lp.y - PARTY_STRAGGLER_FALL)) {
            f.stragglerTimer += dt;
            if (f.stragglerTimer >= PARTY_STRAGGLER_TIME && sPartyLeader->IsFloorColliding()) {
                PartyBringBack(p, slot);
                f.stragglerTimer = 0.0f;
                f.moving = false;
            }
        } else {
            f.stragglerTimer = 0.0f;
        }
    }
}

// A follower without Rise of the Underminer's helper AI: walks after the leader, jumps up after it, and jumps when it
// gets stuck
void zAllGames_PartyFollowInput(zPlayerInput* input, F32 dt)
{
    input->Clear();
    if (!sPartyActive || !sPartyLeader) {
        return;
    }

    PartyFollower* f = NULL;
    for (S32 i = 0; i < sPartyCount; i++) {
        if (&sPartyFollowers[i].player->GetPlayerInput() == input) {
            f = &sPartyFollowers[i];
        }
    }
    if (!f || f->player == sPartyLeader) {
        return;
    }
    zPlayer* self = f->player;

    const xVec3& lp = sPartyLeader->frame->mat.pos;
    const xVec3& sp = self->frame->mat.pos;
    F32 dx = lp.x - sp.x;
    F32 dz = lp.z - sp.z;
    F32 dy = lp.y - sp.y;
    F32 dist = xsqrt(dx * dx + dz * dz);

    if (f->moving) {
        f->moving = dist > PARTY_FOLLOW_STOP;
    } else {
        f->moving = dist > PARTY_FOLLOW_START;
    }

    if (f->moving) {
        // The stick the way of the leader, relative to the camera (as zCommonPlayer::AbsControl reads it)
        F32 mag = (dist - PARTY_FOLLOW_STOP) / 3.0f;
        mag = mag < 0.35f ? 0.35f : (mag > 1.0f ? 1.0f : mag);
        const xMat4x3& cam = zCamGetMatrix();
        F32 angle = xatan2(dx, dz) + xatan2(cam.right.z, cam.right.x);
        input->stick1.x = mag * isin(angle);
        input->stick1.y = mag * icos(angle);

        // Getting no closer: stuck on something, so jump
        if (dist < f->stuckDist - 0.1f) {
            f->stuckDist = dist;
            f->stuckTimer = 0.0f;
        } else {
            f->stuckTimer += dt;
        }
    } else {
        f->stuckDist = HUGE;
        f->stuckTimer = 0.0f;
    }

    if (f->jumpCooldown > 0.0f) {
        f->jumpCooldown -= dt;
    }

    bool onFloor = self->IsFloorColliding();
    if (f->jumpTimer > 0.0f) {
        f->jumpTimer -= dt;
        input->on.jump = true;
    } else if (onFloor && f->jumpCooldown <= 0.0f &&
               ((dy > PARTY_JUMP_HEIGHT && dist < 5.0f) || f->stuckTimer > PARTY_STUCK_TIME)) {
        input->pressed.jump = true;
        input->on.jump = true;
        f->jumpTimer = PARTY_JUMP_HOLD;
        f->jumpCooldown = 1.0f;
        f->stuckTimer = 0.0f;
        f->stuckDist = HUGE;
    }
}

#if CRASH_SUPPORT
// Crash following the leader: the PlayStation D-pad direction nearest the leader's, as c1 reads it
// (zGoolObject_PadAngleOffset); jump to go up after it, or when he gets no closer (as zAllGames_PartyFollowInput)
U32 zAllGames_PartyCrashFollowPad(zPlayer* crash, F32 dt)
{
    if (!sPartyActive || !sPartyLeader || sPartyLeader == crash) {
        return 0;
    }
    PartyFollower* f = PartyFollowerOf(crash);
    if (!f) {
        return 0;
    }
    const xVec3& lp = sPartyLeader->frame->mat.pos;
    const xVec3& cp = crash->frame->mat.pos;
    F32 dx = lp.x - cp.x;
    F32 dz = lp.z - cp.z;
    F32 dy = lp.y - cp.y;
    F32 dist = xsqrt(dx * dx + dz * dz);
    U32 held = 0;

    f->moving = f->moving ? dist > PARTY_FOLLOW_STOP : dist > PARTY_FOLLOW_START;
    if (f->moving) {
        static const U32 dirs[8] = {
            GOOL_PAD_DOWN, GOOL_PAD_DOWN | GOOL_PAD_RIGHT, GOOL_PAD_RIGHT, GOOL_PAD_UP | GOOL_PAD_RIGHT,
            GOOL_PAD_UP, GOOL_PAD_UP | GOOL_PAD_LEFT, GOOL_PAD_LEFT, GOOL_PAD_DOWN | GOOL_PAD_LEFT,
        };
        S32 world = (S32)(xatan2(dx, dz) * (4096.0f / (2.0f * M_PI)));
        S32 pad = (world - zGoolObject_PadAngleOffset()) & 0xFFF;
        held |= dirs[((pad + 0x100) >> 9) & 7];
        if (dist < f->stuckDist - 0.1f) {
            f->stuckDist = dist;
            f->stuckTimer = 0.0f;
        } else {
            f->stuckTimer += dt;
        }
    } else {
        f->stuckDist = HUGE;
        f->stuckTimer = 0.0f;
    }

    if (f->jumpCooldown > 0.0f) {
        f->jumpCooldown -= dt;
    }
    if (f->jumpTimer > 0.0f) {
        f->jumpTimer -= dt;
        held |= GOOL_PAD_CROSS; // c1 jumps higher the longer it's held
    } else if (zGoolObject_CrashOnGround() && f->jumpCooldown <= 0.0f &&
               ((dy > PARTY_JUMP_HEIGHT && dist < 5.0f) || f->stuckTimer > PARTY_STUCK_TIME)) {
        held |= GOOL_PAD_CROSS;
        f->jumpTimer = 0.3f;
        f->jumpCooldown = 1.0f;
        f->stuckTimer = 0.0f;
        f->stuckDist = HUGE;
    }
    return held;
}
#endif

const zMeshPosition& zAllGames_PartyLeaderMeshPos()
{
    return sPartyLeaderValidMeshPos;
}

bool zAllGames_PartyLeaderJumping()
{
    return sPartyActive && sPartyLeader && !sPartyLeader->IsFloorColliding();
}

#endif
