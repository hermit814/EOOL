# Every game in the Ratatouille prototype (`--allgames`)

`python3 configure.py rat --allgames` builds the Ratatouille prototype with Rise of the Underminer's and The
Incredibles' players, NPCs, conditional variables and asset types added. It defines `ALLGAMES_SUPPORT=1`, links the
units in `ALLGAMES_UNITS` (configure.py) from source after the game's own, and is a modded build like `--crash`
(`--non-matching`): without the flag, every build is unchanged and still matches. The flag is for the Ratatouille
build only; `include/prefix.pch++` stops any other build that sets it.

The code is in `src/Engine/Game/allgames`. The Incredibles' code comes from the CC0 Incredibles decompilation; code
only it has goes in `src/Engine/Game/in` as it's ported, as the README's layout says.

The port is in stages. This page says what each one covers and which are done.

## Brains

A MINF asset's `BrainID` and an ATBL asset's constructor are the hash (`xStrHash`) of a brain's name, like
`NPC_TYPE_THIEF` or `PLAYER_TYPE_REMY`. With `--allgames`, Ratatouille's brain table (`g_brainTable`,
zAssetTypes.cpp) also has every Rise of the Underminer and Incredibles brain, as `eBrainType_ROTU_...` and
`eBrainType_IN1_...` values after Ratatouille's own (zBrainTypes.h). Their names are in
`allgames/zAllGamesBrains.h`.

A name an earlier game shares with a later one gets the earlier game's suffix, so each name picks one game's brain.
The order is The Incredibles, Rise of the Underminer, Ratatouille:

| Name in the earlier game | Shared with | Name here |
| --- | --- | --- |
| `NPC_TYPE_SHOOTER` (The Incredibles) | Rise of the Underminer | `NPC_TYPE_SHOOTER_IN1` |
| `PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT` (The Incredibles) | Rise of the Underminer | `PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT_IN1` |

Rise of the Underminer shares no brain name with Ratatouille, so no name needs `_ROTU`. `NPC_TYPE_UNKNOWN` is every
game's and stays as it is. The Incredibles' own misspellings (`NPC_TYPE_MISSLE`, `NPC_TYPE_STREAMER` for the fire
streamer) are kept, since they're what its assets hash.

So an Incredibles asset that names `NPC_TYPE_SHOOTER` gets Rise of the Underminer's shooter here. To get The
Incredibles' shooter, its MINF (and ATBL) must name `NPC_TYPE_SHOOTER_IN1`.

`zAllGames` (allgames/zAllGames.h) says which game a brain came from and hands each one to that game's ported code:

- An ATBL asset with another game's player brain makes that player (`zAllGames_CreatePlayer`), and its table.
- An ATBL asset with another game's NPC brain gets that NPC's table (`zAllGames_CreateAnimTable`).
- A brain whose code isn't ported yet still loads: its ATBL gets the plain table Ratatouille's own brains get when
  they have none (`zICompLogic::CreateAnimTable`), no player or NPC is made, and the log says
  `allgames: <brain>'s player/NPC isn't ported yet`, once per brain.
- An `Enemy:IN2:...` NPC whose MINF names a brain the IN2 NPC manager has no type for isn't created, and the log
  says `allgames: NPC 0x... MINF brain (...) has no IN2 NPC type here` (before, its index ran past the manager's
  tables).

## MINF parameters

A MINF asset's parameters (`xModelAssetParam`, after its model instances) are read by each NPC's and player's own
setup code, by name (`get_parameter("HitPoints", ...)` in The Incredibles, the same in Rise of the Underminer). They
come with each player and NPC as its code is ported, with the same names and defaults as in its own game.

## Conditional variables

A COND asset names its variable by the hash of the variable's name (`zVarEntry::varNameID`), so the three games'
lists combine by name. With `--allgames`, Ratatouille's list (zVar.cpp) also has:

- Rise of the Underminer's: `Upgrade MrI Health`, `Upgrade MrI Nuke`, `Upgrade MrI Melee`, `Upgrade MrI Throw`,
  `Upgrade MrI Slam`, `Upgrade Fro Health`, `Upgrade Fro Nuke`, `Upgrade Fro Melee`, `Upgrade Fro Freeze Ray`,
  `Upgrade Fro Ice Glide`, `Is One Player`, `Is Mr I AI Helper`, `Is Frozone AI Helper`, `Is Helper Loose Follow`,
  `Is Helper Close Follow`, `Is Helper Guard`, `Is PAL`, `Should Show Bonus Option`, and `Is Language US`, `UK`,
  `DE`, `JP`, `KR`, `RU`, `ES`, `IT`, `FR`.
