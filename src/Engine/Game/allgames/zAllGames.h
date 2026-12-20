#ifndef ZALLGAMES_H
#define ZALLGAMES_H

// ADDED (evilengine): Rise of the Underminer's and The Incredibles' players, NPCs and assets in the Ratatouille
// prototype build. Off unless configured with --allgames (ALLGAMES_SUPPORT=1), which is for the Ratatouille build
// only. See docs/allgames.md.
//
// Every game's brains (the NPC_TYPE_... and PLAYER_TYPE_... names a MINF or ATBL asset gives) are eBrainTypes here:
// Ratatouille's own, then eBrainType_ROTU_..., then eBrainType_IN1_... (zBrainTypes.h). This module says which game
// a brain came from and hands each one to that game's code once it is ported; a brain whose code isn't ported yet
// still loads (a plain animation table, no player or NPC) and says so in the log, once.

#include "types.h"
#include "zBrainTypes.h"

#if ALLGAMES_SUPPORT

struct xAnimTable;
struct xEntAsset;
class zPlayer;

enum eAllGamesGame
{
    eAllGamesGame_RAT,
    eAllGamesGame_ROTU,
    eAllGamesGame_IN1
#if CRASH_SUPPORT
    ,
    eAllGamesGame_Crash // Crash, PLC1 (allgames/zAllGamesCrashPlayer)
#endif
};

// Rise of the Underminer's player upgrades (its ezCommonPlayerUpgradeType)
enum eAllGamesUpgrade
{
    eAllGamesUpgrade_Melee,
    eAllGamesUpgrade_AirMelee,
    eAllGamesUpgrade_Distance,
    eAllGamesUpgrade_Health,
    eAllGamesUpgrade_NukeCnt
};

// Rise of the Underminer's helper AI states the conditional variables ask about (its zHelperAIState)
enum eAllGamesHelper
{
    eAllGamesHelper_None,
    eAllGamesHelper_Follow,
    eAllGamesHelper_CloseFollow,
    eAllGamesHelper_Guard
};

// Rise of the Underminer's text variables ({var:...} in text) whose names Ratatouille's share but which read other
// things: Mr. Incredible's (0) and Frozone's (1) experience, experience to the next upgrade and upgrade points
enum eAllGamesText
{
    eAllGamesText_Experience0,
    eAllGamesText_Experience1,
    eAllGamesText_XPtoUpgrade0,
    eAllGamesText_XPtoUpgrade1,
    eAllGamesText_UpgradePoints0,
    eAllGamesText_UpgradePoints1
};

eAllGamesGame zAllGames_BrainGame(eBrainType brain);
inline bool zAllGames_IsForeignBrain(eBrainType brain) { return zAllGames_BrainGame(brain) != eAllGamesGame_RAT; }
bool zAllGames_IsPlayerBrain(eBrainType brain);
bool zAllGames_IsPorted(eBrainType brain);
const char* zAllGames_BrainName(eBrainType brain);

// An ATBL asset whose brain is another game's (zAssetTypes.cpp's ATBL_Read)
xAnimTable* zAllGames_CreateAnimTable(eBrainType brain);
// A player's anim table, made by its own game's code (zPlayer::CreateAnimTable isn't virtual: through a Ratatouille
// zPlayer pointer, Rise of the Underminer's players would get Ratatouille's, without their transitions)
xAnimTable* zAllGames_CreatePlayerAnimTable(zPlayer* player);

// Rise of the Underminer's NPC brains' IN2 NPC types (en_npctyp, zNPCTypes.h); NPC_TYPE_UNKNOWN for any other brain
S32 zAllGames_IN2NPCType(eBrainType brain);

// Progress reports for the scene load (Dolphin's log, OSReport): where a level with other games' NPCs stops
#define zAllGames_Trace OSReport

// Another game's player for an ATBL asset, added to CURPLAYERS; NULL while its code isn't ported
zPlayer* zAllGames_CreatePlayer(eBrainType brain);

// For zGameInitPlayer: another game's player gets its own MINF (and low-detail model), as its game names them,
// whatever player tag the scene maps it to; Ratatouille's players are left as they are
void zAllGames_SetPlayerModel(zPlayer* player, xEntAsset* asset);

