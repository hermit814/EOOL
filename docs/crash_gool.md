# Crash Bandicoot data and GOOL in EvilEngine

`src/Engine/Game/crash` lets an EvilEngine game load data from the PS1 *Crash Bandicoot* as
ordinary HIP/HOP assets (one asset per entry) and run its GOOL objects. GOOL ("Game Oriented Object LISP") is the
bytecode language Naughty Dog programmed every object in the game with. Events convert
automatically in both directions between GOOL and EvilEngine's link system.

Crash entities (`CENT` assets) place GOOL objects anywhere in any EvilEngine level. Crash
environments (`CENV` assets) draw world geometry (`WGEO`) and make zones (`ZDAT`) solid. Object models and sprites draw with the PS1 textures. GOOL objects
collide with EvilEngine scenery, with Crash zones' scenery where there is some, and with each other.
EvilEngine entities (the player, NPCs) collide with Crash scenery like any other level geometry.

The code is ported from the [C1 decompilation](https://github.com/wurlyfox/c1) (`c1/src`): the
GOOL interpreter and object system from `gool.c`, paging and entry lookup from `ns.c`, fixed-point
math from `math.c` and `pc/math.c`, level collision from `solid.c` and `level.c`, graphics from
`gfx.c` and `pc/gfx` (`soft.c`, `tex.c`), and the data formats from `formats/`. Function names
follow c1, so the two can be read side by side.

The module is off by default. Matching builds don't change: every edit to existing files
(`zScene.cpp`, `zBase.h/.cpp`, `zAssetTypes.cpp`, `zEnv.cpp`, `xEnt.cpp`, `zPlayer.cpp`,
`xShadow.cpp`, `xShadowSimple.cpp`) is behind `#if CRASH_SUPPORT`, and
`include/prefix.pch++` defaults it to 0.

## Building

```sh
python configure.py rotu debug --crash
ninja
```

`--crash` defines `CRASH_SUPPORT=1` for game units and registers the module's units with the
decomp toolkit project. They exist in no original DOL, so dtk's splits don't list them: a link
order callback (`crash_link_order` in `configure.py`) adds them to the DOL's link right after the
game's own units, and they compile and link from source as `<game>/Engine/Game/crash/<unit>`
(for example `rt/Engine/Game/crash/cGool.cpp`). objdiff lists them under their own progress
category, "Crash/GOOL Module", apart from the decompiled game code.

A Crash build is a modded build, so `--crash` implies `--non-matching`: `ninja` stops at the
linked DOL instead of checking it against the original's SHA-1. `zScene.cpp`, `xEnt.cpp`, `zPlayer.cpp`,
`xShadow.cpp` and `xShadowSimple.cpp` gain the module's hooks and stop matching too. Without `--crash` nothing changes.

The module needs a big-endian host with 32-bit pointers, which is what the GameCube is. GOOL
keeps pointers in 32-bit registers. The PS1's data is little-endian, so the loader byte-swaps it.

### Tests

```sh
sh tools/crash/build.sh
```

This builds the portable core (`cMath`, `cNS`, `cGool`, `cGoolHost`, `cGfx`, `cSolid`,
`zGoolCollide`, `zGoolEventBridge`) as a 32-bit freestanding Linux program and runs it against a
synthetic level made by `gen_level.py`. The level has an LZ-compressed page, a hand-assembled GOOL
executable, a zone with an entity and an octree, world geometry, a model (TGEO + SVTX) and a
texture page. The tests run twice:

- `le`: real PS1 byte order on a little-endian host.
- `be`: every field byte-swapped, with `CRASH_HOST_BIG_ENDIAN=1`. This is the same transform the
  GameCube applies, so it tests the swapping code.

Each run tests the level twice: loaded from its NSD/NSF images, then split into one buffer per
entry and texture page (as a HIP holds them), readied one by one and made into a level with
`cNSInitFromEntries`, the way EvilEngine loads Crash assets. The second pass also covers objects
in a level with no zones (they meet only the host's floors) and objects that zones don't own.

The tests cover structure layout, math, NSD/NSF loading and decompression, the VM (states, the
event service routine, event maps, frames and animation waits), spawning from zones, running out
of objects, every path through the event bridge, world and model triangles, texture decoding
(CLUTs, transparency), octree queries, a GOOL object landing on a floor and stopping at a wall,
and an EvilEngine sphere standing on, falling onto and pushing against Crash scenery.

## Crash data as assets

Every entry of a Crash level is an asset of its own in a HIP or HOP file. The asset type is the name
of the entry's format, as in the c1 decompilation's `src/formats/<name>.h`:

| Asset type | Contents |
| --- | --- |
| `CVTX` | Colored model frames (vertex-colored animated vertices) |
| `GOOL` | GOOL executables |
| `IMAG` | Images |
| `INST` | Instruments |
| `IPAL` | Palettes |
| `MDAT` | Map data |
| `MIDI` | Music |
| `PBAK` | Demo playback |
| `SLST` | Sort lists |
| `SVTX` | Model frames (animated vertices) |
| `TGEO` | Model geometry |
| `WGEO` | World geometry, drawn for the zones (`ZDAT`) of Crash environments that list it (see below) |
| `ZDAT` | Zones: collision octrees (solid through Crash environments), neighbors, entities |
| `TPAG` | Texture pages. They have no format header, but models, sprites and worlds need them for textures. |

An asset's data is the entry exactly as it was in its NSF page, in the PS1's (little-endian) byte
order: what Crash tools export as a single entry. A `TPAG` asset is the whole 64 KB texture page.
When an asset loads, it's readied in place, once: byte-swapped, with its item offsets turned into
pointers, as the PS1 did to a page's entries. Data that isn't an entry (or claims items past its
end) is reported and left out. Data in the wrong tag is reported and used as what it holds.

The scene's Crash level is every Crash asset loaded, from the scene and from persistent files. It's
made once per scene, the first time something needs it (the first Crash environment or Crash
entity). Entries find each other by the EIDs inside them, as on the PS1; two
assets holding the same EID keep the first. No NSD or NSF is read, and nothing needs to be on the
disc.

GOOL executables still create each other by exec map index. The exec map comes from the
executables themselves: a GOOL entry's header starts with its own index (Crash is 0, boxes are
0x22). Two executables that claim the same index are reported, and the first keeps it. Without
an NSD there is no level ID (it's 0) and no spawn zone. Audio (`ADIO`) isn't loaded.

## Crash entities: `CENT`

A `CENT` (Crash Entity) asset runs one GOOL object anywhere in an EvilEngine level, and stands in
for it in EvilEngine's link and event system. Fields are big-endian, like every other asset in
the HIP:

| Offset | Field | Meaning |
| --- | --- | --- |
| 0x00 | xBaseAsset | id, baseType (any value; the engine sets it), linkCount, baseFlags |
| 0x08 | `goolID` | Asset ID of the `GOOL` asset to run |
| 0x0C | `execEID` | Used only when `goolID` is 0: the GOOL executable as an EID (a packed 5-character name) |
| 0x10 | `subtype` | GOOL subtype, which picks the initial state |
| 0x14 | `flags` | `CENT_FLAG_*`, see below |
| 0x18 | `position` | xVec3 in meters (with `USE_POSITION`) |
| 0x24 | `yaw` | Degrees (with `USE_POSITION`) |
| 0x28 | `creatorID` | xBase the GOOL object sees as its creator link (0 = none) |
| 0x2C | `syncEntityID` | xEnt that follows the GOOL object every frame (0 = none) |
| 0x30 | `argc` | Number of initial arguments, 0-4 |
| 0x34 | `args[4]` | Initial state arguments, in GOOL fixed point (24.8 for most values) |
| 0x44 | entity data | With `ENTITY` only: a zone entity's own data, see below |
| ... | zone data | With `ZONE` only: what a zone gives its objects, see below |
| ... | links | `linkCount` xLinkAssets |

The old `crash:gool_object` DYNA type is gone. A `CENT` asset holds the same fields, except that
`levelID` and `execIndex` are replaced by `goolID`. The object is created through the executable's
own exec map index. If another `GOOL` asset holds that index, the entity's executable takes the slot
while its object is created; objects it creates of that index will then be the other one.

Flags:

| Bit | Name | Effect |
| --- | --- | --- |
| 0x1 | `SPAWN_ON_START` | Spawn when the scene starts. Otherwise the object spawns on `Run`. |
| 0x2 | `USE_POSITION` | Place the object at `position`/`yaw`. Otherwise it starts at its creator, or at the origin. |
| 0x4 | `ONLY_ACCEPTED` | Only events that the GOOL object acted on fire links |
| 0x8 | `INHERIT_PROXY` | Objects that this one creates send their events as this entity |
| 0x10 | `SPAWN_ZONE` | Also spawn the objects (group 3 entities) of the Crash zone the entity is in, and its neighbors (needs `ZDAT` assets) |
| 0x20 | `REQUIRE_MAIN` | c1 behavior: nothing updates until Crash exists |
| 0x40 | `SYNC_ROTATION` | `syncEntityID` follows rotation as well as position |
| 0x80 | `ENTITY` | Entity data follows `args` |
| 0x100 | `ZONE` | Zone data follows (after the entity data, if any) |

### Entity data

In Crash, a zone's entity items (ZDAT item 3 + path count + n) hold the rest of what an object
starts with. With `CENT_FLAG_ENTITY`, a Crash entity holds the same. Its type is the GOOL asset's
exec index, and its subtype is `subtype`. Fields are big-endian:

| Offset | Field | Zone entity field | Meaning |
| --- | --- | --- | --- |
| 0x44 | `spawnFlags` (U16) | `spawn_flags` | Bit 0 set: `init` holds mode flags only, not a rotation |
| 0x46 | `group` (U16) | `group` | The object's handle subtype. 3 updates; 0 is read as 3. |
| 0x48 | `spawnID` (U16) | `id` | The object's spawn slot (`pid_flags = id << 8`), which GOOL code uses to remember a box broken, a fruit taken |
| 0x4A | `pathLength` (U16) | `path_length` | Number of path points that follow (0 = none) |
| 0x4C | `init[3]` (S16) | `init_flags_a/b/c` | Mode flags a, b, c (`<< 8`). With bit 0 of `spawnFlags` clear, also the initial rotation x (yaw), y, z, 0x1000 a full turn. |
| 0x52 | pad (U16) | | |
| 0x54 | `path[pathLength]` (xVec3) | `path_points` | Path points, in meters in the scene |

The object gets these as c1's `GoolObjectSpawn` gives a zone entity's object its own:
- `obj->entity` points at the entity data, so GOOL code that follows or reads its path works.
- `path_length`, the group, `pid_flags`, the rotation and the mode flags are set.
- The object starts at the path's first point.

`USE_POSITION` still overrides the start position. `yaw` applies only when the entity data doesn't
give a rotation.

A zone entity's path points are 16-bit offsets from its zone's corner, in steps of 4 world units.
A Crash entity's points are meters anywhere in the scene. Each spawn converts them, with the world
origin and `GOOL_WORLD_SCALE`, into offsets from the first point. The step is 4 units, or coarser
for a path too long to fit. The host hook `entityPathBase` gives GOOL that origin and step for
entities with no parent zone.

### Zone data

The rest of what an object takes from its zone comes from the zone's header and box. With
`CENT_FLAG_ZONE`, a Crash entity supplies these, 128 bytes, big-endian:

| Offset | Field | Zone field | Meaning |
| --- | --- | --- | --- |
| 0x00 | `zoneFlags` (U32) | header `flags` | 0x1 up/down (node tests), 0x2 bottom not solid, 0x4 water, 0x8 boxes wait by location, 0x2000 spawns not saved, 0x20000 solid top, 0x100000 no walls |
| 0x04 | `boundsMin` (xVec3) | rect x, y, z | Meters: the zone's box... |
| 0x10 | `boundsMax` (xVec3) | rect + w, h, d | ...and its far corner |
| 0x1C | `waterY` (F32) | `water_y` | Meters: the water surface (with 0x4) |
| 0x20 | `objectColors[24]` (U16) | `object_colors` | Lighting: light matrix [9], color RGB, color matrix [9], intensity RGB; 0x1000 is 1.0 |
| 0x50 | `playerColors[24]` (U16) | `player_colors` | The same, used when the object is Crash (the main object) |

The object gets a zone of its own made of these, as a zone entity's object has its zone:
- Its lighting colors are set at spawn, and restored after invincibility flashing.
- GOOL code reading its zone's flags, water or box sees them.
- An object outside the level's zones that falls below the box's bottom lands on it. With 0x2 it
  falls on and is killed, unless EvilEngine ground is under it.
- With 0x20000 the bottom height also limits ceilings. This follows C1's code (`rect->y`).
- Objects it creates share the zone.

The zone isn't in the level: it has no octree (only Crash environments' zones are solid), no
neighbors, and is never the current zone. An object in it keeps it when it moves into a level
zone (C1 would switch it to that zone), and zone changes never terminate it. Without zone data, a
Crash entity's object has no zone and neutral colors (light and color matrices identity,
intensity 1.0).