- The Incredibles': `Vibration is on` (its one player's vibration; here, player 1's).
- Scooby-Doo! Night of 100 Frights': 100 more (`allgames/zAllGamesN100FVars.h`, in that game's order): `Chances`,
  `Scooby Snacks`, `Master Volume`, the gadgets (`Bubble gum` ... `Shovel`, `Lightning bolt stun`), `IsSneaking`,
  `Map Item Recieved` (its spelling), `R001`/`S001`/`E001`/`F001 Unlocked`, the letter pieces (`F Piece Collected`
  ...), `Monster Token 1` to `21`, the 26 `Warp Point ...`, `Defeated Mastermind`, `AllSnacksBonus open` and
  `Cinematic 1` to `14 Unlocked`.

Every other Incredibles, Rise of the Underminer and Night of 100 Frights variable has the same name as one
Ratatouille already has (Night of 100 Frights shares `Sound mode`, `Music Volume`, `SFX Volume`, `Memory Card
Available`, `Vibration is on`, `Letter of scene` and `Room`).

Night of 100 Frights' variables read its game state (the player's inventory, level stats, warp points and unlocks),
which Ratatouille doesn't have. They read it from `gAllGamesN100F` (`zAllGames.h`), which its code will fill once
it's ported, and which a new game clears; until then they're 0. Ratatouille has no master volume (only music and
effects groups), so `Master Volume` is always full (10).

The language, PAL and bonus variables work as in Rise of the Underminer. The ones about Mr. Incredible and Frozone
look for Rise of the Underminer's players among the scene's players (`zAllGames`); until those players are ported,
they find none and are 0 (`Is One Player` counts the human players there are).

## Events and text variables

Each older game's events (the `en_xEventTags` a link sends) and text variables (`{var:...}` in text, `var_text` in
`zVar.cpp`), game by game:

- **Rise of the Underminer**: its events are Ratatouille's, the same 1,110 in the same order (checked against the
  rotu decomp's `zEvent.h`), so its links work as they are and there's nothing to add. Its text variables have
  Ratatouille's names, but six read other things: `Experience0`/`1`, `XPtoUpgrade0`/`1` and `UpgradePoints0`/`1` are
  Mr. Incredible's (0) and Frozone's (1), and show the maximum, 0 and 0 once that player is fully upgraded or has
  the master cheat on (`zAllGames_ROTUVarText`). The plain names read Mr. Incredible and Frozone when the scene has
  either of them, so Rise of the Underminer's text works as it did, and Ratatouille's players otherwise; `_RAT` and
  `_ROTU` after a name (`Experience0_ROTU`) always read that game's.

## INI variables

Each older game's INI keys (the `xIniGet*` reads, mostly in `zMain.cpp`), game by game:

- **Rise of the Underminer** (checked against the rotu decomp): every key it reads, Ratatouille's build reads too,
  but for two, added under `ALLGAMES_SUPPORT` in `zMain.cpp`:
  - `StopCurrentConversation`: 1 cuts the current conversation off when another starts; 0 queues the new one. Rise
    of the Underminer's default is 1; without the key, the build keeps Ratatouille's own way, 0.
  - `option_vibration_p2`: player 2's vibration (0 or 1), as `option_vibration_p1` is player 1's. Default 0.

  Seven keys both games read have other defaults in Rise of the Underminer; they only matter when the INI leaves the
  key out, and the build keeps Ratatouille's: `EnableHUD` (1 there), `EnableHelperAI` (1; a party turns the helper
  AI on anyway), `SkipAsserts` (1), `ScrFxLetterBoxSize` (50), `g.Gravity` (45), `g.DamageInvincibility` (0.5) and
  `MNUD` (`MNUI`).

## Asset types