// Rise of the Underminer's conditional variables (zVar.cpp)
U32 zAllGames_ROTUUpgradeLevel(eBrainType player, eAllGamesUpgrade upgrade);
bool zAllGames_ROTUTextWanted();                    // the scene has Mr. Incredible or Frozone: the plain names read them
const char* zAllGames_ROTUVarText(eAllGamesText text); // Rise of the Underminer's text for one of those variables
U32 zAllGames_ROTUIsAI(eBrainType player);
eAllGamesHelper zAllGames_ROTUHelperState();
S32 zAllGames_HumanPlayerCount();

// Rise of the Underminer's NPCs ask its Mr. Incredible these through a cast of CURPLAYERS.GetMrI(), which in this build
// can be one of Ratatouille's players (and is a different class from its own): these ask the scene's Mr. Incredible
// from the Rise of the Underminer player layer, if it has one
void zAllGames_ROTUSetFrozenThrowDamage(U32 enable);
bool zAllGames_ROTUSuperSlamming(zPlayer* player);

// The party (docs/allgames.md, "One player, several characters"): when a scene's players include another game's,
// one person plays them all. The party leader is the human controlled one, kept at CURPLAYERS[0] (where Ratatouille's
// camera and code look for the player); D-pad up hands control to the next character (Ratatouille's first, then Rise
// of the Underminer's Mr. Incredible, then Frozone, then the rest), and the others follow the leader as helper AIs:
// Rise of the Underminer's with its own helper AI, the others with a simple follower (zAllGames_PartyFollowInput).
class zPad;
class zPlayerInput;
class zMeshPosition;
struct xVec3;

bool zAllGames_PartyWanted();          // this scene's players make a party (more than one, another game's among them)
bool zAllGames_PartyActive();          // a party is running
zPlayer* zAllGames_PartyLeader();      // its leader (NULL without a party)
bool zAllGames_IsPartyLeader(const zPlayer* player);
void zAllGames_PartyStart();           // zGameInitPlayer, once every player is set up
void zAllGames_PartyEnd();             // back to the order the players were loaded in, before they're unloaded or reset
void zAllGames_PartyUpdate(F32 dt);    // every frame, before the scene updates: D-pad up, camera focus, stragglers
void zAllGames_PartyFocus();           // every frame, after the scene updates: the camera follows the leader only
void zAllGames_PartyFollowInput(zPlayerInput* input, F32 dt); // a follower's input (zPlayerInput::HelperAIUpdate)
const zMeshPosition& zAllGames_PartyLeaderMeshPos(); // the leader's last valid navigation mesh position
bool zAllGames_PartyLeaderJumping();

#if CRASH_SUPPORT
// Crash as a player (PLC1; allgames/zAllGamesCrashPlayer.cpp): a zPlayer that stands in for him, the GOOL object
zPlayer* zAllGames_CreateCrashPlayer();             // zPlayerLoadHIP, once PLC1.HIP is in: it joins CURPLAYERS, last
bool zAllGames_IsCrashPlayer(const zPlayer* player);
U32 zAllGames_PartyCrashFollowPad(zPlayer* crash, F32 dt); // a following Crash's PlayStation buttons (GOOL_PAD_*)
#endif

// Scooby-Doo! Night of 100 Frights' game state that its conditional variables read (zAllGamesN100FVars.h). Its own
// code fills this once it's ported; until then it's all 0. Cleared when a new game starts (zVarNewGame).
struct zAllGamesN100FState
{
    U32 chances;        // globals.player.Inv_Chances
    U32 scoobySnacks;   // globals.player.Inv_ScoobySnacks
    U32 specials;       // globals.player.Inv_Specials: bit 0 bubble gum ... bit 13 shovel, bit 14 lightning bolt stun
    U32 monsterTokens;  // globals.player.Inv_Mtokens[0]: bit n is Monster Token n + 1
    U32 puzzlePieces;   // bit n: all of level n's clues found (levels F L W E C G P B S I R O H)
    U32 warpsOpen;      // bit n: zEntPickup_WarpIsOpen(n)
    U32 cinematics;     // bit n: cutscene n unlocked (zCutSceneNamesTable_getStatus(n))
    U32 allSnackAreas;  // how many areas have all their Scooby Snacks found
    bool sneaking;      // sneaking, in a sneak animation
    bool hasMap;
    bool unlockedR001;
    bool unlockedS001;
    bool unlockedE001;
    bool unlockedF001;
    bool mastermindDefeated;
    bool allMovies;     // every cinematic unlocked
};

extern zAllGamesN100FState gAllGamesN100F;
void zAllGames_N100FNewGame();

#endif

#endif