A Crash entity doesn't belong to any Crash zone. Its object can be placed anywhere, needs no
`ZDAT` assets, and lives until the scene, its own code or an event ends it. c1 terminates the
objects of zones that stop being neighbors; the host's `zoneKeep` hook exempts Crash entities'
objects. With no zones at all, objects still stand on and run into EvilEngine's scenery (JSPs,
platforms, simple objects, players, NPCs) and each other, and with Crash environments' solid zones
where there are some. Before, an object outside
every zone just moved through everything.

The first Crash entity in a scene starts the GOOL runtime. After that, GOOL steps at the PS1's
30 Hz from `zSceneUpdate`. The scene's exit releases everything: the level's table, the object pool
and the bridge's state all live in the scene heap. The assets themselves stay as loaded.

These EvilEngine events control the object itself, and GOOL doesn't see them:

| Event | Effect |
| --- | --- |
| `Run` | Spawn the object if it isn't running. If it is, the event goes to GOOL. |
| `Destroy` | Terminate: GOOL gets its terminate event, then the object is killed |
| `Reset` | Respawn the object if it was running. Scene resets send this event to every object. |
| `Enable` / `Disable` | Resume or pause the object |
| `Visible` / `Invisible` | Show or hide the object |

Every other event goes to GOOL.

## Crash environments: `CENV`

