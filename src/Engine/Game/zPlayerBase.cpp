#include "xCommon.h"
#include "zPlayerBase.h"

#include "containers.h"
#include "xCam.h"
#include "xCutscene.h"
#include "xDebugTweak.h"
#include "xGlobals.h"
#include "xPtankPool.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zConfiguration.h"
#include "zCutsceneMgr.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zScene.h"
#if !RAT && !ROTU
#include "iSnd.h"
#include "zMain.h"
#endif
#if ALLGAMES_SUPPORT
#include "allgames/zAllGames.h" // ADDED (evilengine, --allgames)
#endif
#line 22

static S32 sMemDepthJustHIPStartPlayer = -1;
#if RAT && ALLGAMES_SUPPORT && CRASH_SUPPORT
static bool sCrashPackLoaded; // ADDED (evilengine, --allgames --crash): PLC1.HIP
#endif
#line 24

void zPlayerUpdate(xEnt* ent, xScene* sc, F32 dt)
{
    static xTWEAKABLE F32 time_scale = 1.0f;
#if DEBUG || RELEASE
    xTEMPTWEAKS_BEGIN(prefix)
        {
            const char* prefix = "Player|";
            xAUTOTWEAK_VAR(prefix, time_scale, 0.00001f, 100.0f, NULL, NULL, 0, true);
        }
    xTEMPTWEAKS_END
#endif
    if (time_scale != 1.0f) {
        dt *= time_scale;
    }

    zPlayer* player = (zPlayer*)ent;
#if IN_JUL19
    if (globals.cmgr) {
        return;
    }
    player->sc = sc;
    player->TranslateMovement();
#else
    if (globals.cmgr && globals.cmgr->csn->Ready) {
        if (player->Get_cutsceneReady()) {
            return;
        }
        player->Set_cutsceneReady();
    } else {
        player->Clear_cutsceneReady();
    }
    player->sc = sc;
#endif
    player->BeginUpdate(dt);
    player->Update(dt);
    player->EndUpdate(dt);
}

void zPlayerRender(zEnt* ent)
{
    zPlayer* player = (zPlayer*)ent;
#if IN_JUL19
    player->Render();
#else
    if (!player->Get_cutsceneReady())
        player->Render();
#endif
}

void zPlayerReset(zEnt* ent)
{
    zPlayer* player = (zPlayer*)ent;
    player->Reset();
}

void zPlayerMove(xEnt* ent, xScene* s, F32 dt, xEntFrame* frame)
{
    zPlayer* player = (zPlayer*)ent;
    player->Move(s, dt, frame);
}

#if ROTU
void zPlayerLoadHIP()
#else
void zPlayerLoadHIP(U32 gameSceneID)
#endif
{
#if RAT
    S32 playerCount;
    U32 playersToLoad, tagPlayer;
    playerCount = zConfig_getPlayers(gameSceneID, &playersToLoad);

    globals.checkPoint.jsp_active = NULL;
    globals.firstPlayerBrainID = eBrainType_Unknown;
#elif ROTU
    globals.checkPoint.jsp_active = NULL;
    globals.firstPlayerBrainID = NPC_TYPE_UNKNOWN;
#else
    U32 tagPlayer = zConfig_getPlayerTag(gameSceneID, 0);

    if (tagPlayer == globals.playerTag) {
        if (globals.playerLoaded) {
            return;
        }
    } else if (globals.playerLoaded) {
        zPlayerUnloadHIP();
    }

    zConfig_getPlayerEnumIdx(tagPlayer);

    globals.playerTag = tagPlayer;
    globals.player.checkpoint.jsp_active = NULL;
#endif
    sMemDepthJustHIPStartPlayer = xMemPushBase();

#if RAT
    bool playerHipLoaded[PLAYER_COUNT];
    for (S32 j = 0; j < PLAYER_COUNT; j++)
        playerHipLoaded[j] = false;

    for (S32 i = 0; i < zConfig_getPlayerCount(gameSceneID); i++) {
        tagPlayer = zConfig_getPlayerTag(gameSceneID, i);

        globals.playerTag[i] = tagPlayer;

        if (!playerHipLoaded[zConfig_getPlayerEnumIdx(tagPlayer)]) {
            bool result = false;
            result = zSceneLoadPackFile(tagPlayer, XST_OPTS_HIP, false);
            if (result) {
                playerHipLoaded[zConfig_getPlayerEnumIdx(tagPlayer)] = true;
            }
        }
#if ALLGAMES_SUPPORT
        // ADDED (evilengine, --allgames): which player packs a scene loads (Dolphin's log)
        OSReport("allgames: scene %s player %d: tag %s, pack %s\n", xUtil_idtag2string(gameSceneID, 0), i,
                 xUtil_idtag2string(tagPlayer, 1),
                 playerHipLoaded[zConfig_getPlayerEnumIdx(tagPlayer)] ? "loaded" : "not found");
#endif
#line 137
    }
#if ALLGAMES_SUPPORT && CRASH_SUPPORT
    // ADDED (evilengine, --allgames --crash): Crash's pack, when PLC1 is one of the scene's players
    sCrashPackLoaded = false;
    if (zConfig_sceneHasCrashPlayer(gameSceneID)) {
        sCrashPackLoaded = zSceneLoadPackFile(ZCONFIG_CRASH_PLAYER_TAG, XST_OPTS_HIP, false);
        OSReport("allgames: scene %s Crash player: pack PLC1 %s\n", xUtil_idtag2string(gameSceneID, 0),
                 sCrashPackLoaded ? "loaded" : "not found");
        if (sCrashPackLoaded) {
            zAllGames_CreateCrashPlayer(); // his stand-in: the last of CURPLAYERS, so the last PLYR asset is his
        }
    }
#endif
#elif ROTU
#line 139
    zSceneLoadPackFile(IDTAG('P','L','Y','R'), XST_OPTS_HIP, false);
#else
    zSceneLoadPackFile(tagPlayer, XST_OPTS_HIP, false);
#endif
#line 143
    globals.playerLoaded = true;
}