Rise of the Underminer's asset types are all already Ratatouille's (the engine's asset type table is shared). The
Incredibles has two more, added with `--allgames`:

- `CRV ` - a curve (`xCurveAsset`, Core/x/xCurveAsset.h from The Incredibles); its points are set up when it loads.
- `DTRK` - one of Dash's tracks. Its data loads as packed; the tracks themselves (`zDash::track`) come with Dash.

Base and dynamic object types that only the other games have (The Incredibles' trains, turrets, duplicators, dash
tracks and cameras; Rise of the Underminer's freezable objects) come with the stage that ports their code. Rise of the
Underminer's boss brain effect (`effect:Boss Brain`, base type `eBaseTypeBossBrain`) and its `UI_GenericHUDManager`
custom UI came with its NPCs.

One asset type means different things in two games: The Incredibles' `NGMS` (navigation mesh) has a different
layout from Ratatouille's and Rise of the Underminer's. It's handled with The Incredibles' NPCs, which are what use
it.

## Stages

1. **Done**: the flag and module, the combined brain table, the combined conditional variables, The Incredibles'
   extra asset types, and loading without failing for brains not ported yet.
2. **Done**: Rise of the Underminer's NPCs (see "Rise of the Underminer's NPCs" below).
3. **Done (compiles; untested)**: Rise of the Underminer's players (Mr. Incredible and Frozone), their helper AI, upgrades and
   HUD, which fills in the Mr. Incredible and Frozone conditional variables (see "Rise of the Underminer's players"
   below).
4. The Incredibles' NPCs (its own NPC system, `zNPC::common` and its subclasses), into `src/Engine/Game/in`, kept
   apart from the IN2 classes that share their names, with its navigation mesh layout.
5. The Incredibles' players (Mr. Incredible's forms, Elastigirl, Dash, Violet, the Incredi-ball).
6. The SpongeBob SquarePants Movie (TSSM): its players, NPCs, MINF parameters, conditional variables and asset types.
7. SpongeBob SquarePants: Battle for Bikini Bottom (BFBB): the same.
8. Scooby-Doo! Night of 100 Frights (N100F): its players and NPCs (`zEntPlayer`/`zEntShaggy`, `zEntVillain`), their
   parameters and asset types (its conditional variables are already in).
9. The other games' object types (base and dynamic types) and anything else their assets need.

A brain ID (or other name) that an older game shares with a newer one keeps its name in the newer game and gets the
older game's suffix: `_IN1`, `_ROTU`, `_TSSM`, `_BFBB`, `_N100F`. Where The Incredibles and The Movie (both 2004)
share one, The Incredibles' keeps the `_IN1` name it already has and The Movie's gets `_TSSM`.

### Where each game's code comes from

| Game | Repository | Licence | Taken | Left out |
|---|---|---|---|---|
| The Incredibles | `incredibles` | CC0 | `src/in` | — |
| The Movie | `tssm-decomp-fork` | CC0 (its own work) | game code in `src/SB` | `include/rwsdk`, `src/rwsdk` |
| Battle for Bikini Bottom | `bfbb` | CC0 (its own work) | game code in `src/SB` | `include/rwsdk`, `src/rwsdk` |
| Night of 100 Frights | `n100f` | CC0 (its own work) | game code in `src/flat`, its game headers in `include` | `src/rwsdk`, its `rw*`/`rp*`/`rt*` headers |

The RenderWare folders are left out of every game: some of their headers carry Criterion's own text (`rtslerp.h`
has its copyright notice; the headers in `include/rwsdk` have its documentation comments), and the decompiled
RenderWare code is Criterion's library, which none of these repositories can license. The game code builds against
this repository's own RenderWare headers and `crash/zBspConvert` instead, and anything of RenderWare's it needs that
isn't there is written from librw (MIT) and public documentation.

## Rise of the Underminer's NPCs

With `--allgames`, Ratatouille builds all of Rise of the Underminer's NPCs from `src/Engine/Game/in2` under the IN2 NPC
manager it already runs its own thief and chef under:

| Dynamic type | MINF brain | Unit |
|---|---|---|
| `Enemy:IN2:Humanoid` | `NPC_TYPE_HUMANOID` | zNPCMelee |
| `Enemy:IN2:Rat` | `NPC_TYPE_RAT` | in2/zNPCRat |
| `Enemy:IN2:Chicken` | `NPC_TYPE_CHICKEN` | in2/zNPCChicken, zNPCChickenFX |
| `Enemy:IN2:Driller` | `NPC_TYPE_DRILLER` | in2/zNPCDriller, zNPCDrillMovementDust |
| `Enemy:IN2:Shooter` | `NPC_TYPE_SHOOTER` | in2/zNPCGroundShooter |
| `Enemy:IN2:Bomber` | `NPC_TYPE_BOMBER` | in2/zNPCBomber, zNPCProjectileExplodingGrub |
| `Enemy:IN2:RobotTank` | `NPC_TYPE_ROBOTTANK` | in2/zNPCRobotTank |
| `Enemy:IN2:Enforcer` | `NPC_TYPE_ENFORCER` | in2/zNPCEnforcer |
| `Enemy:IN2:Scientist` | `NPC_TYPE_SCIENTIST` | in2/zNPCScientist |
| `Enemy:IN2:BossUnderminerDrill` | `NPC_TYPE_BOSSUNDERMINERDRILL` | in2/zNPCBossUnderminerDrill |
| `Enemy:IN2:BossUnderminerUM` | `NPC_TYPE_BOSSUNDERMINERUM` | in2/zNPCBossUnderminerUM |

Also built: zNPCCombat, in2/zNPCBlurFX, zNPCFireball, zFXBossBrain, zFXFreezeNPC and zUICustomGenericHUD.

- Their MINF parameters are read by their own setup code with Rise of the Underminer's names and defaults.
- The NPC manager gets their creation data, pool sizes, freeze/thaw tables, nuke and freeze-in-radius, driller and
  dust resets, the scientist-in-danger check and the possible-actor search, all as in Rise of the Underminer.