A `CENV` (Crash Environment) asset is the Crash scenery of a scene: a list of `ZDAT` assets
(zones). Each zone draws the `WGEO` assets (world geometry) its own header lists, which are found
by EID among the loaded `WGEO` assets. Each zone's octree is what's solid. Fields are big-endian:

| Offset | Field | Meaning |
| --- | --- | --- |
| 0x00 | xBaseAsset | id, baseType (any value; the engine sets it), linkCount, baseFlags |
| 0x08 | `flags` | `CENV_FLAG_*`, see below |
| 0x0C | `zoneCount` | Number of zones |
| 0x10 | `zdatIDs[zoneCount]` | `ZDAT` asset IDs |
| 0x10 + 4 * zoneCount | links | `linkCount` xLinkAssets |

| Bit | Name | Effect |
| --- | --- | --- |
| 0x1 | `START_HIDDEN` | Zones start with visibility 0 (otherwise 1, drawn) |
| 0x2 | `START_NOT_SOLID` | Zones start not solid |

**Worlds.** A zone header lists up to 8 worlds by EID, as in Crash. Include those `WGEO` assets
(and the `TPAG` assets their textures use) in the scene; any world a zone lists that isn't
loaded is logged and left out.

**Drawing zones in and out.** Like the PS1, an environment only draws its current zone and that
zone's neighbors; the rest aren't drawn. It starts at its first zone
(the first one listed that's loaded). After that it follows the players (their midpoint,
`cameraPlayersMidpoint`, or the camera when that isn't set) through the zone headers' neighbor
lists. Only neighbors the environment also lists count. If the players turn up in a listed zone
that isn't a neighbor (a respawn, a warp), it moves there directly; between zones, nothing changes.
Put a level's zones in the order the player meets them, first zone first, and make sure each
zone's neighbor list names the zones around it, as Crash's do.

**Drawing.** The worlds of every loaded, shown zone draw each frame (`zGoolRender`, RenderWare
immediate mode). When the environment starts, each of its worlds' polygons whose textures don't
animate are converted once into a mesh (meters, PS1 colors, UVs) grouped by texture. That costs
some load time and about 100 bytes per triangle for the scene, but no zone ever waits for its
worlds while the game runs, and each frame draws one call per texture. Animated polygons and backdrops (skies) are still drawn polygon by polygon.
Shadows read the same meshes, and skip worlds whose box is nowhere near them. The meshes last
until the scene ends, and are remade if `gGoolWorldOrigin` or the scale changes. (Worlds drawn
without an environment get theirs the first time they draw, freed a second after they stop.) They use the PS1 textures, animated textures (on the GOOL frame
counter), and backdrops (skies) drawn around the camera. A scene without a Crash environment
draws the current zone's worlds, as before.

**Collision.** EvilEngine entities (spheres and swept spheres) and GOOL objects collide with the
octrees of every zone an enabled environment lists (unless an event made it not solid), whether
it's drawn or not, so nothing out in a zone that isn't drawn loses its ground. It costs little:
a query only searches the octrees of zones whose box it overlaps, and GOOL objects only those
of the current zone and its neighbors. Once a scene has a Crash environment, only the zones environments list
are solid. Other `ZDAT` assets stay zones: GOOL code, the current zone and `CENT_FLAG_SPAWN_ZONE`
use them, but nothing collides with them. A scene without a Crash environment keeps every zone
solid.

Drawing and collision both go through `zGoolUnitsToMeters`, so they sit at `gGoolWorldOrigin` and
are scaled by `GOOL_WORLD_SCALE` (2.0) with the GOOL objects.

**Events.** These are sent to the Crash environment. A `ZDAT` asset as the parameter widget picks
that zone, and a `WGEO` asset picks the zones that list it. Without one, the event applies to every
zone:

| Event | Effect |
| --- | --- |
| `On`, `Visible` / `Off`, `Invisible` | Show / hide (visibility 1 / 0) |
| `JSPVisibilityIncrement` / `JSPVisibilityDecrement` | Visibility + 1 / - 1; drawn while above 0 |
| `CollisionOn` / `CollisionOff` | The zone solid / not |
| `Collision_Visible_On` / `Collision_Visible_Off` | Both |
| `CollisionReset` | Solidity as the asset starts it |
| `Reset`, `SceneBegin` | Visibility and solidity as the asset starts them |
| `Disable` / `Enable` | The whole environment not drawn and not solid / back |

The JSP events (`On`, `Off`, `JSPVisibilityIncrement`, `JSPVisibilityDecrement`) sent to the **Env**
with a `ZDAT` or `WGEO` asset as the parameter widget reach the zones holding it, as they would a
JSP. A JSP Extra Data DYNA whose `jspID` is a zone's `ZDAT` asset, or a `WGEO` asset it lists, ties
a group to that zone's visibility, as with a JSP.

## Event conversion

`zGoolEventBridge` connects the two event systems. A GOOL event is an index into an executable's
event map, shifted left by 8 (`0x300` is "hit"). An EvilEngine event is an `en_xEventTags` value.

**GOOL to EvilEngine**

- When a GOOL object run by a Crash entity (its proxy) receives an event, the event is converted and
  delivered to the proxy, so the proxy's links fire. A link `Hit -> Increment counter` on the proxy
  counts every hit that GOOL code deals the object.
- When GOOL code sends an event to a foreign object, the event is converted and sent to that
  foreign object's xBase. A foreign object is a stand-in `gool_object` (handle type
  `GOOL_HANDLE_FOREIGN`) that represents an xBase. GOOL code gets one in two ways: through the
  proxy's `creatorID`, or through its interrupter link after an EvilEngine object sends it an event.