#if !ROTU
void zPlayerUnloadHIP()
{
#if ALLGAMES_SUPPORT
    zAllGames_PartyEnd(); // ADDED (evilengine, --allgames)
#endif
#line 149
#if RAT
    for (S32 i = 0; i < CURPLAYERS.size(); i++)
        CURPLAYERS[i]->Exit();

    for (S32 i = 0; i < PLAYER_COUNT; i++) {
        if (globals.playerTag[i]) {
            iprintf("Unloading Player File %s...\n", xUtil_idtag2string(globals.playerTag[i]));
            xSTUnLoadSceneMany(globals.playerTag[i], 0x1 | 0x4);
        }
    }
#if ALLGAMES_SUPPORT && CRASH_SUPPORT
    if (sCrashPackLoaded) { // ADDED (evilengine, --allgames --crash)
        xSTUnLoadSceneMany(ZCONFIG_CRASH_PLAYER_TAG, 0x1 | 0x4);
        sCrashPackLoaded = false;
    }
#endif
#else
#line 160
    ZPLAYER->Exit();

    xSTUnLoadSceneMany(globals.playerTag, 0x1 | 0x4);
    iSndSceneExit();
    xUtil_idtag2string(globals.playerTag);
#endif
#line 166

    xMemPopBase(sMemDepthJustHIPStartPlayer);
    sMemDepthJustHIPStartPlayer = -1;

#if RAT
    CURPLAYERS.empty();
#else
    ZPLAYER = NULL;
#endif
    globals.playerLoaded = false;
}
#endif
#line 178

#if RAT || ROTU
void zPlayer_StoreCheckPoint(const zPlayerCheckPoint* checkPoints, U32 initialCameraID)
{
    globals.checkPoint.initCamID = initialCameraID;
    if (!globals.checkPoint.jsp_active) {
        globals.checkPoint.jsp_active = (U8*)xMEMALLOC_L(globals.sceneCur->env->geom->jsp_count, 0, eMemMgrTag_Player, 0, 195);
    }

    globals.checkPoint.currentEffect = xSndMgrGetEffect();

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->StoreCheckPoint(checkPoints[i]);
    }
}
#else
void zPlayer_StoreCheckPoint(const xVec3& pos, F32 rot, U32 initialCameraID)
{
    globals.player.checkpoint.pos = pos;
    globals.player.checkpoint.rot = rot;
    globals.player.checkpoint.initCamID = initialCameraID;

    if (!globals.player.checkpoint.jsp_active) {
        globals.player.checkpoint.jsp_active = (U8*)xMEMALLOC_L(globals.sceneCur->env->geom->jsp_count, 0, eMemMgrTag_Player, 0, 195);
    }

    globals.player.checkpoint.currentEffect = xSndMgrGetEffect();
    ZPLAYER->StoreCheckPoint();
}
#endif

