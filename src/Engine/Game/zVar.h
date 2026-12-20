#ifndef ZVAR_H
#define ZVAR_H

#include "types.h"
#if ALLGAMES_SUPPORT
#include "allgames/zAllGamesN100FVars.h"
#endif
#line 5

struct substr;
struct xSerial;

// zVarEntry::entry
// GUESSED NAMES
enum
{
    eVarEntrySndMode,
    eVarEntrySndMusicVol,
    eVarEntrySndFXVol,
    eVarEntryMCAvailable,
#if RAT || ROTU
    eVarEntryVibrationOnP1, // GUESSED NAME
#else
    eVarEntryVibrationOn, // GUESSED NAME
#endif
    // GUESSED NAMES
    eVarEntrySubtitlesOn,
    eVarEntryCurrentSceneLetter,
    eVarEntryCurrentRoom,
    eVarEntryDate,
    eVarEntryHour,
    eVarEntryMinute,
    eVarEntryCounterValue,
    eVarEntryIsEnabled,
    eVarEntryIsVisible,
    eVarEntryTimerSecondsLeftValue,
    eVarEntryTimerMilliSecondsLeftValue,
    eVarEntryIsMNUS,
    eVarEntryDemoType,
    eVarEntryIsReferenceNULL,
    eVarEntryHitCheckpoints,
    eVarEntryTotalCheckpoints,
    eVarEntryPauseType,
    eVarEntryUserSelectsYes,
    eVarEntryUserSelectsNo,
    eVarEntryUserSelectsBack,
#if !IN_JUL19
    // GUESSED NAMES
    eVarEntryPlayerType,
    eVarEntryIsSignedIn,
    eVarEntryPendingFriendRequest,
    eVarEntryPendingGameInvite,
    eVarEntryStriaghtToMainMenuOnXbox,
    eVarEntryShowEnglishVideos,
#endif
#if RAT || ROTU
    // GUESSED NAMES
    eVarEntryIsSceneUnlocked,
    eVarEntryIsSceneCompleted,
    eVarEntryShowHints,
#endif
#if ROTU || ALLGAMES_SUPPORT
    // GUESSED NAMES
    eVarEntryUpgradeMrIHealth,
    eVarEntryUpgradeMrINuke,
    eVarEntryUpgradeMrIMelee,
    eVarEntryUpgradeMrIThrow,
    eVarEntryUpgradeMrISlam,
    eVarEntryUpgradeFroHealth,
    eVarEntryUpgradeFroNuke,
    eVarEntryUpgradeFroMelee,
    eVarEntryUpgradeFroFreeze,
    eVarEntryUpgradeFroGlide,
    eVarEntryIsOnePlayer,
    eVarEntryIsMrIAI,
    eVarEntryIsFrozoneAI,
    eVarEntryIsHelperLooseFollow,
    eVarEntryIsHelperCloseFollow,
    eVarEntryIsHelperGuard,
    eVarEntryIsPAL,
#endif
#if RAT || ROTU
    eVarEntryVibrationOnP2, // GUESSED NAME
#endif
#if ROTU || ALLGAMES_SUPPORT
    // GUESSED NAMES
    eVarEntryShouldShowBonus,
    eVarEntryIsLanguageUS,
    eVarEntryIsLanguageUK,
    eVarEntryIsLanguageDE,
    eVarEntryIsLanguageJP,
    eVarEntryIsLanguageKR,
    eVarEntryIsLanguageRU,
    eVarEntryIsLanguageES,
    eVarEntryIsLanguageIT,
    eVarEntryIsLanguageFR,
#endif
#if ALLGAMES_SUPPORT
    eVarEntryVibrationOn, // ADDED (evilengine, --allgames): The Incredibles' only player's vibration
#define N100F_VAR(id, name, value) eVarEntryN100F_##id,
    ALLGAMES_N100F_VARS // Night of 100 Frights' (allgames/zAllGamesN100FVars.h)
#undef N100F_VAR
#endif
#line 94
    eVarEntryCount // GUESSED NAME
};

struct zVarEntry
{
    U32 entry;
    U32 varNameID;
    char* varName;
    U32 (*varCB)(void*);
};

extern zVarEntry zVarEntryTable[];
extern S32 bad_card_needed;
extern S32 bad_card_available;