- An NPC placed with a brain ID (not a dynamic type) is mapped to its IN2 type (`zAllGames_IN2NPCType`).
- Rise of the Underminer's code that asks for Mr. Incredible, Frozone or the other player
  (`zPlayerContainer::GetMrI`, `GetFrozone`, `zPlayer::GetOtherPlayer`) gets the scene's first and second players
  until stage 3 ports those players.
- The robot tank and drill boss check that a `UI_GenericHUDManager` exists before using it, since Ratatouille levels
  don't have one.
- `zHS_FREEZE` (a freeze hit) is added after the counted hit types, so Ratatouille's hit tables keep their size.

Limits, until a build and a run in Dolphin say otherwise:

- This is checked by compiling with clang only; it hasn't been built with CodeWarrior or run.
- zNPCCommon and the IN2 NPC base classes are Ratatouille's versions. Where Ratatouille's version behaves
  differently from Rise of the Underminer's (targeting, which player is attacked), these NPCs follow Ratatouille's.
- Freezing NPCs needs Frozone (stage 3); nothing freezes them before that.

Every edited file that ROTU or plain Ratatouille builds has `#line` directives after each `--allgames` addition, so
both still preprocess exactly as before, down to the line numbers in DEBUG asserts.

## Rise of the Underminer's players (stage 3)

### Setting a scene up with them

Ratatouille picks a scene's players the way it picks Remy's:

1. **The INI's `ScenePlayerMapping`** names the scene and its players' tags, first player first (the first is the
   human one; the other is the helper AI): `ScenePlayerMapping = XXXX PLM1 PLF1` for Mr. Incredible then Frozone
   (`PLF1 PLM1` for Frozone first). With `--allgames`, `PLM1` is Mr. Incredible and `PLF1` Frozone, Rise of the
   Underminer's own tags (`zConfiguration.cpp`).
2. **Each tag loads a player pack file named after it**, as `PLYR` loads Remy's. Rise of the Underminer keeps both
   players in one pack, its `PLYR.HIP` (its name clashes with Remy's): copy it as `PLM1.HIP` (and its localized
   file, if any, as `PLM1` plus the region code). A tag whose pack isn't there (`PLF1` here) loads nothing.
3. **The pack's ATBL assets make the players**, in the order they're in the pack (Mr. Incredible's brain
   `PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT`, Frozone's `PLAYER_TYPE_FROZONE`). A player's MINF is its own game's
   (`mr_i_bind.MINF`, `frozone_bind.MINF`, with the `mr_i_lorez_bind` and `frozone_lorez_bind` low-detail models),
   whatever tag the scene maps it to (`zAllGames_SetPlayerModel`).
4. **The scene needs one PLYR asset per player**, in the same order (Rise of the Underminer's levels have two).
   Player *n* takes the *n*th PLYR asset; one without its own is reported in the log
   (`allgames: player n (...) has no PLYR asset`) and isn't set up.
5. **The HUD**: their health, experience and nuke meters show on Rise of the Underminer's HUD (`UI_HUDManager`, in its
   levels). Without one, they play without it.

Loading prints `allgames: player n (<brain>) init` and `allgames: player n ready` for each player.

**With Ratatouille's players too** (`ScenePlayerMapping = XXXX PLYR PLM1 PLF1`: Remy, Mr. Incredible, Frozone): the
scene needs a PLYR asset for each, three here. The players make a **party** (below).

### One player, several characters (the party)

When a scene's players include another game's (more than one player, one of them not Ratatouille's), one person plays
them all, one at a time (`zAllGames_Party*` in `allgames/zAllGames.cpp`):

- **The leader** is the human controlled one, on controller 1. At the start it's the scene's first player (the first
  tag in `ScenePlayerMapping`); only that player takes a controller, and the others start out following.
- **D-pad up** hands control to the next character: Ratatouille's players first, then Mr. Incredible, then Frozone,
  then any others, each in loading order, and round again (Remy → Mr. Incredible → Frozone → Remy). A switch waits
  until the leader is standing and in control (and, for Mr. Incredible and Frozone, isn't mid-action, as in their
  game); a knocked-out player is skipped. Rise of the Underminer's own D-pad-up switching is off in a party.
- **The leader goes first in `CURPLAYERS`**, where Ratatouille's camera and code look for "the player", and is the
  only one the camera frames; the players go back to loading order before they're reset or unloaded (each matches
  the PLYR asset of its index).
- **The followers help**: Mr. Incredible and Frozone follow, fight and guard with Rise of the Underminer's helper AI
  (forced on in a party), following the leader whoever it is: for Remy, the party keeps his navigation-mesh position
  for them. While Mr. Incredible or Frozone leads, D-pad left, right and down still give the other Rise of the
  Underminer's follow, close-follow and guard orders.
  **No navigation mesh**: the helper AI goes everywhere by the scene's navigation mesh. In a scene without one
  (Ratatouille's own scenes often have none), or when a helper can't be put on the mesh at all, the helper stands
  where it is with its controls let go until the person switches to it (`zHelperAI::Update`; the log says which
  helper and why, and when it helps again). `zMeshPosition` no longer crashes without a mesh: a position is left
  off the mesh, where it is (it used to call itself for ever looking for the closest one, or read the missing mesh),
  and a player off a missing mesh isn't killed as fallen off it. Remy and Crash follow without the mesh anyway.
  Remy follows with a simple follower: he walks after the leader, jumps up after it and jumps when he's stuck (he
  doesn't fight yet).
- **At the start**: on the party's first frame, a follower more than 6 units from the leader (its own PLYR asset put it
  elsewhere) is put down behind the leader at once.
- **Stragglers**: a follower more than 25 units from the leader, or 10 below it, for a second and a half is put down
  behind the leader once it's on the ground.
- **Knocked out**: when Mr. Incredible or Frozone is the leader and goes down, the next character standing takes over.

The log says `allgames: party of n started; D-pad up switches` and `allgames: party leader is now <brain>` at each
switch.

### Crash as a player (PLC1, with `--crash`)

With the Crash support built in too, **`PLC1`** in a scene's `ScenePlayerMapping` line makes Crash Bandicoot one of
its players: on his own (`XXXX PLC1`), as Remy can be, or with the others (`XXXX PLYR PLM1 PLF1 PLC1`), anywhere in
the line.

- **His pack, `PLC1.HIP`,** is loaded with the scene's other player packs (`zPlayerLoadHIP`; the log says
  `allgames: scene <scene> Crash player: pack PLC1 loaded`), and holds only Crash's NSF entries. Make it in Industrial
  Park: *Import Crash NSF...* with **Crash player pack** checked takes from an NSF only Crash (the GOOL executable with
  exec map index 0) and every entry he refers to; save the archive as `PLC1.HIP`. No CENT is needed (and none should
  make the main object: it would fight the player for him).