**EvilEngine to GOOL**

- An event that reaches a proxy is converted and sent with `GoolSendEvent`. The GOOL sender is the
  other proxy's GOOL object, or a foreign stand-in for any other xBase. GOOL code can reply to it.

An event that crosses to the other side isn't sent back. Each proxy has an `emitting` flag that
stops the loop, so links fire once.

### Pairs

| GOOL event | EvilEngine event | Direction | GOOL args |
| --- | --- | --- | --- |
| `HIT` 0x300 | `Hit` | both | 1 |
| `SPIN_HIT` 0x400 | `Hit` | to EE | 1 |
| `JUMPED_ON` 0x0 | `Press` | both | 1 |
| stomp 0x1800 | `Press` | to EE | 1 |
| `TRIGGERED` 0x800 | `On` | both | 1 |
| `FALL_KILL` 0x900 | `FallToDeath` | both | 1 |
| `HIT_INVINCIBLE` 0xA00 | `HitFiltered` | both | 1 |
| `STATUS` 0xF00 | `Evaluate` | both | 1 |
| `COMBO` 0x1000 | `Increment` | to EE | 1 |
| `RESPAWN` 0x1300 | `Spawn` | both | 0 |
| `EAT` 0x1400 | `Pickup` | both | 1 |
| `BOUNCE` 0x1500 | `Bounce` | both | 1 |
| `WARP` 0x1600 | `TeleportPlayer` | both | 1 |
| `SQUASH` 0x1900 | `Killed` (to EE), `Kill` (to GOOL) | both | 1 |
| `TERMINATE` 0x1A00 | `Destroy` | to EE | 0 |
| `FLING` 0x1D00 | `Thrown` | both | 1 |
| `EXPLODE` 0x1E00 | `Explode` | both | 1 |
| `PLAYER_DAMAGE` 0x2B00 | `DamagePlayer` | both | 1 |
| `BURN`, `DROWN`, `SHOCK`, `BOULDER_SQUASH` | `DamagePlayer` | to EE | 1 |
| `LEVEL_END` 0x2900 | `SceneEnd` | to EE | 0 |

To add or override a pair at runtime, call `zGoolEventRegister(goolEvent, eeEvent, dir, argc)`. To
restore the table above, call `zGoolEventResetPairs`.

### Pass-through

An EvilEngine event without a pair still reaches GOOL. It's encoded as
`GOOL_EVENT_FROM_EE(e) = 0x80000000 | (e << 8)`. Its index is past the end of every event map, so
existing GOOL code ignores it. New GOOL code can test for it in an event service routine. The
encoding converts back exactly, so GOOL code can send any EvilEngine event this way too. A GOOL
event without a pair and without the pass-through bit has no EvilEngine meaning, and the bridge
drops it.

### Arguments

The four float parameters of an EvilEngine event become GOOL arguments in 24.8 fixed point
(multiplied by 256). GOOL arguments become parameters (divided by 256). For events going to GOOL,
the number of arguments comes from the pair, because a GOOL state takes exactly that many.
Pass-through events carry all four.

Positions convert at `gGoolUnitsPerMeter` (204800 GOOL units per meter, which makes a Crash box
half a meter).

## What's ported, and what the host provides

Ported in full: the NS entry system, with every page resident instead of the PS1's 22-page cache.
The whole level loads with the scene (64 KB a page), so it must fit in the scene's free memory.
Also LZ page decompression; byte-swapping for GOOL, zone, map, model frame, model geometry and
world geometry entries; the GOOL interpreter, with every opcode in c1; object lifetime and the
object tree; states, event service routines, interrupts and event maps; animation timing and
bounds; collision between objects and with Crash; path following; d-pad movement physics; spawn
bookkeeping; the globals block that GOOL reads and writes by index; level collision; and drawing.

Some subsystems go through `gGoolHost` (`cGool.h`). `zGoolObject` installs EvilEngine's versions,
and every hook has a fallback so that objects keep running without it:

| Hook | c1 | In EvilEngine | Fallback |
| --- | --- | --- | --- |
| `draw` | `GoolObjectTransform` (PS1 models, sprites, text) | `zGoolRender` draws models and sprites | Nothing drawn |
| `moveStopAtSolid` | `TransSmoothStopAtSolid` (`solid.c`) | `cSolid`, a port of `solid.c` | Objects move freely. `SOLID_GROUND` still lands objects on `floor_y`. |
| `zoneFindNeighbor` | `ZoneFindNeighbor` | `cSolid` | The object's zone |
| `zoneRebound`, `zoneFindNode` | `ZoneReboundVector`, `ZoneFindNearestObjectNode` | Fallback | 0 (no node) |
| `voiceCreate`, `audioControl`, `midiControl` | SPU sound and MIDI | Fallback | Silent |
| `project`, `toCamera` | Camera (`cam.c`) | Fallback | Identity |
| `levelSaveState`, `levelRestart`, `levelChange` | Level flow (`level.c`, `main.c`) | Level changes are logged and ignored, since one Crash level is loaded per scene | |
| `padRead` | Pad | GameCube pads: the first PlayStation port (the one Crash and other player-controlled objects read) is GameCube port 4, the second is port 2, so port 1 stays with EvilEngine's player. Change `sGoolPadPorts` at the top of `zGoolObject.cpp` to remap. When Crash is a player of another game's party (`PLC1`, docs/allgames.md), the party drives the first port instead (`zGoolObject_SetPadMode`), and the D-pad is relative to the camera (`gGoolCamRotXZ`). A is cross, B is square, X is circle, Y is triangle, and the stick works as the d-pad. | No buttons |

