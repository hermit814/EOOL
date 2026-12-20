#ifndef ZCONFIGURATION_H
#define ZCONFIGURATION_H

#include "types.h"

typedef enum _PLAYER_ENUM
{
#if RAT
    REMY,
    HUMAN_VEHICLE,
    RATBALL,
    MG1_PLAYER,
    MG2_RATONBALL_PLAYER,
    MG3_PUFFEROIDS_PLAYER,
    MG4_GRAPESTOMPER_PLAYER,
    MG5_CONGALINE_PLAYER,
    MG6_AVOIDTHESTUFF_PLAYER,
#if ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): Rise of the Underminer's players, by its tags (PLM1, PLF1)
    MR_INCREDIBLE_OLD_FIT,
    FROZONE,
#endif
#elif ROTU
#line 19
    MR_INCREDIBLE_OLD_FIT,
    FROZONE,
#else
    MR_INCREDIBLE_YOUNG,
    MR_INCREDIBLE_DISGUISED,
    MR_INCREDIBLE_OLD_FAT_BLUE,
    MR_INCREDIBLE_OLD_FAT_RED,
    MR_INCREDIBLE_OLD_FIT,
    ELASTI_GIRL_YOUNG,
    ELASTI_GIRL_OLD,
    DASH_REGULAR,
    DASH_COSTUMED,
    INCREDI_BALL,
    VIOLET,
#endif
#line 34
    PLAYER_COUNT
} PLAYER_ENUM; // GUESSED NAME

void zConfigSwitchPlayers(U32 sceneID);
#if ROTU
U8 zConfigIsMRIOnLeft(U32 sceneID);
#endif
U32 zConfig_getPlayerEnumIdx(U32 _player_tag);
U32 zConfig_getPlayerTagFromEnum(PLAYER_ENUM player);
void zConfig_setScenePlayer_MapEntry_Fixed(U32 sceneID, U32 _player_tag, U32 idx);
void zConfig_setScenePlayer_MapEntry(U32 sceneID, U32 _player_tag);
U32 zConfig_findNextScene(U32 sceneID, U32 numChars, U32& startIdx);
#if !ROTU
U32 zConfig_getPlayerTag(U32 sceneID, S32 playerIdx);
#endif
#if RAT
const char* zConfig_getPlayerModelInfoString(U32 _tag, U32 idx);
#else
const char* zConfig_getPlayerModelInfoString(U32 _tag);
#endif
U32 zConfig_getPlayerLorezModelID(U32 _tag);
S32 zConfig_getPlayerCount(U32 sceneID);
PLAYER_ENUM zConfig_getPlayerEnum(U32 sceneID, S32 playerIdx);
S32 zConfig_getPlayers(U32 sceneID, U32* players);
#if RAT && ALLGAMES_SUPPORT && CRASH_SUPPORT
// ADDED (evilengine, --allgames --crash): PLC1 in ScenePlayerMapping is Crash: his pack, PLC1.HIP, is loaded with the
// scene's players', and he joins their party (allgames/zAllGames.cpp)
#define ZCONFIG_CRASH_PLAYER_TAG IDTAG('P','L','C','1')
bool zConfig_sceneHasCrashPlayer(U32 sceneID);
#endif
#line 58

#if RT_FIRST_PLAYABLE
void zConfigInitMemReserveMap();
void zConfigSetSceneMemReserveMapEntry(U32 sceneID, S32 memRes);
void zConfigDisableSceneMemReserveMapEntry(U32 sceneID);
S32 zConfigGetSceneMemReserve(U32 sceneID);
bool zConfigIsSceneMemReserveEnabled(U32 sceneID); // UNUSED
#endif

#endif
#line 68