#if RAT || ROTU
// UNUSED (reconstruction)
void zPlayer_LoadCheckPoint()
{
    const zCheckPoint& checkpoint = globals.checkPoint;

    if (globals.checkPoint.currentEffect != xSndMgrGetEffect()) {
        xSndMgrSetEffect(globals.checkPoint.currentEffect);
    }

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->LoadCheckPoint();
        CURPLAYERS[i]->BoundUpdate(&xEntGetFrame(CURPLAYERS[i])->pos);
    }
}
#else
void zPlayer_LoadCheckPoint()
{
    xEnt& p = *ZPLAYER;
    xModelInstance& m = *p.model;
    xEntFrame& f = *p.frame;
    zCheckPoint& checkpoint = globals.player.checkpoint;

    f.mat.pos = checkpoint.pos;
    f.rot.angle = checkpoint.rot;
    f.rot.axis = xVec3::m_UnitAxisY;

    xMat3x3Euler(&f.mat, f.rot.angle, 0.0f, 0.0f);

    *((xMat4x3*)m.Mat) = f.mat;

    xMat4x3Copy(&f.oldmat, &f.mat);

    if (globals.player.checkpoint.currentEffect != xSndMgrGetEffect()) {
        xSndMgrSetEffect(globals.player.checkpoint.currentEffect);
    }

    ZPLAYER->LoadCheckPoint();
#if IN_JUL19
    ZPLAYER->SetCamera();
#else
    ZPLAYER->BoundUpdate(&xEntGetFrame(ZPLAYER)->pos);
#endif
}
#endif

#if RAT || ROTU
void zPlayerSceneInit(U32 sceneID)
{
#if RAT
#if ALLGAMES_SUPPORT && CRASH_SUPPORT
    // ADDED (evilengine, --allgames --crash): Crash on his own (PLC1 the scene's only player) is the first player
    if (zConfig_getPlayerCount(sceneID) == 0 && zConfig_sceneHasCrashPlayer(sceneID)) {
        globals.firstPlayerBrainID = eBrainType_Crash_Player;
    } else
#endif
#line 259
    if (zConfig_getPlayerEnum(sceneID, 0) == REMY) {
        globals.firstPlayerBrainID = eBrainType_Player_Remy;
    }
    else if (zConfig_getPlayerEnum(sceneID, 0) == HUMAN_VEHICLE) {
        globals.firstPlayerBrainID = eBrainType_Player_HumanVehicle;
    }
#if ALLGAMES_SUPPORT
    // ADDED (evilengine, --allgames): Rise of the Underminer's players; the first is the human one
    else if (zConfig_getPlayerEnum(sceneID, 0) == MR_INCREDIBLE_OLD_FIT) {
        globals.firstPlayerBrainID = eBrainType_ROTU_Player_MrIncredibleOldFit;
    }
    else if (zConfig_getPlayerEnum(sceneID, 0) == FROZONE) {
        globals.firstPlayerBrainID = eBrainType_ROTU_Player_Frozone;
    }
#endif

#line 265
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        globals.playerTag[i] = zConfig_getPlayerTag(sceneID, i);
#if ALLGAMES_SUPPORT && CRASH_SUPPORT
        if (zAllGames_IsCrashPlayer(CURPLAYERS[i])) {
            globals.playerTag[i] = 0; // ADDED (evilengine, --allgames --crash): his pack is unloaded apart (PLC1)
        }
#endif
#line 267
    }
#else
    if (zConfig_getPlayerEnum(sceneID, 0) == MR_INCREDIBLE_OLD_FIT) {
        globals.firstPlayerBrainID = PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT;
    } else {
        globals.firstPlayerBrainID = PLAYER_TYPE_FROZONE;
    }

    globals.playerTag[0] = zConfig_getPlayerTagFromEnum(MR_INCREDIBLE_OLD_FIT);
    globals.playerTag[1] = zConfig_getPlayerTagFromEnum(FROZONE);
#endif
#line 278
}

void zPlayerSceneExit()
{
#if ALLGAMES_SUPPORT
    zAllGames_PartyEnd(); // ADDED (evilengine, --allgames)
#endif
#line 282
    for (S32 i = 0; i < CURPLAYERS.size(); i++)
        CURPLAYERS[i]->Exit();
}
#endif
#line 286
