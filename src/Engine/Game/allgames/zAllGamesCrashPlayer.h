#ifndef ZALLGAMESCRASHPLAYER_H
#define ZALLGAMESCRASHPLAYER_H

// ADDED (evilengine, --allgames --crash): Crash as one of the scene's players (PLC1 in ScenePlayerMapping, his pack
// PLC1.HIP). Crash himself is a GOOL object, the main one (crash/zGoolObject); zCrashPlayer is the zPlayer that stands
// in for him, so everything of EvilEngine's that looks for a player (the camera, triggers, pickups, NPCs, the party)
// finds him. It takes a PLYR asset as every player does: Crash starts where it is, facing its yaw. It isn't drawn and
// doesn't move by itself: every frame it goes where Crash is, and anything else that moves it (a teleport, a
// checkpoint, the party bringing a straggler back) moves Crash there. See docs/allgames.md.
//
// It's a zCommonPlayer (Remy's base), because Ratatouille's code takes every player for one (the camera's floor
// tracking, interactions, pickups, the HUD read its action manager, health and the like). It's made zeroed
// (zAllGames_CreateCrashPlayer), has a zCombat of its own for its health, and overrides everything of zCommonPlayer's
// that would run Remy's actions or animations, which it hasn't.

#include "zCommonPlayer.h"

#if ALLGAMES_SUPPORT && CRASH_SUPPORT

struct zCrashPlayer : zCommonPlayer
{
    zCrashPlayer();

    virtual void Init(xEntAsset* asset);
    virtual void BoundUpdate(xVec3* pos);
    virtual void BeginUpdate(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Render();
    virtual void Reset();
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
    virtual bool IsJumping() const;
    virtual void InitActions() {}
    virtual bool IsFloorColliding() const;
    virtual void StoreCheckPoint(const zPlayerCheckPoint& theCheckPoint);

    // zCommonPlayer's, kept away from Remy's actions and animations
    virtual void SceneSetup();
    virtual void Save(xSerial*) {}
    virtual void Load(xSerial*) {}
    virtual void RenderCustomUI() {}
    virtual void PostRenderCleanup() {}
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void LoadCheckPoint();
    virtual void EnemyKilled(zNPC::zNPCCommon*) {}
    virtual void AttackHit(bool) {}
    virtual bool IsDead() const { return false; } // he comes back by himself (Update), not by the player's death
    virtual const xVec3* GetFloorPosition() const { return &floor_pos; }
    virtual F32 PredictY(F32) const { return frame->mat.pos.y; }
    virtual void ParseIni();
#if DEBUG || RELEASE
    virtual void SetupTweaks();
#endif
    virtual xVec3 get_target();
    virtual bool StayOnGround() { return false; }
    virtual void RegisterCollision(const SphereCollisionResults&) {}
    virtual bool DoCriticalCollisionCheck() const { return false; }
    virtual bool AllowInteraction(zInteraction*) { return false; }
    virtual void UpdateAttackFX(F32) {}

    void PlaceCrash(const xVec3& pos, F32 yaw); // makes him, or moves him, there
    void FollowCrash();                       // goes where he is
    void SpinUpdate(F32 dt);                  // his spin hurts EvilEngine's NPCs near him
    void SpringboardUpdate(F32 dt);           // Ratatouille's springboards throw him up when he stands on them
    void Respawn();                           // back at the last checkpoint, or the start

    xVec3 startPos;    // the PLYR asset's
    F32 startYaw;      // degrees
    xVec3 synced;      // where it last went with Crash: if it's elsewhere, something moved it, and Crash goes too
    bool syncedValid;
    bool placeWanted;  // Crash is to be made (or moved) at the stand-in's position
    bool freshWanted;  // and made afresh even if he's there (his death is over)
    F32 loseTimer;     // > 0: his death's fade to black is on; at 0 the game loses a chance (the scene resets)
    bool onGround;
    bool haveCheckPoint; // a checkpoint was stored: he comes back there when he's down
    S32 placeTries;      // making him failed this many frames running
    F32 downTimer;     // how long he's been down (dying or gone)
    F32 hurtTimer;     // EvilEngine damage hurts him at most this often
    F32 spinTimer;     // > 0: spinning (B pressed while he's played)
    xEnt* spinHit[8];  // NPCs this spin hit already
    S32 spinHitCount;
    F32 springTimer;   // > 0: just launched by a springboard (not again until it runs out)
    bool hiddenByEvent; // an Invisible event hid him (until Visible)
};

#endif

#endif
