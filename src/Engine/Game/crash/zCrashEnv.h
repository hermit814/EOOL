#ifndef ZCRASHENV_H
#define ZCRASHENV_H

// "CENV" (Crash Environment): Crash scenery in an EvilEngine scene. A Crash environment lists
// ZDAT assets (zones). Each zone draws the WGEO assets (world geometry) its own header lists,
// found by EID among the WGEO assets loaded, and its octree is what's solid.
//
// Like the PS1, an environment only draws its current zone and that zone's neighbors (the ones
// it lists). Every zone it lists is solid, wherever the players are, so nothing out in a zone
// that isn't drawn loses its ground; and every world's mesh is made when the environment
// starts (zGoolRender_PrepareWorld), so moving into a zone never waits for one. It starts
// at its first zone, and follows the players
// (their midpoint, else the camera) from zone to zone through the neighbor lists; if they turn
// up in a zone that isn't a neighbor (a respawn, a warp), it moves there directly.
//
// The worlds draw with RenderWare immediate mode (zGoolRender), with the PS1's textures from
// TPAG assets, animated textures and backdrops (skies). The zones'
// octrees are what EvilEngine entities (zGoolCollide, zGoolSweep) and GOOL objects (cSolid)
// collide with. Both go through zGoolUnitsToMeters, so they sit at gGoolWorldOrigin and are
// scaled by gGoolWorldScale (GOOL_WORLD_SCALE) like everything else Crash.
//
// Once a scene has a Crash environment, only the zones environments list are solid; ZDAT
// assets that no Crash environment lists are still zones (GOOL code and the current zone use
// them) but nothing collides with them. A scene without one keeps every zone solid, and draws
// the current zone's worlds, as before.
//
// Events, sent to the Crash environment. A ZDAT asset as the parameter widget picks that
// zone, a WGEO asset the zones that list it; without one, every zone:
//   On, Visible / Off, Invisible             show / hide (visibility 1 / 0)
//   JSPVisibilityIncrement / ...Decrement     visibility + 1 / - 1 (shown while above 0)
//   CollisionOn / CollisionOff                the zone solid / not
//   Collision_Visible_On / ..._Off            both
//   CollisionReset                            solidity as the asset starts it
//   Reset, SceneBegin                         visibility and solidity as the asset starts them
//   Disable / Enable                          the whole environment: not drawn and not solid
// The same JSP events sent to the Env with a ZDAT or WGEO asset as the widget reach the zones
// holding it, as they would a JSP; and JSP Extra Data naming a ZDAT asset, or a WGEO asset a
// zone lists, ties a group to that zone's visibility, as with a JSP.

#include "xBase.h"
#include "xBaseAsset.h"

struct cEntry;
struct cGfxTri;
struct cVec;

// zCrashEnvAsset::flags
#define CENV_FLAG_START_HIDDEN    0x1 // zones start with visibility 0 (else 1)
#define CENV_FLAG_START_NOT_SOLID 0x2 // zones start not solid

#define CENV_ZONE_WORLDS 8 // a zone header lists at most 8 worlds

// The 'CENV' asset (big-endian), followed by zoneCount ZDAT asset IDs (U32), then linkCount
// xLinkAssets
struct zCrashEnvAsset : xBaseAsset
{
    U32 flags;     // CENV_FLAG_*
    U32 zoneCount;
};

struct zCrashEnvZone
{
    U32 zdatID;
    cEntry* zdat;
    S32 worldCount;                 // the WGEO assets its header lists that are loaded
    cEntry* worlds[CENV_ZONE_WORLDS];
    U32 worldIDs[CENV_ZONE_WORLDS]; // their asset IDs
    S32 visibility;                 // drawn while above 0
    S32 solid;
    S32 active;                     // the current zone or one of its neighbors: drawn
};

class zCrashEnv : public xBase
{
public:
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    void Init(zCrashEnvAsset* asset);
    void ResetState(S32 visibility, S32 solidity);
    // Applies a visibility or collision event to the zones the widget picks (a ZDAT or WGEO
    // asset), or with anyZone to them all; FALSE if the event isn't one of those, or no zone
    // holds the widget
    S32 Apply(U32 event, const void* widget, U32 widgetID, S32 anyZone);

    void Track(const cVec* at); // follows a position (GOOL units) from zone to zone
    void Activate(S32 current); // draws the zone and its neighbors, not the rest

    zCrashEnvAsset* asset;
    zCrashEnvZone* zones;
    S32 zoneCount;
    S32 current; // the zone the players are in (index; -1: none loaded)
};

// zScene's init function for 'CENV' assets
void zCrashEnv_Init(void* ent, void* asset);

// How many Crash environments the scene has
S32 zCrashEnv_Count();
// Once a frame: follows the players from zone to zone
void zCrashEnv_Update();
// Every world of every loaded, shown zone
typedef void (*zCrashEnvWorldFunc)(cEntry* wgeo, void* context);
void zCrashEnv_ForEachWorld(zCrashEnvWorldFunc func, void* context);
// Draws (emits) the worlds of every shown zone
typedef void (*zCrashEnvTriFunc)(const cGfxTri* tri, void* context);
void zCrashEnv_EmitWorlds(U32 animCounter, zCrashEnvTriFunc func, void* context);
// The Env's JSP events with a ZDAT or WGEO asset as the widget: TRUE if a Crash environment
// took it
S32 zCrashEnv_EnvEvent(U32 event, const void* widget, U32 widgetID);
void zCrashEnv_SceneExit();

#endif