U32 zVarEntryCB_IsSignedIn(void*);
U32 zVarEntryCB_PendingFriendRequest(void*);
U32 zVarEntryCB_PendingGameInvite(void*);
void var_init();
const char* var_text(const substr& name);
void zVarMagicInit(); // UNUSED
void zVarMagicProcessText(char* src, char* dst); // UNUSED
char* zVarName(U32 varEnum); // UNUSED
U32 zVarNameID(char* name); // UNUSED
void zVarInit(zVarEntry* table);
void zVarNewGame();
void zVarSave(xSerial*); // UNUSED
void zVarLoad(xSerial*); // UNUSED
U32 zVarEntryCB_SndMode(void* = NULL);
U32 zVarEntryCB_SndMusicVol(void* = NULL);
U32 zVarEntryCB_SndFXVol(void* = NULL);
U32 zVarEntryCB_MCAvailable(void*);
#if RAT || ROTU
U32 zVarEntryCB_VibrationOnP1(void*);
U32 zVarEntryCB_VibrationOnP2(void*);
#else
U32 zVarEntryCB_VibrationOn(void*);
#endif
U32 zVarEntryCB_SubtitlesOn(void*);
#if ALLGAMES_SUPPORT
U32 zVarEntryCB_VibrationOn(void*);
#define N100F_VAR(id, name, value) U32 zVarEntryCB_N100F_##id(void*);
ALLGAMES_N100F_VARS
#undef N100F_VAR
#endif
#line 133
void zVarSetArea(U32 sceneID); // UNUSED
char* zVMCB_SoundMusicVolume(char* dst); // UNUSED
char* zVMCB_SoundFXVolume(char* dst); // UNUSED
char* zVMCB_Scene(char* dst); // UNUSED
char* zVMCB_GameSlot0(char* dst); // UNUSED
char* zVMCB_GameSlot1(char* dst); // UNUSED
char* zVMCB_GameSlot2(char* dst); // UNUSED
char* zVMCB_GameSlot3(char* dst); // UNUSED
char* zVMCB_GameSlot4(char* dst); // UNUSED
char* zVMCB_GameSlot5(char* dst); // UNUSED
char* zVMCB_GameSlot6(char* dst); // UNUSED
char* zVMCB_GameSlot7(char* dst); // UNUSED
char* zVMCB_UpgradePoints0(char* dst); // UNUSED
char* zVMCB_UpgradePoints1(char* dst); // UNUSED
char* zVMCB_Health0(char* dst); // UNUSED
char* zVMCB_Health1(char* dst); // UNUSED
char* zVMCB_Experience0(char* dst); // UNUSED
char* zVMCB_Experience1(char* dst); // UNUSED
char* zVMCB_XPtoUpgrade0(char* dst); // UNUSED
char* zVMCB_XPtoUpgrade1(char* dst); // UNUSED
char* zVMCB_SceneBonus(char* dst); // UNUSED
char* zVMCB_MCSelectedGame(char* dst); // UNUSED
char* zVMCB_MCSelectedCard(char* dst); // UNUSED
char* zVMCB_CurrentPosition(char* dst); // UNUSED
char* zVMCB_CurrentArea(char* dst); // UNUSED
char* zVMCB_SelectedArea(char* dst); // UNUSED
char* zVMCB_CurrentDate(char* dst); // UNUSED
char* zVMCB_CurrentTime(char* dst); // UNUSED
char* zVMCB_SpaceAvailable(char* dst); // UNUSED
char* zVMCB_SpaceAvailableString(char* dst); // UNUSED
char* zVMCB_SpaceNeeded(char* dst); // UNUSED
char* zVMCB_MCAccessType(char* dst); // UNUSED
U32 zVarEntryCB_CurrentSceneLetter(void*);
U32 zVarEntryCB_CurrentRoom(void*);
U32 zVarEntryCB_Date(void*);
U32 zVarEntryCB_Hour(void*);
U32 zVarEntryCB_Minute(void*);
U32 zVarEntryCB_CounterValue(void* context);
U32 zVarEntryCB_ShowHints(void*);
U32 zVarEntryCB_IsSceneUnlocked(void*);
U32 zVarEntryCB_IsSceneCompleted(void*);
U32 zVarEntryCB_IsEnabled(void* context);
U32 zVarEntryCB_IsVisible(void* context);
U32 zVarEntryCB_TimerSecondsLeftValue(void* context);
U32 zVarEntryCB_TimerMilliSecondsLeftValue(void* context);
U32 zVarEntryCB_IsMNUS(void*);
U32 zVarEntryCB_UserSelectsYes(void*);
U32 zVarEntryCB_UserSelectsNo(void*);
U32 zVarEntryCB_UserSelectsBack(void*);
U32 zVarEntryCB_PlayerType(void*);
U32 zVarEntryCB_DemoType(void*);
U32 zVarEntryCB_IsReferenceNULL(void* context);
U32 zVarEntryCB_StriaghtToMainMenuOnXbox(void*);
U32 zVarEntryCB_HitCheckpoints(void*);
U32 zVarEntryCB_TotalCheckpoints(void*);
U32 zVarEntryCB_PauseType(void*);
U32 zVarEntryCB_ShowEnglishVideos(void*);
#if ROTU || ALLGAMES_SUPPORT
U32 zVarEntryCB_UpgradeMrIHealth(void*);
U32 zVarEntryCB_UpgradeMrINuke(void*);
U32 zVarEntryCB_UpgradeMrIMelee(void*);
U32 zVarEntryCB_UpgradeMrIThrow(void*);
U32 zVarEntryCB_UpgradeMrISlam(void*);
U32 zVarEntryCB_UpgradeFroHealth(void*);
U32 zVarEntryCB_UpgradeFroNuke(void*);
U32 zVarEntryCB_UpgradeFroMelee(void*);
U32 zVarEntryCB_UpgradeFroFreeze(void*);
U32 zVarEntryCB_UpgradeFroGlide(void*);
U32 zVarEntryCB_IsOnePlayer(void*);
U32 zVarEntryCB_IsMrIAI(void*);
U32 zVarEntryCB_IsFrozoneAI(void*);
U32 zVarEntryCB_IsHelperLooseFollow(void*);
U32 zVarEntryCB_IsHelperCloseFollow(void*);
U32 zVarEntryCB_IsHelperGuard(void*);
U32 zVarEntryCB_IsPAL(void*);
U32 zVarEntryCB_ShouldShowBonus(void*);
U32 zVarEntryCB_IsLanguageUS(void*);
U32 zVarEntryCB_IsLanguageUK(void*);
U32 zVarEntryCB_IsLanguageDE(void*);
U32 zVarEntryCB_IsLanguageJP(void*);
U32 zVarEntryCB_IsLanguageKR(void*);
U32 zVarEntryCB_IsLanguageRU(void*);
U32 zVarEntryCB_IsLanguageIT(void*);
U32 zVarEntryCB_IsLanguageES(void*);
U32 zVarEntryCB_IsLanguageFR(void*);
#endif

#endif
#line 221