- **A PLYR asset places him**, as it does every player: his player comes after the others in `CURPLAYERS`, so he
  takes the scene's last PLYR asset (the first when he's alone). He starts where it is, facing its yaw.
- **His player** (`zCrashPlayer`, `allgames/zAllGamesCrashPlayer.cpp`) is a `zPlayer` that stands in for the GOOL
  object: it isn't drawn and doesn't move by itself, but every frame goes where Crash is and faces his way. So
  Ratatouille's camera follows him just as it follows Remy, and pickups and NPCs find him. Anything else that
  moves the player (a teleport, a checkpoint, the party bringing a straggler back) moves Crash there. Its PLYR asset's
  model isn't used; it gets one tiny invisible triangle so that code reading a player's model finds one. It's a
  `zCommonPlayer`, as Remy is, because Ratatouille's code takes every player for one (the camera's floor tracking,
  interactions, pickups and the HUD read its actions and health); it's made zeroed, with a health of its own (100), and
  none of Remy's actions run. Without a PLYR asset of his own he starts at the scene's first one (the log says so).
- **Controls**, when he's the human player: the stick moves him, relative to the camera; A is cross (jump), B square
  (spin), X circle (a spin too, as in Crash), Y triangle. The D-pad isn't his (in a party, D-pad up switches
  characters).
- **Triggers**: his player checks the scene's triggers as a player's update does (`zPlayer::CollideTrigger`), from
  where he was last frame to where he is, so they send their Enter/Exit events (Any, One, All) for him.
