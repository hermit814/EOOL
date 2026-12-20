#ifndef ZGOOLENV_H
#define ZGOOLENV_H

// What GOOL objects collide with in the EvilEngine scene.
//
// GOOL objects that stop at solid matter (c1 TransSmoothStopAtSolid, cSolid) collide with:
//   - Crash scenery and each other, as on the PS1 (cSolid);
//   - JSP scenery: the scene's level geometry (its environment's JSPs);
//   - platform assets and simple objects with collision on: their collision models, or
//     their bounds when they collide by bound; Ratatouille's springboards too;
//   - players and NPCs (visible, not collision-inhibited): their bounds.
// and nothing else. (The other way round, players and NPCs collide with GOOL objects
// through zGoolCollide.)
//
// Floors: cSolid asks for the highest floor under an object (a ray straight down) and
// treats it like a floor cell of Crash scenery, so objects land, stand and walk on it.
// Walls and ceilings: after every step of a move, a sphere around the object's body is
// pushed out of them (walls sideways; ceilings down, stopping a jump).
// An object that leaves the Crash level's zones over EvilEngine ground doesn't fall to its
// death: it lands on the ground.
// Riding: an object standing on a platform, simple object, player or NPC moves and turns
// with it (gGoolRideEntities).

#include "types.h"

extern S32 gGoolSolidJSP;      // JSP scenery is solid to GOOL objects (default 1)
extern S32 gGoolSolidEntities; // platforms and simple objects with collision are (default 1)
extern S32 gGoolSolidCharacters; // players and NPCs are (default 1)
extern S32 gGoolRideEntities;  // objects standing on them are carried (default 1)

// Installs the gGoolHost hooks (stepBegin, solidFloorY, solidPushOut)
void zGoolEnv_Install();

// The EvilEngine entity obj stood on in this GOOL frame or the last one (a platform, simple
// object, springboard, player or NPC), or NULL (scenery, the air). Kept with the riders, so
// it's NULL while gGoolRideEntities is 0.
struct gool_object;
struct xEnt;
xEnt* zGoolEnv_FloorEntity(gool_object* obj);

#endif