Texture pages keep their pixels as they are (they're VRAM images); only their headers are swapped.
Sort lists, audio and image entries aren't byte-swapped, because nothing reads them yet. An audio
backend can read those fields through `cLE16`/`cLE32`.

### Units and placement

Crash world space is right-handed with Y up, like EvilEngine's, so only scale and offset differ.
`gGoolUnitsPerMeter` (default 204800, so a Crash box is half a meter) converts GOOL 24.8
positions to meters, and the level's origin sits at `gGoolWorldOrigin` (meters, default 0) in the
scene. Asset positions, synced entities, foreign objects, drawing and collision all use
`zGoolUnitsToMeters`/`zGoolMetersToUnits`.

To resize everything Crash in the scene, change `GOOL_WORLD_SCALE` at the top of
`zGoolEventBridge.cpp` (it sets `gGoolWorldScale`, which can also change at run time). 1.0 is
Crash's own size, 2.0 twice as big, 0.5 half. The project ships with 2.0 (the tests check it). It scales the level geometry, GOOL object models
and sprites, and collision (EvilEngine entities against the scenery, and GOOL objects against
the level, which scale together), around `gGoolWorldOrigin`. Inside GOOL nothing changes, so
objects move and behave the same, just bigger or smaller. Every conversion goes through
`zGoolUnitsPerMeterScaled()` (`gGoolUnitsPerMeter / gGoolWorldScale`).

### The current zone

Only scenes with `ZDAT` assets have zones. c1 keeps one current zone, which decides what draws and
where collision looks. Here it starts at the first Crash entity's zone, then follows Crash (the main
GOOL object) when there is one, and otherwise the EvilEngine camera. It searches the current zone's
neighbors and then every zone of the level. With `CENT_FLAG_SPAWN_ZONE`, changing zones also does
what c1's `LevelUpdate` does: objects of zones that stop being neighbors terminate (except Crash
entities' own), and the new neighbors' objects spawn.

## Drawing

`zGoolRender_SceneRender` runs in `zSceneRenderPreFX` right after the scene's environment, with
RenderWare immediate mode (`RwIm3D`):

- **World geometry**: the shown worlds of the scene's Crash environments; in a scene without
  one, the WGEO worlds in the current zone's world list. Every polygon draws (c1 culls
  with sort lists; the z-buffer does that here). Vertex colors are the baked PS1 lighting.
  Animated textures (`anim_mask`/`anim_period`/`anim_phase`) advance with the GOOL frame counter.
  Backdrop (sky) worlds are drawn around the camera.
- **Objects**: each object GOOL drew in its last frame (the `draw` hook collects them). SVTX
  models get c1's gouraud lighting from the object's colors (light and color matrices), or flat
  colors; CVTX models use their vertex colors with the texinfo tint. Sprites are squares facing
  the camera, rolled by the object's Z rotation. Text, fonts, fragments and 2D objects are HUD
  elements and aren't drawn.
- **Textures**: each texture region (page, position, palette, opacity) is decoded once, from
  4-bit or 8-bit CLUT or 15-bit direct color, into a 4-64 pixel RGBA `RwTexture`. They're cached
  until the scene ends (up to 768). Black texels are transparent; semi-transparent texels of
  blended polygons get half alpha, as c1's PC port does.
- **Blending**: opaque polygons draw first. Blended ones (PS1 average, add, subtract) draw
  afterwards without writing depth. Subtract becomes a darken (`ZERO, INVSRCCOLOR`), since
  RenderWare has no reverse subtract. Textured polygons double their vertex colors, because the
  PS1 multiplies texels by color / 128.
- Culling is off: PS1 winding depended on screen-space projection.

`gGoolRenderWorld` and `gGoolRenderObjects` turn the two parts off. `syncEntityID` still works for
giving an object an EvilEngine model instead.

## Collision