- **Events sent to his player** (its PLYR asset's ID, so he needs a PLYR asset of his own to get them):
  - control (`ControlOff`/`On`, `ControlOffNoLetterbox`), the camera focus, the light kit, `Hit`, `DamagePlayer` and
    `PlayerDeath` act as on any player (damage hurts him, as below);
  - `Visible`/`Invisible` (and the fast ones) show or hide Crash himself;
  - `Kill` and `FallToDeath` kill him as a pit does in Crash (`FALL_KILL`); he comes back as below;
  - the rest go to his GOOL object converted, as to a Crash entity (docs/crash_gool.md, "Event conversion").
  Crash is bound to his player as its proxy, so the events he receives in GOOL (from boxes, enemies, the bridge) fire
  the player's links too, converted the other way, and events he sends come from the player.
- **Springboards** (Ratatouille's `zSpringboard` bounce pads and trampolines, and springboard NPCs): he stands on them
  and they throw him as high as they throw Remy (the board's launch speed, scaled from the scene's gravity to GOOL's,
  about 20 m/s²), playing the board's launch. A chargeboard is only solid to him: it's charged by holding jump, which
  is Remy's.
- **In a party** he comes after the others in D-pad up's order (Remy → Mr. Incredible → Frozone → Crash → Remy), when
  he's alive. When he doesn't lead he follows the leader: the PlayStation D-pad direction nearest the leader's is
  pressed for him, and he jumps to go up after it or when he gets no closer. Like the others, he's put down behind
  the leader at the start and when he's left 25 units behind or 10 below it.
- **Hurt**: EvilEngine damage to his player hurts Crash as c1's enemies do: `HIT` (he loses Aku Aku's mask, or his
  life, and is briefly invincible), or `PLAYER_DAMAGE` if his executable ignores `HIT`; the first one that changes his
  state is kept for the scene, and the log names it. At most every 1.5 seconds; falling out of the level puts him back
  at once. GOOL objects hurt him as in Crash. The damage comes from Ratatouille's NPCs (they go for the first player,
  which is the party's leader, so Crash when he leads or plays alone: waiters, bugs, context-sensitive NPCs), Rise of
  the Underminer's NPCs (their attacks hit any player), and `Hit`/`DamagePlayer` events.
- **Death**: c1 ends a death from its HUD objects (they fade out and restart the level), which an EvilEngine scene
  doesn't have, so the deaths are seen in the events Crash takes (`zGoolObject.cpp`, `zGoolDeathEventDelivered`): a
  deadly one (`FALL_KILL`, `STOMP`, `SQUASH`, `EXPLODE`, `BURN`, `DROWN`, `SHOCK`, `BOULDER_SQUASH`), or a `HIT` with
  no Aku Aku mask (`health` 0) that doesn't leave him invincible half a second later. `gGoolCrashDeathTime` (2 s)
  after it, his death is over (his own code asking for c1's level restart, `levelRestart`, or for the title level,
  ends it too). Then, if the person plays him: a fade to black and the game loses a chance, as when Remy dies, so the
  scene resets (`zSceneReset`: the level's objects and the Crash level's boxes and enemies come back) and he's made
  afresh at his last checkpoint, or the start: as c1's `LevelRestart` does, his object (which c1 never kills outside
  the title screen) is sent `RESPAWN`, which his code takes back to how he starts, and put there, still. Following the party, only he comes back. If he's gone some other way
  (his object killed), he's made again after 2 seconds. No damage reaches him while he's dying.
- **His spin** (B, while he's the human player) hurts EvilEngine's NPCs within a meter of him for half a second, once
  each, as a player's melee attack (`zCombatDamage`); his spin hits GOOL objects as in Crash. Ratatouille's NPC
  entities are found in the NPC grid (they're in none of the scene's entity lists), and they're solid to him there too.
- **When he's down** (his object dying or gone) he comes back after two seconds, at the last checkpoint the scene
  stored or else his PLYR asset's position.

EvilEngine's entities and GOOL objects hurt each other the same way whatever the players are (docs/crash_gool.md):
players' and NPCs' attacks hit GOOL objects as Crash's spin does, and GOOL enemies hurt the players and NPCs that touch
them.

Mr. Incredible (`zMrIncrediblePlayer`) and Frozone (`in2/zFrozonePlayer`) are built on Rise of the Underminer's
version of the shared player classes, which differs from Ratatouille's in about 2,000 lines:

- `zPlayer` and `zCommonPlayer`: Rise of the Underminer's have jumps (`zJump`, `zPlayerJump`, `zHelperAIJump`), the
  helper AI, navigation-mesh positions, the HUD meters, upgrades, teleporting next to the other player and
  switching which player is human; their update, move and collision code differs, and so do the bits of their flags
  (`zPlayerFlags` from bit 16, `uCommonPlayerFlags` from bit 13).
- The actions (`zPlayerAction`): Rise of the Underminer's point at a `zCommonPlayer`, have other virtual functions,
  and its common actions (walk, run, jump start, nuke, defeated and the rest) are different classes from
  Ratatouille's with the same names.

So they don't go on Ratatouille's classes directly. The plan, done in steps:

1. **Done (compiles; untested)**: a Rise of the Underminer layer under `allgames/`, between Ratatouille's `zCommonPlayer` and the two players:
   Rise of the Underminer's extra base-player state and functions, its versions of the update, move and collision
   functions where they differ, and its own action base and common actions, under names that don't clash with
   Ratatouille's. Remy and Ratatouille's other players keep Ratatouille's classes unchanged.
   - Flags: the layer keeps Ratatouille's bit for each flag both games have, so Ratatouille's code and the layer
     agree; the flags only Rise of the Underminer has (`onMesh`, `attemptTeleport`, `noStandFloorEnts`) get bits
     Ratatouille doesn't use.
2. **Done (compiles; untested)**: Mr. Incredible and Frozone, their actions and the helper AI on that layer, made
   when an ATBL asset names their brain (as Remy is). Stage 2's `GetMrI` and `GetFrozone` find them by brain.
3. Freezing, then lifts and ice bridges:
   - **Done (compiles; untested)**: freezing. Rise of the Underminer's freezable objects (`in2/zFreezableObject.cpp`,
     `game_object:FreezableObject`) build as they are and are in `ALLGAMES_UNITS`; the scene sets them up and runs
     Frozone's frost and blast effects (`zFrostEffect`, `zFrozoneBlast`, which Ratatouille already builds) and the
     frozen-NPC effect, under `ALLGAMES_SUPPORT` in `zScene.cpp`. Frozone's freeze ray freezes stage 2's NPCs and these
     objects.
   - **Done (compiles; untested)**: lifts (Mr. Incredible) and ice bridges (Frozone): `interaction:Lift`,
     `interaction:Ice Bridge`, in `allgames/zAllGamesInteractions.cpp`, declared in `zInteraction.h` under
     `RAT && ALLGAMES_SUPPORT`. In Rise of the Underminer they're interactions whose base class checks the trigger and
     starts the player interacting; Ratatouille keeps that in `zTriggerInteraction`, so they're built on it
     (`zIN2Interaction`), which reads their assets (Rise of the Underminer's interaction asset layout: the trigger ID
     right after the dynamic asset header) and starts them as Rise of the Underminer did: it shows the prompt, and the
     interact button starts it. Ratatouille's interaction manager (`zInteraction.cpp`) sets them up, resets, updates
     and draws them; it has no post-update, so the ice bridges' (which turns a finished bridge's collision on) runs at
     the end of its update. `IN2_HAS_LIFTS` is 1, so Mr. Incredible's lift and Frozone's bridge actions use them.
   (The HUD meters, upgrades and the Mr. Incredible and Frozone conditional variables came with step 2.)

