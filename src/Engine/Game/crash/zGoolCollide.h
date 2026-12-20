#ifndef ZGOOLCOLLIDE_H
#define ZGOOLCOLLIDE_H

// EvilEngine entities against Crash Bandicoot scenery.
//
// Two engine paths are hooked (under CRASH_SUPPORT):
//   - xEntCollCheckEnv (xEnt.cpp): entities that collide with spheres and xCollis results
//     (NPCs and other xEnt users);
//   - zPlayer (zPlayer.cpp): the player sweeps its collision spheres (FindShortestCollision)
//     and depenetrates them (FindStaticCollisions), so both get Crash scenery too.
//
// xEntCollCheckEnv (xEnt.cpp, under CRASH_SUPPORT) calls zGoolCollideSphere after testing
// an entity's bound sphere against the scene's own environment. The solid cells of the
// loaded Crash level's zone octrees (cSolid) that the sphere touches become environment
// collisions (xCollis with no object), so xEntCollideFloor, xEntCollideCeiling and
// xEntCollideWalls treat Crash floors, ceilings and walls like any other level geometry:
// the player and NPCs stand on them and are pushed out of them.
//
// The octree is made of many small boxes, so the touching cells are merged first: the
// best floor, the best ceiling and the deepest push in each of the four horizontal
// directions, at most six collisions per entity.

#include "xCollide.h"
#include "xMath3.h"

extern S32 gGoolCollideEnabled; // default 1

// Collisions with Crash scenery carry no object and these ids (kind 0 floor, 1 ceiling,
// 2-5 walls +x, -x, +z, -z, 6 swept), so surface lookups fall back to the default surface
// and callers that try each collision once tell them apart.
#define ZGOOL_COLLIDE_OID 0xC7A50000u

// sphere: the entity's bound sphere (meters). motion: how far the entity moved this
// frame (may be NULL); a fast fall is checked along its path so thin floors aren't
// skipped. Writes up to max collisions to coll; returns how many.
U8 zGoolCollideSphere(const xSphere* sphere, const xVec3* motion, xCollis* coll, U8 max);

// A sphere swept from start along dir (unit) for up to maxDist (meters) against Crash
// scenery. Returns 1 if it hits something sooner, with the distance travelled before
// touching and the touched point on the scenery. Starting inside reach of a cell counts
// as a hit at distance 0 only when moving toward it, so a sphere resting on a floor can
// slide along it.
S32 zGoolSweepSphere(const xVec3* start, const xVec3* dir, F32 radius, F32 maxDist, F32* hitDist, xVec3* contact);

// EvilEngine entities against GOOL objects: everything above (zGoolCollideSphere,
// zGoolSweepSphere, so NPCs, the player and blob shadows) also meets GOOL objects, as solid
// boxes (their bounds from the last GOOL frame), like Crash scenery.
//   0: off
//   1: solid GOOL objects (crates and the like: solid top, sides or bottom), enemies and
//      the main object, Crash (default)
//   2: every collidable GOOL object, enemies and pickups included
extern S32 gGoolEntityCollideObjects;
// The entity colliding now (the hooks set it), and how the host tells that it shouldn't
// collide with a GOOL object (zGoolObject: an entity that follows the object)
struct gool_object;
extern const void* gGoolCollideEntity;
extern S32 (*gGoolCollideIgnore)(const void* entity, gool_object* obj);
// And how it learns that the entity stands on a GOOL object (zGoolObject carries it along)
extern void (*gGoolCollideStanding)(const void* entity, gool_object* obj);

// The GOOL objects' bounds entities collide with: every collidable object's, as it's drawn this
// frame, wherever it is, with how far it moved since the last frame. A GOOL object moving sideways
// into an entity in its path pushes it ahead of its leading face. zGoolObject makes the list once a
// frame, after GOOL steps, while positions are smoothed; and forgets it at scene exit.
void zGoolCollide_UpdateBounds();
void zGoolCollide_Reset();

// EvilEngine players' attacks hit GOOL objects as Crash's spin does: zCombat::SweepSphere passes each
// attack sphere's sweep (meters) from a player, and every GOOL object whose bound it touches gets
// SPIN_HIT (0x400) from the player's stand-in, once per swing (a swing ends when the attack's timer
// goes back). gGoolPlayerSpinAttack: 1 (default) on, 0 off.
struct xBase;
extern S32 gGoolPlayerSpinAttack;
void zGoolAttackSweep(xBase* attacker, const void* combat, const void* attack, F32 attackTimer, const xVec3* from,
                      const xVec3* to, F32 radius);
void zGoolAttackReset();
// The GOOL enemy (category 0x300, alive, not Crash) whose box a sphere (meters) touches, if any
gool_object* zGoolEnemyTouching(const F32* center, F32 radius);

// What GOOL objects themselves collide with besides Crash scenery and each other (JSP
// scenery, platforms and simple objects) is in zGoolEnv.

// The player's collision (zPlayer, swept spheres) calls these through zGoolSweep.cpp
struct xSweptSphere;
S32 zGoolSweptSphereToScenery(xSweptSphere* sws);

#endif