**GOOL objects** with `STOPPED_BY_SOLID` move through `cSolidMoveStopAtSolid`, a port of c1's
`TransSmoothStopAtSolid` and everything under it: octree queries of the current zone's neighbors,
averaged floor and ceiling heights, the 32x32 wall bitmap with its circle stamps and nearest-free-
cell search, solid objects as floors, walls and ceilings, zone bottoms, and the events of special
cells (water, fire, pits, ...). Crash runs on it the way he did on the PS1. Two changes: each move
queries afresh (the PS1 reused the last query across objects), and at the small steps of a 60 Hz
host the exact step is kept when the target cell was free (c1's `fps_mode` extension).

**The player** (`zPlayer`) doesn't go through `xEntCollCheckEnv`: it sweeps its collision
spheres through the scene and then pushes them out of what they ended up inside. Both steps see
Crash scenery. `FindShortestCollision` also sweeps each sphere against the solid cells
(`zGoolSweptSphereToScenery`, reported as environment, so floors count for standing and
settling), and `FindStaticCollisions` adds the cells a sphere is inside of to its depenetration
list. A sphere resting on a cell (within 2 mm) is only stopped when moving into it, and grazing a
cell doesn't count, so sliding over the seams between floor cells is smooth.

**Other EvilEngine entities**: `xEntCollCheckEnv` also asks `zGoolCollideSphere` for the entity's bound
sphere. The solid cells it touches are merged into at most six environment collisions (the best
floor, the best ceiling and the deepest push in each horizontal direction), so
`xEntCollideFloor`/`Ceiling`/`Walls` handle Crash floors, ceilings and walls like the scene's own
geometry. A fall of more than half the radius in one frame is also checked along its path, so thin
floors aren't skipped. Pits and event cells (subtypes 1-38) aren't solid. `gGoolCollideEnabled`
turns this off.

## Shadows

EvilEngine's shadows work with Crash geometry both ways (`zGoolShadow`):

- **Receiving.** Projected shadows (the player's, NPCs', GOOL objects') gather the triangles they
  fall on in `xShadowVertical_FillCache`; the current zone's world triangles and the drawn GOOL
  objects' triangles join the scene's own, so those shadows land on Crash scenery and on GOOL
  objects. Blob shadows (`xShadowSimple`) find Crash floors under them through the scenery's
  collision.
- **Giving.** Up to `GOOL_SHADOW_MAX` (4) GOOL objects nearest the camera, within
  `gGoolShadowDistance` (30 m), cast a projected shadow of their own shape. Each is drawn into
  EvilEngine's shadow camera the way `xShadowModelRender` draws an entity's model, then
  projected onto EvilEngine level geometry, entities, Crash scenery and other GOOL objects. One
  caster's list of receiving triangles is refreshed each frame (new casters right away), as
  EvilEngine does for entities.
- Crash scenery casts no shadows, like EvilEngine's own level geometry, whose shading is baked
  into it (as Crash's is, in its vertex colors).

`gGoolShadowsCast`, `gGoolShadowsReceive` and `gGoolShadowStrength` (0.3, as for entities) turn
the parts off or change the darkness. The hooks are in `xShadow.cpp`, `xShadowSimple.cpp` and
`zScene.cpp`, behind `CRASH_SUPPORT`.

## Frame rate

With `--crash` every scene runs at 60 fps (`zScene_SetMinVSync` asks for every vertical
blank). EvilEngine's own updates follow the clock, so they keep their speed.

GOOL keeps the PS1's 30 Hz, so Crash's objects move, animate and react at their original
speed. They are drawn smoothly in between: while the scene renders, every GOOL object is
placed part way between its last two GOOL frames, by how far the clock is into the next one
(`zGoolObject_StepFraction`), then put back. EvilEngine entities that follow GOOL objects
move the same way. Position, rotation and scale are smoothed. Animation frames still change
at 30 Hz, as on the PS1. An object that moves more than 2 m in one GOOL frame (a teleport)
or has just spawned is drawn where it is. `gGoolSmoothMotion = 0` (`zGoolRender.cpp`)
turns the smoothing off.

## EvilEngine entities against GOOL objects

The other way round, EvilEngine entities collide with GOOL objects. The player's swept spheres
and depenetration and NPCs' `xEntCollCheckEnv` all use the same queries as Crash scenery
(`zGoolCollideSphere`, `zGoolSweepSphere`). Those queries now also report GOOL objects' bounds
from the last GOOL frame as solid boxes, so entities stand on GOOL objects, are stopped by them
and are pushed out of them. Blob shadows land on them too. `gGoolEntityCollideObjects` (in
`zGoolCollide.cpp`) chooses which objects:

| Value | GOOL objects entities collide with |
| --- | --- |
| 0 | none |
| 1 (default) | solid ones (solid top, sides or bottom: crates, platforms), enemies (c1 categories 0x300 and 0x400) and Crash |
| 2 | every collidable one, enemies and pickups included |

An entity never collides with the GOOL object it follows (`syncEntityID`). A no-clipping object
isn't collided with. Like the scenery, these collisions are physical only: no events pass.

**Moving objects.** Each GOOL frame, `zGoolCollide_UpdateBounds` (called from
`zGoolObject_SceneUpdate`) lists every collidable object's bound with the smoothed position it's
drawn at, and how far it moved since the last list. The queries use this list, so objects outside
Crash's own collision range (moving platforms, boulders and enemies far from Crash, or with no
Crash in the scene at all) are solid to entities too. A move of more than 2 m at once is a
teleport and counts as no move.

When an object moves into an entity faster than the entity's own collision can catch, the
nearest face of the box can be the far one, and the entity would be pushed back through the
object. So a sphere that's within the object's height and across-width, and was ahead of its
leading face before the move, is pushed out ahead of the leading face instead: a moving wall or
boulder shoves the player along rather than passing through them.

## EvilEngine and GOOL objects hurting each other

**Attacks on GOOL objects.** Players' and NPCs' attacks hit GOOL objects the way Crash's spin does
(`gGoolPlayerSpinAttack`, in `zGoolCollide.cpp`; 1 by default). Each attack sweep (`zCombat::SweepSphere`, in Remy's,
Mr. Incredible's, Frozone's and the NPCs' combat alike) also calls `zGoolAttackSweep`, which tests the swept sphere
against the same per-frame bounds. Each object it touches gets `GOOL_EVENT_SPIN_HIT` (0x400) with argument 0, from the
attacker's GOOL stand-in (`zGoolForeignFor`). An object's own code decides what that does, as for Crash: crates break or
bounce, enemies are knocked away, and so on. Its proxy also sees the converted `Hit`, so the entity's links fire. An
object is hit once a swing: a new attack, or the same attack started again, hits it again. Crash himself (the main
object) isn't: EvilEngine's attacks reach him through his player as damage (`zGoolObject_HurtCrash`, docs/allgames.md).

**GOOL enemies hurting EvilEngine's characters.** A player or NPC (visible, colliding) whose bound touches a GOOL
enemy's box (category 0x300, alive, not Crash) takes damage through EvilEngine's combat (`zCombatDamage`; Ratatouille's
NPCs through their NPC logic), `gGoolEnemyDamage` (10) at a time and at most once a second each, knocked away from the
enemy (`zGoolHurtEntities` in `zGoolObject.cpp`, every frame after the bounds are made). `gGoolEnemiesHurtEntities`
(1) turns it off. The damage comes from the enemy's CENT when it has one.

## What GOOL objects collide with

GOOL objects that stop at solid matter (c1's `TransSmoothStopAtSolid`, in `cSolid`) collide only
with these (`zGoolEnv`):

- **Crash scenery and each other**, as on the PS1.
- **JSP scenery**: the EvilEngine scene's level geometry (`gGoolSolidJSP`).
- **Platform assets, simple objects and (Ratatouille) springboards with collision on**
  (`gGoolSolidEntities`). Collision is
  on when the entity's collision type isn't none or inhibited and something checks against it
  (`CollisionOn`/`CollisionOff`/`CollisionReset` set this). Each one collides through its
  collision model when it has one, otherwise through its bound. Entities that follow a GOOL
  object (`syncEntityID`) don't block their own object.

- **Players and NPCs** (`gGoolSolidCharacters`): visible ones that aren't collision-inhibited,
  through their bounds. GOOL objects bump into them and can stand on them. NPCs are taken from the
  scene's lists and from its NPC grid (`npcs_grid`, `zGoolObject_GridNPCs`): Ratatouille's NPC
  entities are only in the grid. GOOL enemies hurting NPCs look in both too. Up to 1024 entities are
  solid at once, players and NPCs first, so a level full of simple objects can't crowd them out;
  the log reports how many are solid, and how many of those are players and NPCs.

Other entities don't block GOOL objects. The other way round, players and NPCs collide with GOOL
objects as described in the previous section.

How it fits into c1's movement:

- **Floors.** At every step of a move, cSolid asks for the highest floor under the object, using
  a ray straight down from c1's step-up height (`gGoolHost.solidFloorY`). It treats that floor
  like a floor cell of Crash scenery, so objects land, stand, walk and step up onto EvilEngine
  ground as they do on their own floors. Surfaces steeper than 60 degrees aren't floors.
- **Walls and ceilings.** After every step, a sphere as wide as the object's bound, held clear
  of the floor by the step-up height, is pushed out of walls sideways
  (`gGoolHost.solidPushOut`). Ceilings push it down and stop a jump.
- **Leaving the level.** An object that leaves the Crash level's zones over EvilEngine ground
  (within about 20 m below) doesn't fall to its death or stop at the zone's bottom. It falls
  onto the ground.
- **Riding.** A GOOL object standing on a platform, simple object, player or NPC moves and turns
  with it (`gGoolRideEntities`). Floors are found while objects move. An object whose last moves
  landed it on an entity (rather than on Crash scenery above it) is a rider, up to 32 at once. At
  the start of every GOOL frame, each rider moves by however far its entity moved since the last
  frame, swings around the entity's center by however far it turned, and turns its own heading
  (`rot.x`) the same amount. The display smoothing makes this look smooth at 60 fps. Riders are
  let go two GOOL frames after they last stood on the entity, and when either goes away. A move of
  more than 2 m or a turn of more than 1.5 radians in one frame is a jump and isn't passed on.
  Objects that never move (no velocity at all, like a resting crate with no gravity) don't look
  for floors, so they aren't carried.
- The log says how many platforms and simple objects are solid whenever that number changes
  (`N EvilEngine entities (platforms, simple objects, players, NPCs) are solid to GOOL objects`).

## No-clip

Crash (the main object, `gGoolCrash`) can no-clip like EvilEngine's players (`zGoolNoclipUpdate` in
`zGoolObject.cpp`), on the controller that plays him: GameCube port 4, or the person's controller while he's a scene's
player (`PLC1`, docs/allgames.md) and has it:

- It needs master cheats on (`globals.bAllowMasterCheats`), as the players' fly cheat does.
- On that controller, **L1 + R1 + down on the D-pad** turns it on and off, or **L2** alone when
  friendly fly (`globals.enableFriendlyFly`) is on.
- While it's on, the left stick moves the object relative to the camera (left/right flipped from
  the raw stick so right goes right on screen) at 3 m/s (4 times as fast
  with a shoulder button held). **Y** rises and **B** sinks.
- The object's GOOL code waits and it takes no part in collisions or events (`gGoolNoclipObj` in
  `cGool`), so nothing can hurt it, but it's still drawn. Zones still follow it, so objects
  spawn ahead of it as usual.
- Turning it off lets its code carry on from where it is, with no fall speed saved up.

## Built-in model viewer (clmpview)

`zModelView` is an in-game version of RenderWare's clmpview sample for the assets in the open
HIP/HOP files. It's built with `--crash`, alongside the Crash module. It picks three kinds of
asset, each by its ID in the same way. **Y** cycles the mode: **MODL** (model) > **LKIT** (light
kit) > **ANIM** (animation). The light kit lights the model and the animation plays on it,
looping. Both carry over to the next model you load. Each mode remembers its own ID and selected
digit.

It works on the active controller. Every press acts once: nothing repeats while held.

| Input | |
| --- | --- |
| Z + Start | open / close the viewer (while it's open the game ignores that controller) |
| Y | next mode: MODL, LKIT, ANIM |
| D-pad up / down | raise / lower the selected digit of the mode's asset ID |
| D-pad left / right | select a digit (column) |
| L / R | the previous / next ID of the mode's asset type in the open HIP/HOP files (wrapping) |
| A | find that asset in the open HIP/HOP files: load the model / light the model with the light kit / play the animation |
| B | remove the mode's asset: unload the model / back to the scene's lighting / stop the animation |
| left stick | rotate the model (clmpview's analog control) |
| C-stick up / down | zoom in / out |
| X | reset the view |
| Z alone | show / hide the text (on release, so Z + Start and Z + L / R don't toggle it) |

The screen shows:

- the mode;
- the ID in hex, with the selected digit in brackets, and in decimal;
- the asset's name (when the files carry names);
- whether an asset of the mode's type with that ID is open, before you press A;
- what's loaded: the model (atomics, vertices, triangles, bones and radius, as clmpview shows),
  the light kit, and the animation (time, length and bones).

The model is drawn alone, as clmpview does, on a cleared screen in front of the camera, scaled
to fit. Each atomic takes its settings from the model's PIPT entry when there is one: render
pipeline, blending, layer, light mode and the rest. The viewer finds them the way the scene does
(`PipeForAllSceneModels`): the first entry in the open PIPT assets that names the model (by ID or
by name + `.dff`) and claims the atomic's bit wins. Atomics no entry claims keep the scene's
setting or the default. The screen says how many atomics an entry set. Rigged models are posed
(by the animation, or in their rest pose: each bone where the skin was bound), evaluated with
`xModelEval` so their culling bounds are current, and drawn directly (`xModelRenderSingle`),
not into the scene's buckets. Light kits come prepared by the scene (`xLightKit_Prepare`) and are set on every atomic
of the model (`xModelSetLightKit`). Animations are evaluated as `xAnimPlayEval` does
(`iAnimEval`, then `iModelAnimMatrices` into the model's bone matrices). An animation with more
bones than the model is listed but not applied. `gModelViewEnabled = 0` turns the viewer off.
The hooks are in `xPadUpdateAllPads` (`xPad.cpp`) and at the end of `zSceneRender`, behind
`CRASH_SUPPORT`.

## When objects don't show up

EvilEngine's own logging (`xOutWarn`) is compiled out of MASTER and MASTERDEBUG builds, so the
module reports through `OSReport`, which Dolphin shows in its log window (enable the OSReport
log type). Lines start with `[crash]`. The last 16 lines are also kept in memory
(`gGoolLogLines`), next to a status block, `gGoolStatus` (level loaded or its error code, page
count, assets, spawn attempts, spawns and failures, live objects, objects and triangles drawn,
GOOL frames run), for a debugger or Dolphin's memory view.

What to look for, in order:

1. **`Crash level from assets: N entries (GOOL ..., ZDAT ..., WGEO ..., TPAG ...)`**: the scene's
   Crash level. An asset type that's missing from the count wasn't loaded: check the tags (they're
   the format names above) and that the HIP/HOP holding them is loaded with the scene.
2. **`asset 0x... isn't a Crash entry or texture page`**: the asset's data isn't an entry as it was
   in its NSF page (magic `0x0100FFFF`, little-endian), or a 64 KB texture page. **`tagged ... but
   holds a type N entry`**: the tag doesn't match the entry; it's used as what it holds.
3. **`entity 0x...: GOOL asset 0x... (name), subtype ..., flags ...`**: one per `CENT` asset in the
   scene. If there are none, the scene has no `CENT` assets. If the values look byte-swapped, the
   asset was written little-endian; GameCube assets are big-endian.
4. **`(waits for a Run event)`**: the entity doesn't have `CENT_FLAG_SPAWN_ON_START` (flag 1), so it
   spawns only when something sends it Run.
5. **`GOOL asset 0x... isn't loaded`**, **`isn't a GOOL executable`**, **`has exec map index ...`** or
   **`two GOOL executables share an exec map index`**: `goolID` must name a loaded `GOOL` asset whose
   header gives an index from 0 to 63.
6. **`spawned ... at x,y,z cm`**: the object exists. Some GOOL code looks at its zone or at the
   level and kills its object when something it expects isn't there (a zone, Crash, a path).
7. **`its GOOL object is gone`**: the object's own code (or the level, like falling out of a zone
   with no floor) killed it.
8. Spawned and alive but invisible: `gGoolStatus.drawn` counts objects drawn each frame. Objects
   draw only once their code has chosen an animation, at their GOOL position, which must be in
   front of the EvilEngine camera (`gGoolWorldOrigin` moves the whole level). Models and sprites
   need their `SVTX`/`TGEO`/`CVTX` and `TPAG` assets.
9. **`Crash environment 0x...: N of M zones found, W worlds; starts in zone I (name)`**: one per `CENV` asset, with a
   line for each `ZDAT` asset that isn't loaded and each world a zone lists that no loaded `WGEO`
   asset holds. **`N Crash textures made ahead (T in all, K KB)`**: when the level loads, every
   texture its worlds (`WGEO`, every frame of animated ones) and models (`TGEO`) use is made then,
   so a zone coming into view or an object spawning doesn't stop to make its textures (sprites'
   are still made when first drawn). **`texture cache full (...); emptied for the next frame`**:
   more than 3072 textures were needed; the cache starts over and the textures in use are made
   again (a frame or so of untextured polygons, and a hitch).

## RenderWare animation files

`SKA ` and `ANM ` assets (the asset type is the file's extension) hold RenderWare skin
animations: legacy `.ska` files and `.anm` files (RtAnim, standard HAnim keyframes, type ID 1).
They're converted when they load (`zAnimConvert`) into the SKB1 layout `ANIM` assets hold, so
they work in animation tables, `xAnimFile` and the model viewer. Keys are put on a 30 Hz clock
(two keys in the same 30th of a second keep the later one); rotations are compressed the way
SKB1 stores them; translations are stored in 16 bits with a scale per axis. Either byte order is
accepted. The reading follows librw (MIT).

## Files

| File | Contents |
| --- | --- |
| `cTypes.h` | Fixed-point geometry, entry/page/NSD layouts, zone formats, byte order |
| `zGoolLog.h` | Logging and status that work in every build (`OSReport`) |
| `cPlatform.h`, `cPlatformEE.cpp` | Memory and logging. EvilEngine's implementation uses the scene heap. |
| `cMath.h/.cpp` | c1's sin/cos/atan2/sqrt tables, distances, the PS1 random generators, matrices |
| `cNS.h/.cpp` | Readying entries (byte-swapping, offset resolution), levels made of entries, `NSLookup`, EID names; NSD/NSF images and decompression (tests) |
| `zCrashAssets.h/.cpp` | The Crash asset types and the scene's level made of them |
| `cGool.h/.cpp` | The GOOL VM and object system |
| `cGoolHost.cpp` | Default host hooks |
| `cSolid.h/.cpp` | Zone octree queries and c1's object-vs-level collision |
| `cGfx.h/.cpp` | Worlds, models and sprites as triangles; texture region decoding |
| `zGoolEventBridge.h/.cpp` | Event conversion, foreign objects, proxies |
| `zGoolObject.h/.cpp` | Crash entities (`CENT`), scene hooks and the current zone |
| `zCrashEnv.h/.cpp` | Crash environments (`CENV`): zones solid, their worlds drawn |
| `zGoolRender.h/.cpp` | Drawing with RenderWare, the texture cache |
| `zGoolCollide.h/.cpp` | EvilEngine entity spheres (resting and swept) against Crash scenery |
| `zGoolShadow.h/.cpp` | Shadows: Crash geometry receiving them, GOOL objects casting them |
| `zModelView.h/.cpp` | The built-in model viewer (clmpview) |
| `zGoolSweep.cpp` | The player's swept spheres (`xSweptSphere`) against Crash scenery |
| `zAnimConvert.h/.cpp` | `SKA `, `ANM ` to SKB1 |
| `tools/crash/` | The test harness |