### The layer (step 1)

`allgames/in2/`, everything in `namespace in2`:

| File | What it is |
|---|---|
| `zIN2Player.h` | `in2::zPlayer` (on Ratatouille's `::zCommonPlayer`) and `in2::zCommonPlayer`: Rise of the Underminer's extra state and functions, its jumps, and `AsPlayer` |
| `zIN2Player.cpp`, `zIN2CommonPlayer.cpp` | Rise of the Underminer's side of `zPlayer.cpp` and `zCommonPlayer.cpp`, without the functions whose bodies are the same in Ratatouille (those are inherited) |
| `zIN2PlayerAction.h/.cpp`, `zIN2CommonPlayerActions.h/.cpp` | Rise of the Underminer's action base, action manager and common actions (walk, run, jump, nuke, defeated and the rest) |

These were generated from the Rise of the Underminer side of the shared files (resolving only the `RAT`/`ROTU`
conditionals), then changed by hand to build on Ratatouille's engine; each hand change is marked `ADDED (evilengine`.
The main ones:

- The other player can be one of Ratatouille's, so the code that reached Rise of the Underminer members through
  `CURPLAYERS` or `GetOtherPlayer` goes through `in2::AsPlayer` (NULL for a player that isn't the layer's) and skips
  it.
- The footstep effects are Ratatouille's (`zCommonPlayer::StepFX`, inherited).
- `zCombat::Init` takes Ratatouille's argument order.
- Flags: see above; `Set_walkingOn` uses Ratatouille's bit 17.

Shared files changed for it, all under `ALLGAMES_SUPPORT` with `#line` after each change (Rise of the Underminer and
plain Ratatouille preprocess exactly as before):

- `zPlayer.h`, `zCommonPlayer.h`: the layer's classes are friends.
- `zPlayerInput.h/.cpp`: Rise of the Underminer's buttons (d-pad, interact, triggers) and its human/helper-AI
  control. Players start human controlled, so Ratatouille's behave as before.
- `xCam.h`: `xCamGroup::get_dist_in_front`.
- `zMeshCollision.h/.cpp`: `zSweptCircle` moves into the header (same layout as Ratatouille's own).
- `in2/zHelperAI.h` and the three HUD meter headers (`in2/zHud*.h`): in `namespace in2`.

### Mr. Incredible and Frozone (step 2)

Also in `allgames/in2`, generated the same way from Rise of the Underminer's `zMrIncrediblePlayer`, `zFrozonePlayer`,
their action files, `zHelperAI.cpp`, the three HUD meters and Frozone's effects (`zFXFrozoneSkis`, `zFXFrozoneDodge`,
`zFXScreenCrack`), as `zIN2...` files. All 15 layer and player units are in `ALLGAMES_UNITS`.

- An ATBL asset whose brain is `PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT` or `PLAYER_TYPE_FROZONE` makes that player
  (`zAllGames`), added to the scene's players like Remy. Their MINF parameters are read by their own code, with Rise
  of the Underminer's names and defaults.
- The Mr. Incredible and Frozone conditional variables (upgrade levels, which one is the AI, the helper's
  follow/guard state) now answer from these players.
- Jaws: Rise of the Underminer's jaw data numbers its speakers 0 (Mr. Incredible) and 1 (Frozone), and the speaker is
  stored in the data, so the two players pass those numbers.
- Lifts and ice bridges (`zLift`, `zIceBridge`) are Rise of the Underminer object types that aren't ported yet
  (`IN2_HAS_LIFTS` is 0): the interaction types exist (`zInteraction.h`), and the checks that would look at one see
  none.
- Shared headers changed for it, under `ALLGAMES_SUPPORT` with `#line`: `zInteraction.h` (the lift and ice bridge
  interaction types), `zHud.h` (the HUD elements' text, which the meters use), `zCommonPlayer.h` (`MAX_EXP_POINTS`).

Limits: checked with clang only (MASTER); not run. What they call that only Rise of the Underminer's build defined
is covered under "Linking" below.

### Linking

The first `--allgames` build's link errors, and how they're met:

- Rise of the Underminer's two-player HUD (`UI_HUDManager`, which the players, the HUD meters, the helper AI and the
  pickups fill) is `allgames/in2/zIN2UICustomHUD.cpp`, copied from `in2/zUICustomHUD.cpp` into `namespace in2` with its
  header (`in2/zUICustomHUD.h`). `zUICustom.cpp` makes it for a scene's `UI_HUDManager`, and `zSceneExit` forgets it,
  so a Ratatouille scene has none. It looks at the players through `AsPlayer`, skipping Ratatouille's.
- `zTurretSmoke.cpp` (the robot tank's turret smoke) and `zCombatCombo.cpp` (Mr. Incredible's combo counter) are in
  `ALLGAMES_UNITS`.
- Units Ratatouille builds but doesn't link (not in its splits) are added to the link by `ALLGAMES_SHARED_UNITS` when
  the target version's splits leave them out: `xLaserBolt.cpp` (every Ratatouille version) and `zFXPunchSnow.cpp`
  (its DEBUG).
- Rise of the Underminer-only functions in shared files are built for `ALLGAMES_SUPPORT` too:
  `zEconomics::GivePlayerXPFromNPC` and `GivePlayersHealthFromNPC` (with `AwardXP::healthReward`),
  `zPickup::GenerateExtra` and `SpawnExtra` (a nuke pickup reaches the HUD only when the scene has one),
  `zForceFieldEffect::impact_surface`, `ImpactSimple`, `Impact` and `SetShieldColor`, and
  `zNPCCommon::RegisterOurDeath` and `GetGenericRumbleType`, and `zThrowableSystemDrop` (Mr. Incredible dropping
  what he carries). The HUD's `zSceneSwitchedPlayersOnInit` and `zSceneRestorePlayersOnInit` are defined in
  `zScene.cpp` as Ratatouille's answer: its scenes never swap the two players' sides.
  `zPlayer::IsUsingRightHUD` is defined in `zAllGames.cpp` (Rise of the Underminer's players answer for themselves).
- `zPlayerInput::Update` picks human or helper AI update with an `if` instead of its member-function pointer, whose
  runtime helper (`__ptmf_scall`) Ratatouille doesn't link.
- The driller's check that Mr. Incredible is super slamming, and the frozen NPCs' throw damage (`zNPCMelee`), cast
  `CURPLAYERS.GetMrI()` to Rise of the Underminer's global `zMrIncrediblePlayer`, which this build doesn't have (its
  Mr. Incredible is `in2::zMrIncrediblePlayer`, and the player can be one of Ratatouille's). They ask
  `zAllGames_ROTUSuperSlamming` and `zAllGames_ROTUSetFrozenThrowDamage` instead.

- Ratatouille's `zCombat::Init` fills in hierarchy bounds that `zCombat::Setup` allocated; Rise of the Underminer's
  allocates them itself and has no `Setup` call. Its NPCs (`zNPCCombatSetCombat`) and players (`InitCombat`) call
  `Setup` first here, as Ratatouille's players do. (Without it a ROTU NPC's combat setup wrote over memory, and a level
  with ROTU NPCs froze on the loading screen.)
- Damage between players and IN2 NPCs (`zCombatDamage`): Ratatouille sends every NPC's damage through its NPC logic
  (`zINPC`), which only its NPC entities (`eBaseTypeNPCEntity`) have. With the flag, an IN2 NPC (`eBaseTypeNPC`, Rise
  of the Underminer's) gives and takes damage as in that game (`zNPCCommon::damage`), so Remy can hit them and be hit.
- One player: Rise of the Underminer's code always has two players and asks for the second. With the flag,
  `CURPLAYERS[i]` past the last player gives the last player, and the health an NPC drops on death goes to the
  players there are.
- Loading a level prints progress to Dolphin's log (OSReport lines starting `allgames:`): the NPCs counted and placed,
  each NPC type's pool, the setup steps, and any out-of-memory failure, which a build without asserts otherwise
  doesn't report.

Checked with clang (no new errors with the flag, and the same preprocessed code as before without it, for Rise of the
Underminer and Ratatouille); the link itself is checked by building.
