#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py rat           (or rotu, rotu eu, rat release: game, version, config)
#   ninja
#
# Append --help to see available options.
###

import argparse
import re
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# A build is a game from GAMES, its version (a region or a prototype) and a config, named GAME/VERSION/CONFIG.
# A build with a target DOL (config/<GAME>/<VERSION>/<CONFIG>/) links and checks its SHA.
# An unofficial build (UNOFFICIAL) links without one. Any other build only compiles its game's units, with no link.
# The game flags in release order, for `#if RAT || ROTU`. include/prefix.pch++ checks that exactly one is 1.
GAME_FLAGS = ["N100F", "BFBB", "TSSM", "INCREDIBLES", "ROTU", "RAT"]
GAMES = {
    "RAT": ("PROTO", None),     # Ratatouille, each game's default version and config (None: pass one)
    "ROTU": ("US", "MASTER"),   # The Incredibles: Rise of the Underminer
    "INCREDIBLES": ("US", "MASTER"),  # The Incredibles
}
# The flags that tell versions apart, for `#if IN2_SEP15`. Every version passes them all, 1 or 0.
VERSION_FLAGS = [
    "IN2_SEP15", "IN2_OCT21",
    "IN_JUL19", "IN_SEP12", "IN_SEP13", "IN_SEP16", "IN_OCT05", "IN_RETAIL",
    "PAL", "ENGLISH", "FRENCH", "GERMAN", "JAPANESE",
]
# Each game's versions and the version flags each sets
VERSIONS = {
    "RAT": {
        "PROTO": [],  # Jan 18, 2006 prototype, ratsgc_d/r/md/m.elf
    },
    "ROTU": {
        "US": [],  # GC retail, USA (GIQE78)
        "EU": ["IN2_SEP15"],  # GC retail, Europe (GIQX78, same DOL as GIQY78)
        "JP": ["IN2_SEP15", "IN2_OCT21", "JAPANESE"],  # GC retail, Japan (GIQJ8P)
    },
    "INCREDIBLES": {
        "US": ["ENGLISH", "IN_RETAIL"],  # GC retail, USA (GICE78)
        "FR": ["PAL", "FRENCH", "IN_RETAIL"],  # GC retail, France (GICF78)
        "EU": ["PAL", "ENGLISH", "IN_SEP16", "IN_RETAIL"],  # GC retail, Europe, English (GICP78)
        "DE": ["PAL", "GERMAN", "IN_RETAIL"],  # GC retail, Germany and the Netherlands (GICD78)
        "JP": ["JAPANESE", "IN_OCT05", "IN_RETAIL"],  # GC retail, Japan (GICJG9)
        "SEP13": ["JAPANESE", "IN_SEP13"],  # Sep 13, 2004 Japanese demo disc (GICJ78_20040913)
        "SEP12": ["ENGLISH", "IN_SEP12"],  # Sep 12, 2004 prototype (GICE78_20040912)
        "JUL19": ["ENGLISH", "IN_JUL19"],  # Jul 19, 2004 prototype (GICE78_20040719)
    },
}
CONFIGS = ["DEBUG", "RELEASE", "MASTERDEBUG", "MASTER"]
MODES = ["CONFIGURE", "PROGRESS"]
# Unofficial builds have no HI binary, so they link without a SHA check.
# Each uses the game's target splits, with the library objects a predicate picks taken from another version's split.
# With `libraries`, the other version's whole library list replaces the game's.
# With it, the other version's game units the tree builds for this game also join the link (link_order, below).
# An optional fourth field, `extra`, lists more such units by source path, ones the other version's MASTER links too.
# An optional fifth field, a third version and unit path prefixes, takes those libraries from the third version's
# split, its units in its own order in place of the other version's.
#
# RotU's unofficial builds are the same for each of its versions, each over its own MASTER split.
UNOFFICIAL_ROTU = {
    # RotU MASTERDEBUG: Rat MD's MSL and MetroTRK's mslsupp.c (iFile's host I/O needs fopen and fread)
    "MASTERDEBUG": (
        "RAT/PROTO/MASTERDEBUG",
        lambda name: name.startswith("PowerPC_EABI_Support/MSL/") or name.endswith("/mslsupp.c"),
        False,
    ),
    # RotU DEBUG: every library object from Rat D (RWDEBUG RenderWare, debug Dolphin, MSL).
    # Rat D's debug-only game units come too, such as xDebugTweak and xOutputMgr.
    "DEBUG": ("RAT/PROTO/DEBUG", lambda name: not name.startswith("in2/"), True),
    # RotU RELEASE: the same from Rat R (release RenderWare, the Apr 2004 Dolphin), except two units.
    # Rat R's copies lack what RotU calls there, so these come from elsewhere:
    # - Padclamp.c, built from source (Matching), since Rat R's ELF is the GRC link, without pad.a's PADClamp
    # - the runtime's global_destructor_chain.c, RotU's own object, since only Rat D links __register_global_object
    "RELEASE": (
        "RAT/PROTO/RELEASE",
        lambda name: not name.startswith("in2/")
        and name not in ("dolphin/src/pad/Padclamp.c", "PowerPC_EABI_Support/Runtime/Src/global_destructor_chain.c"),
        True,
    ),
}
# Incredibles' unofficial builds, each over its version's own MASTER split.
# Its RenderWare (3.7.0.2 build 10), MSL, and Bink are the builds Rat links.
# Its Dolphin SDK, from 2003, and its FMOD 3.73 are older than Rat's.
UNOFFICIAL_INCREDIBLES = {
    # Incredibles MASTERDEBUG: Rat MD's MSL and mslsupp.c, as RotU's
    "MASTERDEBUG": UNOFFICIAL_ROTU["MASTERDEBUG"],
    # Incredibles DEBUG: every library object from Rat D, as RotU's, except RenderWare and three units.
    # Rat D has the only debug Dolphin SDK (Nov 2004) and FMOD 3.74, whose FMUSIC_GetNumSamples an assert calls.
    # RenderWare is RELEASE's, release objects from Rat R with Incredibles' own nbtGen.c and baclump.c.
    # Rat D's RenderWare is built with RWDEBUG, and it lacks RpWorldGetBBox and RpAtomicStreamRead/Write.
    # So Incredibles' DEBUG game code is built without RWDEBUG (cflags_game).
    # GX is Rat R's too (release_gx), since release RenderWare's GXEnd leaves debug GX's GXBegin state set.
    # The runtime's runtime.c is Incredibles' own, with the _savegpr_14 that release RenderWare calls.
    # OSFatal.c is the Sep 2004 builds' own, as in RELEASE.
    # xDraw.cpp joins the link, as RELEASE's.
    "DEBUG": (
        "RAT/PROTO/DEBUG",
        lambda name: not name.startswith("in/")
        and name
        not in (
            "rwsdk/plugin/matfx/gcn/nbtGen.c",
            "rwsdk/world/baclump.c",
            "PowerPC_EABI_Support/Runtime/Src/runtime.c",
            "dolphin/src/os/OSFatal.c",
        ),
        True,
        ["Engine/Core/x/xDraw.cpp"],
        ("RAT/PROTO/RELEASE", ("rwsdk/", "dolphin/src/gx/")),
    ),
    # Incredibles RELEASE: every library object from Rat R, as RotU's, except five units.
    # Rat R has FMOD 3.74 too, and the Apr 2004 Dolphin SDK, whose OSAlloc.c has the heap checks R calls.
    # RotU's two exceptions hold here. RenderWare's nbtGen.c and baclump.c are Incredibles' own objects.
    # Rat R's copies lack CalcNBT and RpAtomicStreamRead/Write, and the RenderWare build is the same.
    # OSFatal.c is the Sep 2004 builds' own, since their iSystem.cpp calls OSFatal and Rat R doesn't link it.
    # xDraw.cpp joins the link, since Rat MASTER links it and Incredibles' MASTER only has its inline stubs.
    "RELEASE": (
        "RAT/PROTO/RELEASE",
        lambda name: not name.startswith("in/")
        and name
        not in (
            "dolphin/src/pad/Padclamp.c",
            "PowerPC_EABI_Support/Runtime/Src/global_destructor_chain.c",
            "rwsdk/plugin/matfx/gcn/nbtGen.c",
            "rwsdk/world/baclump.c",
            "dolphin/src/os/OSFatal.c",
        ),
        True,
        ["Engine/Core/x/xDraw.cpp"],
    ),
}
# The Jul 19 prototype links older libraries than the other versions.
# Its MASTERDEBUG keeps its own s_rint.c, which Rat MD doesn't link.
# Its DEBUG and RELEASE keep its own FMOD, an older build than Rat's, with the DTK, rint, and __cvt_ull_flt it calls.
# They keep its own RenderWare matfx and skin plugins too, from the same RenderWare build as Rat's.
# Rat R's copies lack RpMatFXGetGameCubePipeline, which only July's iModel.cpp calls.
UNOFFICIAL_INCREDIBLES_JUL19 = {
    "DEBUG": (
        UNOFFICIAL_INCREDIBLES["DEBUG"][0],
        lambda name: UNOFFICIAL_INCREDIBLES["DEBUG"][1](name)
        and not name.startswith(("fmod/", "rwsdk/plugin/matfx/", "rwsdk/plugin/skin2/"))
        and not name.endswith(("/dtk.c", "/s_rint.c")),
        True,
        UNOFFICIAL_INCREDIBLES["DEBUG"][3],
        UNOFFICIAL_INCREDIBLES["DEBUG"][4],
    ),
    "MASTERDEBUG": (
        UNOFFICIAL_INCREDIBLES["MASTERDEBUG"][0],
        lambda name: UNOFFICIAL_INCREDIBLES["MASTERDEBUG"][1](name) and not name.endswith("/s_rint.c"),
        False,
    ),
    "RELEASE": (
        UNOFFICIAL_INCREDIBLES["RELEASE"][0],
        lambda name: UNOFFICIAL_INCREDIBLES["RELEASE"][1](name)
        and not name.startswith(("fmod/", "rwsdk/plugin/matfx/", "rwsdk/plugin/skin2/"))
        and not name.endswith(("/dtk.c", "/s_rint.c", "/runtime.c")),
        True,
        UNOFFICIAL_INCREDIBLES["RELEASE"][3],
    ),
}
UNOFFICIAL = {
    **{f"ROTU/{v}/{c}": build for v in VERSIONS["ROTU"] for c, build in UNOFFICIAL_ROTU.items()},
    **{f"INCREDIBLES/{v}/{c}": build for v in VERSIONS["INCREDIBLES"] for c, build in UNOFFICIAL_INCREDIBLES.items()},
    **{f"INCREDIBLES/JUL19/{c}": build for c, build in UNOFFICIAL_INCREDIBLES_JUL19.items()},
}

ALL_VERSIONS = sorted({v for versions in VERSIONS.values() for v in versions})
# The bare words name one list each
assert len({*MODES, *GAMES, *ALL_VERSIONS, *CONFIGS}) == len(MODES) + len(GAMES) + len(ALL_VERSIONS) + len(CONFIGS)

parser = argparse.ArgumentParser(
    usage="%(prog)s [-h] [mode] game [version] [config] [options]",
    epilog="examples: `configure.py rotu` (ROTU/US/MASTER), `configure.py rotu eu debug`, `configure.py rat "
    "release`, `configure.py -g rotu -v eu -c debug`, `configure.py -v rotu/eu/master`",
)
parser.add_argument(
    "words",
    nargs="*",
    type=str.upper,
    metavar="word",
    help="the mode (" + ", ".join(MODES).lower() + "; default: configure), game, version and config, in any order",
)
parser.add_argument(
    "-g",
    "--game",
    choices=list(GAMES),
    type=str.upper,
    help="game to build (" + ", ".join(GAMES) + ")",
)
parser.add_argument(
    "-v",
    "--version",
    type=str.upper,
    help="version to build (" + ", ".join(ALL_VERSIONS) + "; default: the game's own), or GAME/VERSION/CONFIG",
)
parser.add_argument(
    "-c",
    "--config",
    choices=CONFIGS,
    type=str.upper,
    help="config to build (" + ", ".join(CONFIGS) + "; default: the game's own; Rat has none)",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--crash",
    action="store_true",
    help="build and link the Crash Bandicoot/GOOL module (src/Engine/Game/crash) with CRASH_SUPPORT=1 "
    "(implies --non-matching)",
)
parser.add_argument(
    "--allgames",
    action="store_true",
    help="Ratatouille prototype only: add Rise of the Underminer's and The Incredibles' players, NPCs, conditional "
    "variables and asset types (src/Engine/Game/allgames, ALLGAMES_SUPPORT=1; implies --non-matching)",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_intermixed_args()  # bare words before options: ninja's progress rule appends `progress`

config = ProjectConfig()
# Sort the bare words, -v's long form and the flags into mode, game, version and config.
# Two that disagree are an error.
picked: Dict[str, str] = {}


def pick(kind: str, word: str, source: str) -> None:
    if picked.get(kind, word) != word:
        parser.error(f"{source}: {kind} {word} contradicts {picked[kind]}")
    picked[kind] = word


words = [(word, f"`{word}`") for word in args.words]
if args.version and "/" in args.version:
    words += [(word, f"-v {args.version}") for word in args.version.split("/")]
elif args.version in ALL_VERSIONS:
    pick("version", args.version, "-v")
elif args.version:
    parser.error(f"-v {args.version}: not a version ({', '.join(ALL_VERSIONS)}); a game or config goes bare or with -g/-c")
for word, source in words:
    kind = ("mode" if word in MODES else "game" if word in GAMES else "version" if word in ALL_VERSIONS
            else "config" if word in CONFIGS else None)
    if kind is None:
        parser.error(f"{source}: not a mode, game ({', '.join(GAMES)}), version ({', '.join(ALL_VERSIONS)}) "
                     f"or config ({', '.join(CONFIGS)})")
    if kind == "mode":  # the last one: ninja's progress rule appends `progress` to the stored words
        picked["mode"] = word
    else:
        pick(kind, word, source)
for kind, value in (("game", args.game), ("config", args.config)):
    if value:
        pick(kind, value, f"--{kind}")
MODE = picked.get("mode", "CONFIGURE")
GAME = picked.get("game")
if GAME is None:
    parser.error(f"no game: pass one of {', '.join(GAMES)} (`configure.py rotu`)")
VERSION = picked.get("version", GAMES[GAME][0])
CONFIG = picked.get("config", GAMES[GAME][1])
if VERSION not in VERSIONS[GAME]:
    parser.error(f"{GAME} has no version {VERSION} (its versions: {', '.join(VERSIONS[GAME])})")
if CONFIG is None:
    parser.error(f"{GAME} has no default config: pass one of {', '.join(CONFIGS)} (`configure.py {GAME.lower()} debug`)")
config.version = f"{GAME}/{VERSION}/{CONFIG}"
TARGET = (Path("config") / config.version / "config.yml").is_file()
COMPILE_ONLY = not TARGET and config.version not in UNOFFICIAL
if COMPILE_ONLY:
    print(f"{config.version}: compile-only (no target DOL): ninja builds all_source, no link or SHA")
elif not TARGET:
    print(f"{config.version}: unofficial build (no target DOL): ninja links the DOL, no SHA")
# Per-config lists below are indexed by version_num, over Rat's builds.
# Another game's version links its SDK and other units from its splits.
version_num = CONFIGS.index(CONFIG)


def rat_elf(cfg: str) -> Path:
    """Rat's original for a config (Rat ships ELFs only)."""
    return Path("orig/RELSAB/files") / f"ratsgc_{['d', 'r', 'md', 'm'][CONFIGS.index(cfg)]}.elf"


if GAME == "RAT":
    config.orig_elf = rat_elf(CONFIG)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching or args.crash or args.allgames  # a Crash or all-games build is modded
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.8.3"
config.objdiff_tag = "v3.6.1"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
# A version without a target DOL splits its game's target DOL for the objects it compiles or links
config_dir = Path("config") / (config.version if TARGET else f"{GAME}/{VERSION}/{GAMES[GAME][1]}")
config.config_path = config_dir / "config.yml"
config.check_sha_path = config_dir / "build.sha1"
config.compile_only = COMPILE_ONLY
config.link_only = not TARGET and not COMPILE_ONLY
if config.link_only:
    foreign, picks, libraries = UNOFFICIAL[config.version][:3]
    swap, prefixes = UNOFFICIAL[config.version][4] if len(UNOFFICIAL[config.version]) > 4 else (None, ())
    for version, objects in [
        (foreign, lambda name: picks(name) and not name.startswith(prefixes)),
        *([(swap, lambda name: picks(name) and name.startswith(prefixes))] if swap else []),
    ]:
        f_game, _, f_config = version.split("/")
        config.foreign_libs.append({
            "config": Path("config") / version / "config.yml",
            "elf": rat_elf(f_config) if f_game == "RAT" else None,
            "objects": objects,
        })
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
    "-warn off",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []
for foreign in config.foreign_libs:
    config.reconfig_deps.append(foreign["config"])  # project.py copies it at configure time

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# xDecal.cpp, xParSys.cpp and zParSysSnowsplosion.cpp include "xPTankPool.h", and zToss.h includes "zlightweight.h".
# Both names are spelled unlike the files in the tree.
# Linux builds get a link under each name, whatever the wrapper, since __FILE__ must keep those spellings.
# Without the links, wibo resolves the names case-insensitively and __FILE__ takes the file's real name.
if sys.platform == "linux":
    for alias, target in (
        ("src/Engine/Core/x/xPTankPool.h", "xPtankPool.h"),
        ("src/Engine/Game/zlightweight.h", "zLightWeight.h"),
    ):
        alias = Path(alias)
        if not alias.is_symlink():
            alias.symlink_to(target)

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    # "-W all",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Include",
    #"-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Include",
    #"-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C++/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/Runtime/Inc",
]

# Debug flags
if version_num == 0:
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline auto",
    "-O4,p",
]

# Dolphin SDK flags, from dolsdk2004's Makefile. DEBUG links the debug libraries, the other builds the release ones.
cflags_sdk_base = [
    "-char unsigned",
    "-nodefaults",
    "-proc gekko",
    "-fp hard",
    "-Cpp_exceptions off",
    "-enum int",
    "-warn pragmas",
    "-requireprotos",
    '-pragma "cats off"',
    "-D__GEKKO__",
    "-nosyspath",
    "-i src/dolphin/include",
    "-i src/dolphin/include/libc",
    "-ir src/dolphin/src",
]
cflags_sdk_debug = [
    "-opt level=0",
    "-inline off",
    "-schedule off",
    "-sym on",
    *cflags_sdk_base,
    "-DDEBUG",
]
cflags_sdk_release = [
    "-O4,p",
    "-inline auto",
    "-sym on",
    *cflags_sdk_base,
    "-DRELEASE",
]
cflags_sdk = cflags_sdk_debug if version_num == 0 else cflags_sdk_release
sdk_char_signed = ["-char signed"]

# SDK_REVISION is each library's build date (YYYYMMDD), read from its version string.
# A library without one gets the date most libraries carry.
# OS and GX are the Nov 10 2004 patch, except in RELEASE, which has the unpatched Apr 5 2004 ones.
# A DEBUG build that links release GX (UNOFFICIAL's fifth field, Rat R's units) builds it as Rat R does.
release_gx = (
    config.link_only and len(UNOFFICIAL[config.version]) > 4 and "dolphin/src/gx/" in UNOFFICIAL[config.version][4][1]
)
sdk_dates = {
    "gx": [20041110, 20040405, 20041110, 20041110][1 if release_gx else version_num],
    "os": [20041110, 20040405, 20041110, 20041110][version_num],
    "vi": 20040407,
}
sdk_date_default = 20040405


def sdk_revision(lib_name: str) -> str:
    return f"-DSDK_REVISION={sdk_dates.get(lib_name, sdk_date_default)}"


# EXIBios.c is built at -O3,p instead of -O4,p in the release library
cflags_sdk_exibios = [("-O3,p" if f == "-O4,p" else f) for f in cflags_sdk] + [sdk_revision("exi")]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
    "-O4,p",
]

# RenderWare flags
cflags_rwcore_base = [
    *cflags_base,
    "-sym on",
    "-DDOLPHIN",
    "-DRW_USE_SPF",
    "-DRWNOVECMULTFUNCS",
    "-gccinc",
    "-i src/dolphin/include",
    "-i src/rwsdk/include/gcn",
    "-i src/rwsdk/driver/common",
    "-i src/rwsdk/driver/gcn",
    "-i src/rwsdk/os/gcn",
    "-i src/rwsdk/src",
    "-i src/rwsdk/src/pipe/p2",
    "-i src/rwsdk/src/pipe/p2/gcn",
    "-i src/rwsdk/src/plcore",
]
cflags_rwcore_debug = [
    *cflags_rwcore_base,
    "-DRWDEBUG",
    "-inline off",
]
cflags_rwcore_release = [
    *cflags_rwcore_base,
    "-O4,p",
]
cflags_rwcore_list = [
    cflags_rwcore_debug,
    cflags_rwcore_release,
    cflags_rwcore_release,
    cflags_rwcore_release,
]
cflags_rwcore = cflags_rwcore_list[version_num]

cflags_rpcollis = [
    "-i src/rwsdk/plugin/collis",
    *cflags_rwcore,
]
cflags_rphanim = [
    "-i src/rwsdk/plugin/hanim",
    *cflags_rwcore,
]
cflags_rpmatfx = [
    "-i src/rwsdk/plugin/matfx",
    "-i src/rwsdk/plugin/matfx/gcn",
    *cflags_rwcore,
]
cflags_rpptank = [
    "-i src/rwsdk/plugin/ptank",
    "-i src/rwsdk/plugin/ptank/gcn",
    "-i src/rwsdk/plugin/ptank/generic",
    *cflags_rwcore,
]
cflags_rpskinmatfx = [
    "-i src/rwsdk/plugin/skin2",
    "-i src/rwsdk/plugin/skin2/gcn",
    *cflags_rwcore,
]
cflags_rpusrdat = [
    "-i src/rwsdk/plugin/userdata",
    *cflags_rwcore,
]
cflags_rpworld = [
    "-i src/rwsdk/world",
    "-i src/rwsdk/world/pipe",
    "-i src/rwsdk/world/pipe/p2",
    "-i src/rwsdk/world/pipe/p2/gcn",
    *cflags_rwcore,
]
cflags_rtanim = [
    "-i src/rwsdk/tool/anim",
    *cflags_rwcore,
]
cflags_rtcharse = [
    "-i src/rwsdk/tool/charse",
    *cflags_rwcore,
]
cflags_rtfsyst = [
    "-i src/rwsdk/tool/fsyst",
    "-i src/rwsdk/tool/fsyst/gcn",
    *cflags_rwcore,
]
cflags_rtintsec = [
    "-i src/rwsdk/tool/intsec",
    *cflags_rwcore,
]
cflags_rtquat = [
    "-i src/rwsdk/tool/quat",
    *cflags_rwcore,
]
cflags_rtskinsp = [
    "-i src/rwsdk/tool/sknsplit",
    *cflags_rwcore,
]
cflags_rtslerp = [
    "-i src/rwsdk/tool/slerp",
    *cflags_rwcore,
]
cflags_rttilerd = [
    "-i src/rwsdk/tool/tilerd",
    *cflags_rwcore,
]

# Game-specific flags
cflags_rat_base = [
    *cflags_base,
    "-lang=c++",
    "-pool off",
    "-schedule on",
    "-char signed",
    "-str reuse,pool,readonly",
    "-fp fmadd",
    "-use_lmw_stmw on",
    '-pragma "cpp_extensions on"',
    "-sym on",
    "-inline off",
    "-i src/Engine/Core/gc",
    "-i src/Engine/Core/x",
    "-i src/Engine/Game/rt",
    "-i src/Engine/Game",
    "-i src/rwsdk/include",
    "-i src/dolphin/include",
    "-i src/revolution/include",
    "-i src/bink/bink",
    "-i src/fmod/include",
    "-DDEBUG=0",
    "-DRELEASE=0",
    "-DMASTERDEBUG=0",
    "-DMASTER=0",
    "-DRT_FIRST_PLAYABLE=0",
    "-DRT_GRC=0",
    "-prefix prefix.mch",
]
# Each config's flags, HI's EvilEngine set from Rat's builds, then each game's own defines.
# Another game's DEBUG, RELEASE and MASTERDEBUG have no HI binary, so they assume the same set.
# They differ only in their game macro and Game subfolder.
cflags_cfg_list = [
    [
        *cflags_rat_base,
        "-DDEBUG=1",
        "-DRWDEBUG",
        "-opt peep, speed",
        "-sdata 20",
        "-sdata2 20",
    ],
    [
        *cflags_rat_base,
        "-DRELEASE=1",
        "-opt level=4, peep, speed",
        "-sdata 24",
        "-sdata2 24",
    ],
    [
        *cflags_rat_base,
        "-DMASTERDEBUG=1",
        "-opt level=4, peep, space",
        "-sdata 64",
        "-sdata2 64",
    ],
    [
        *cflags_rat_base,
        "-DMASTER=1",
        "-opt level=4, peep, space",
        "-sdata 64",
        "-sdata2 64",
        "-sym off",
    ],
]
cflags_rat_extra_list = [
    [
        "-DBUILDNUM=129",
        r'-D__DATE__="\"Jan 11 2006\""',
        r'-D__TIME__="\"00:29:14\""',
    ],
    [
        "-DRT_FIRST_PLAYABLE=1",
        "-DRT_GRC=1",
        "-DBUILDNUM=135",
        r'-D__DATE__="\"Jan 18 2006\""',
        r'-D__TIME__="\"15:52:40\""',
    ],
    ["-DBUILDNUM=135"],
    ["-DBUILDNUM=135"],
]
# Each other game's own defines. RotU (GIQE78) takes Rat MASTER's BUILDNUM in every config, for the xTimestamp.cpp
# that ROTU MASTER links. Incredibles passes 0, since only zMain.cpp's deadstripped assertion info reads it there.
cflags_game_extra = {"RAT": cflags_rat_extra_list[version_num], "ROTU": ["-DBUILDNUM=135"], "INCREDIBLES": ["-DBUILDNUM=0"]}
# Each game's Game subfolder (its HI root's name), searched before Game
game_root = {"RAT": "rt", "ROTU": "in2", "INCREDIBLES": "in"}[GAME]
# Incredibles' DEBUG links release RenderWare (UNOFFICIAL_INCREDIBLES), so its game code is built without RWDEBUG.
cflags_game = [
    "-i src/Engine/Game/" + game_root if f == "-i src/Engine/Game/rt" else f
    for f in cflags_cfg_list[version_num]
    if not (GAME == "INCREDIBLES" and f == "-DRWDEBUG")
] + cflags_game_extra[GAME]
# A DEBUG build that links release GX defines GX_RELEASE for its game code.
# The GX headers then give it the release inlines, and GXSetVerifyLevel and GXSetVerifyCallback do nothing.
if release_gx:
    cflags_game.append("-DGX_RELEASE")
# The game flags, each passed once, with the version's game at 1 and the others at 0.
# A redefinition is an error where cpp_extensions is off.
cflags_game += [f"-D{g}={int(g == GAME)}" for g in GAME_FLAGS]
# Crash Bandicoot / GOOL support (src/Engine/Game/crash). Off by default, so matching builds don't change.
if args.crash:
    cflags_game.append("-DCRASH_SUPPORT=1")
# Every game's players, NPCs and asset types in Ratatouille (src/Engine/Game/allgames). Off by default, like --crash.
if args.allgames:
    if GAME != "RAT":
        parser.error("--allgames is for the Ratatouille prototype (rat)")
    cflags_game.append("-DALLGAMES_SUPPORT=1")
    # Rise of the Underminer's own headers (in2), after the game's own, so its ported units and the shared code
    # that uses them find them
    cflags_game.append("-i src/Engine/Game/in2")
cflags_game += [f"-D{f}={int(f in VERSIONS[GAME][VERSION])}" for f in VERSION_FLAGS]

config.linker_version = "GC/2.6"

# include/prefix.pch++ is precompiled once per build, with the game flags, into build/<version>/include/prefix.mch.
# Every game unit gets it through -prefix (cflags_rat_base), found with -i build/<version>/include.
config.precompiled_headers = [
    {
        "source": "prefix.pch++",
        "mw_version": config.linker_version,
        "cflags": [f for f in cflags_game if f != "-prefix prefix.mch"],
    }
]
# decomp.me can't use the .mch, so its contexts read the prefix header itself.
config.context_prefixes = {"prefix.mch": Path("include/prefix.pch++")}


# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": [*(cflags_sdk_release if lib_name == "gx" and release_gx else cflags_sdk), sdk_revision(lib_name)],
        "progress_category": "sdk",
        "objects": objects,
    }

# Helper function for RenderWare libraries
def RenderWareLib(lib_name: str, cflags: List[str], objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/2.5",
        "cflags": cflags,
        "progress_category": "sdk",
        "objects": objects,
    }

# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "cflags": cflags_rel,
        "progress_category": "game",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Every name a build goes by: its game, GAME/VERSION, and GAME/VERSION/CONFIG
BUILD_NAMES = {
    name
    for game, versions in VERSIONS.items()
    for version in versions
    for name in [game, f"{game}/{version}", *(f"{game}/{version}/{cfg}" for cfg in CONFIGS)]
}


# Object matches in every build except the named ones, each one of:
# - GAME, every build of the game
# - GAME/VERSION, every config of the version
# - GAME/VERSION/CONFIG
# A game whose splits lack the unit isn't named.
def MatchingExcept(*builds):
    unknown = [build for build in builds if build not in BUILD_NAMES]
    if unknown:
        sys.exit(f"MatchingExcept: unknown build {', '.join(unknown)}")
    return not {GAME, f"{GAME}/{VERSION}", config.version} & set(builds)


# A game object, by its path below src/ in the tree, named as in this version's splits.
# A file in a Game subfolder is named without its subfolder, under that subfolder's root (Game/in/zNPC.cpp is
# in/Engine/Game/zNPC.cpp), so only its own game's splits have it and it can share a flat file's name.
# Incredibles' splits keep HI's own paths, without Engine and with GAME (in/Core/x/xAnim.cpp, in/GAME/zNPC.cpp).
# Keyword flags become compiler flags (sym="on" -> -sym on), and a None value leaves one out.
def GameObject(completed: bool, path: str, **flags: Any) -> Object:
    parts = path.split("/")
    root = game_root
    if parts[1] == "Game" and len(parts) == 4:
        root = parts.pop(2)
    if GAME == "INCREDIBLES":
        parts = ["GAME" if part == "Game" else part for part in parts[1:]]
    return Object(completed, "/".join([root, *parts]), source=path,
                  extra_cflags=[f"-{flag} {value}" for flag, value in flags.items() if value is not None])


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    {
        "lib": "Game",
        "mw_version": config.linker_version,
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": [
            GameObject(Matching, "Engine/Core/gc/i2dQuadBuffer.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/gc/iAnim.cpp"),
            GameObject(Matching, "Engine/Core/gc/iAnimSKB.cpp"),
            GameObject(Matching, "Engine/Core/gc/iARAMTmp.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/gc/iAsync.cpp"),
            GameObject(Matching, "Engine/Core/gc/iCutscene.cpp"),
            GameObject(Matching, "Engine/Core/gc/iDebug.cpp"),
            GameObject(Matching, "Engine/Core/gc/iDebugLink.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/gc/iDraw.cpp"),
            GameObject(Matching, "Engine/Core/gc/iEnv.cpp"),
            GameObject(Matching, "Engine/Core/gc/iException.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/gc/iFile.cpp"),
            GameObject(Matching, "Engine/Core/gc/iFMV.cpp"),
            GameObject(Matching, "Engine/Core/gc/iFX.cpp"),
            GameObject(Matching, "Engine/Core/gc/iLight.cpp"),
            GameObject(Matching, "Engine/Core/gc/iMath.cpp"),
            GameObject(Matching, "Engine/Core/gc/iMath3.cpp"),
            GameObject(Matching, "Engine/Core/gc/iMemMgr.cpp"),
            GameObject(Matching, "Engine/Core/gc/iModel.cpp"),
            GameObject(Matching, "Engine/Core/gc/iMorph.cpp"),
            GameObject(Matching, "Engine/Core/gc/iPad.cpp"),
            GameObject(Matching, "Engine/Core/gc/iParMgr.cpp"),
            GameObject(Matching, "Engine/Core/gc/isavegame.cpp"),
            GameObject(Matching, "Engine/Core/gc/iScrFX.cpp"),
            GameObject(Matching, "Engine/Core/gc/iSnd.cpp"),
            GameObject(Matching, "Engine/Core/gc/iSystem.cpp"),
            GameObject(Matching, "Engine/Core/gc/iTime.cpp"),
            GameObject(Matching, "Engine/Core/gc/iTRC.cpp"),
            GameObject(Matching, "Engine/Core/gc/iWater.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/gc/screenshot.c", sym="off"),
            GameObject(Matching, "Engine/Core/gc/water/fxembm.c", sym="on"),
            GameObject(Matching, "Engine/Core/gc/water/fxmain.c", sym="on"),
            GameObject(Matching, "Engine/Core/gc/water/texcache.c", sym="on"),
            GameObject(Matching, "Engine/Core/gc/water/texconv.c", sym="on"),
            GameObject(Matching, "Engine/Core/gc/water/textures.c", sym="on"),
            GameObject(Matching, "Engine/Core/x/containers.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/iCamera.cpp", sym="on" if GAME != "INCREDIBLES" else None),
            GameObject(Matching, "Engine/Core/x/xAnim.cpp"),
            GameObject(Matching, "Engine/Core/x/xBallPhysics.cpp"),
            GameObject(Matching, "Engine/Core/x/xBase.cpp"),
            GameObject(Matching, "Engine/Core/x/xBehaveGoalSimple.cpp"),
            GameObject(Matching, "Engine/Core/x/xBehaveMgr.cpp"),
            GameObject(Matching, "Engine/Core/x/xbinio.cpp"),
            GameObject(Matching, "Engine/Core/x/xBound.cpp"),
            GameObject(Matching, "Engine/Core/x/xCam.cpp"),
            GameObject(Matching, "Engine/Core/x/xCamFollow.cpp"),
            GameObject(Matching, "Engine/Core/x/xCamSupport.cpp"),
            GameObject(Matching, "Engine/Core/x/xCamTransition.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xClimate.cpp"),
            GameObject(Matching, "Engine/Core/x/xClumpColl.cpp"),
            GameObject(Matching, "Engine/Core/x/xCM.cpp"),
            GameObject(Matching, "Engine/Core/x/xCollide.cpp"),
            GameObject(Matching, "Engine/Core/x/xCollideCache.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xCollideFast.cpp"),
            GameObject(Matching, "Engine/Core/x/xCollideSphereBox.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xCollideSpherePolygon.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xCollideSpherePolygonUnprocessed.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xCollideSweptSphere.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xColor.cpp"),
            GameObject(Matching, "Engine/Core/x/xCounter.cpp"),
            GameObject(Matching, "Engine/Core/x/xCurveAsset.cpp"),
            GameObject(Matching, "Engine/Core/x/xCutscene.cpp"),
            GameObject(Matching, "Engine/Core/x/xDebug.cpp"),
            GameObject(Matching, "Engine/Core/x/xDebugGraph.cpp"),
            GameObject(Matching, "Engine/Core/x/xDebugLink.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xDebugTweak.cpp"),
            GameObject(Matching, "Engine/Core/x/xDecal.cpp"),
            GameObject(Matching, "Engine/Core/x/xDraw.cpp"),
            GameObject(Matching, "Engine/Core/x/xEnt.cpp"),
            GameObject(Matching, "Engine/Core/x/xEntBoulder.cpp"),
            GameObject(Matching, "Engine/Core/x/xEntDrive.cpp"),
            GameObject(Matching, "Engine/Core/x/xEntMotion.cpp"),
            GameObject(Matching, "Engine/Core/x/xEnv.cpp"),
            GameObject(Matching, "Engine/Core/x/xEvent.cpp"),
            GameObject(Matching, "Engine/Core/x/xFactory.cpp"),
            GameObject(Matching, "Engine/Core/x/xFFX.cpp"),
            GameObject(Matching, "Engine/Core/x/xFilter.cpp"),
            GameObject(Matching, "Engine/Core/x/xFMV.cpp"),
            GameObject(Matching, "Engine/Core/x/xFog.cpp"),
            GameObject(Matching, "Engine/Core/x/xFont.cpp"),
            GameObject(Matching, "Engine/Core/x/xFunctionGenerator.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xFX.cpp"),
            GameObject(Matching, "Engine/Core/x/xFXCameraTexture.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xFXHighDynamicRange.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xGrid.cpp"),
            GameObject(Matching, "Engine/Core/x/xGroup.cpp"),
            GameObject(Matching, "Engine/Core/x/xHierarchyBound.cpp"),
            GameObject(Matching, "Engine/Core/x/xhipio.cpp"),
            GameObject(Matching, "Engine/Core/x/xHud.cpp"),
            GameObject(Matching, "Engine/Core/x/xHudFontMeter.cpp"),
            GameObject(Matching, "Engine/Core/x/xHudImage.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xHudMeter.cpp"),
            GameObject(Matching, "Engine/Core/x/xHudModel.cpp"),
            GameObject(Matching, "Engine/Core/x/xHudText.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xHudUnitMeter.cpp"),
            GameObject(Matching, "Engine/Core/x/xIM.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xIni.cpp"),
            GameObject(Matching, "Engine/Core/x/xJaw.cpp"),
            GameObject(Matching, "Engine/Core/x/xJSP.cpp"),
            GameObject(Matching, "Engine/Core/x/xLaserBolt.cpp", sym="on" if GAME != "INCREDIBLES" else None),
            GameObject(Matching, "Engine/Core/x/xLight.cpp"),
            GameObject(Matching, "Engine/Core/x/xLightEffect.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xLightKit.cpp"),
            GameObject(Matching, "Engine/Core/x/xLightVolume.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xMath.cpp"),
            GameObject(Matching, "Engine/Core/x/xMath2.cpp"),
            GameObject(Matching, "Engine/Core/x/xMath3.cpp"),
            GameObject(Matching, "Engine/Core/x/xMemMgr.cpp"),
            GameObject(Matching, "Engine/Core/x/xMemoryManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xMemoryManagerFixed.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xMemoryManagerGeneral.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xModel.cpp"),
            GameObject(Matching, "Engine/Core/x/xModelBlur.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xModelBucket.cpp"),
            GameObject(Matching, "Engine/Core/x/xModelWarp.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xMorph.cpp"),
            GameObject(Matching, "Engine/Core/x/xMovePoint.cpp"),
            GameObject(Matching, "Engine/Core/x/xNavigationMeshAsset.cpp"),
            GameObject(Matching, "Engine/Core/x/xOneLiner.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xOneLinerManager.cpp"),
            GameObject(Matching, "Engine/Core/x/xOneLinerPlayer.cpp"),
            GameObject(Matching, "Engine/Core/x/xordarray.cpp"),
            GameObject(Matching, "Engine/Core/x/xOutputMgr.cpp"),
            GameObject(Matching, "Engine/Core/x/xPad.cpp"),
            GameObject(Matching, "Engine/Core/x/xPar.cpp"),
            GameObject(Matching, "Engine/Core/x/xParCmd.cpp"),
            GameObject(Matching, "Engine/Core/x/xParEmitter.cpp"),
            GameObject(Matching, "Engine/Core/x/xParEmitterType.cpp"),
            GameObject(Matching, "Engine/Core/x/xParGroup.cpp"),
            GameObject(Matching, "Engine/Core/x/xParMgr.cpp"),
            GameObject(Matching, "Engine/Core/x/xParSys.cpp"),
            GameObject(Matching, "Engine/Core/x/xParticleBatch.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xPartition.cpp"),
            GameObject(Matching, "Engine/Core/x/xpkrsvc.cpp"),
            GameObject(Matching, "Engine/Core/x/xProjectedTexture.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xPtankPool.cpp"),
            GameObject(Matching, "Engine/Core/x/xQuickCull.cpp"),
            GameObject(Matching, "Engine/Core/x/xRand.cpp"),
            GameObject(Matching, "Engine/Core/x/xRegionSupport.cpp"),
            GameObject(Matching, "Engine/Core/x/xRenderBuffer.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xRenderState.cpp"),
            GameObject(Matching, "Engine/Core/x/xRMemData.cpp"),
            GameObject(Matching, "Engine/Core/x/xRumbleEmitter.cpp"),
            GameObject(Matching, "Engine/Core/x/xRumbleManager.cpp"),
            GameObject(Matching, "Engine/Core/x/xsavegame.cpp"),
            GameObject(Matching, "Engine/Core/x/xScene.cpp"),
            GameObject(Matching, "Engine/Core/x/xScreenFade.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xScreenWarp.cpp"),
            GameObject(Matching, "Engine/Core/x/xScrFx.cpp"),
            GameObject(Matching, "Engine/Core/x/xScrPulseGlare.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xserializer.cpp"),
            GameObject(Matching, "Engine/Core/x/xShadow.cpp"),
            GameObject(Matching, "Engine/Core/x/xShadowSimple.cpp"),
            GameObject(Matching, "Engine/Core/x/xSkyDome.cpp"),
            GameObject(Matching, "Engine/Core/x/xSndMgr.cpp"),
            GameObject(Matching, "Engine/Core/x/xSoundFX.cpp"),
            GameObject(Matching, "Engine/Core/x/xSpacePartitionTree.cpp"),
            GameObject(Matching, "Engine/Core/x/xSpline.cpp"),
            GameObject(Matching, "Engine/Core/x/xSplineAsset.cpp"),
            GameObject(Matching, "Engine/Core/x/xSpringy.cpp", sym="on"),
            GameObject(Matching, "Engine/Core/x/xstransvc.cpp"),
            GameObject(Matching, "Engine/Core/x/xString.cpp"),
            GameObject(Matching, "Engine/Core/x/xSubTitles.cpp"),
            GameObject(Matching, "Engine/Core/x/xSurface.cpp"),
            GameObject(Matching, "Engine/Core/x/xTextAsset.cpp"),
            GameObject(Matching, "Engine/Core/x/xTextureManager.cpp"),
            GameObject(Matching, "Engine/Core/x/xTimer.cpp"),
            GameObject(Matching, "Engine/Core/x/xTimestamp.cpp"),
            GameObject(Matching, "Engine/Core/x/xTransient.cpp"),
            GameObject(Matching, "Engine/Core/x/xTRC.cpp"),
            GameObject(Matching, "Engine/Core/x/xUpdateCull.cpp"),
            GameObject(Matching, "Engine/Core/x/xutil.cpp"),
            GameObject(Matching, "Engine/Core/x/xVec3.cpp"),
            GameObject(Matching, "Engine/Core/x/xVolume.cpp"),
            GameObject(Matching, "Engine/Game/in/zBehavior.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zCamFP.cpp"),
            GameObject(Matching, "Engine/Game/in/zCamSwing.cpp"),
            GameObject(Matching, "Engine/Game/in/zCineFXIN.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zCombatLaser.cpp"),
            GameObject(Matching, "Engine/Game/in/zDashCam.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zDashPlayer.cpp"),
            GameObject(Matching, "Engine/Game/in/zDashTrack.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zDuplicator.cpp"),
            GameObject(Matching, "Engine/Game/in/zElastiGirlPlayer.cpp"),
            GameObject(Matching, "Engine/Game/in/zHudBossMeter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zHudDashMeter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zHudDiskIndicator.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zHudFamilyMeter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zHudIncredimeter.cpp"),
            GameObject(Matching, "Engine/Game/in/zHudTextureFlasher.cpp"),
            GameObject(Matching, "Engine/Game/in/zIncrediBallCam.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zIncrediBallEffect.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zIncrediBallPlayer.cpp"),
            GameObject(Matching, "Engine/Game/in/zInteraction.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zKaboomMinigame.cpp"),
            GameObject(Matching, "Engine/Game/in/zMrIncrediblePlayer.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPC.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCArmor.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCBehavior.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCBehaviorFX.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCBossBombChopper.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCBossOmnidroid.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCBossOmnidroid10.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCBotLeap.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCBotLob.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCCar.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCCommon.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCFlyShooter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCFriendly.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCHelibot.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCInvisAware.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCLobber.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCMelee.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCMeleeBot.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCMeleeShielded.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCMgr.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCMine.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCNavigation.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCNavigationMesh.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCNavigationMeshDriven.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCOracle.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCPlayers.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCRobotBehavior.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCSenses.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCShooter.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCSmoke.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCStreamer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zNPCTank.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCTurret.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCVelocipod.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCWaterhose.cpp"),
            GameObject(Matching, "Engine/Game/in/zNPCWeapon.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zRubbleSystem.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zshell.cpp"),
            GameObject(Matching, "Engine/Game/in/zSlide.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zSlideTrack.cpp"),
            GameObject(Matching, "Engine/Game/in/zTurret.cpp"),
            GameObject(Matching, "Engine/Game/in/zUICustomBattleModeSelectPlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zUICustomBattleModeSelectScene.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in/zVioletPlayer.cpp"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneB111.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneB211.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneB212.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneB312.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneCC12.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneDD12.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneDD13.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneMM12.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneMT13.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneRF11.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneRF13.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneUT13.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneUT14.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneUT15.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneUW12.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zCineFXTableSceneUW13.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zFreezableObject.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zFrozonePlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zFrozonePlayerActions.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zFXBossBrain.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zFXFreezeNPC.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zFXFrozoneDodge.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zFXFrozoneSkis.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zFXScreenCrack.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zHelperAI.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zHudExperiencePointMeter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zHudHealthMeter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zHudSuperMoveVials.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zMrIncrediblePlayerActions.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCBlurFX.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCBomber.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCBossUnderminerDrill.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCBossUnderminerUM.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCChicken.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCChickenFX.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCDriller.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCDrillMovementDust.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCEnforcer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCFireball.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCGroundShooter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCProjectileExplodingGrub.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCRat.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCRobotTank.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zNPCScientist.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zUICustomGenericHUD.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/in2/zUICustomHUD.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zButtonMasherWidget.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCarryableObject.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCommonPlayerActionPushPull.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCommonPlayerContextActions.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompCombat.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicAlarmer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicAnimViewer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicContextSensitive.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicInstaKill.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicLeftArm.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicPourNSwirl.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicRightArm.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicSimpleton.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicSpringBoard.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicStirringPlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicStirringRemy.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicSwarmBug.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicSwarmMember.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicSwarmOwl.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompLogicWaiter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zComponentTypes.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompParameters.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompPerception.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompPerceptionParams.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompSound.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompStateMachine.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompSteeringBasic.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompSteeringFlocking.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompSteeringFlockingBrain.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zCompSteeringGeneric.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zContextObject.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zContextObjectClimbableRope.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zContextObjectPoleSwing.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zContextObjectTightrope.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zDebugTweakBranch.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zEditorLink.cpp"),
            GameObject(Matching, "Engine/Game/rt/zHeistInteractionObject.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zHeistLookoutPoint.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zHeistManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zHeistMovementPath.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zHeistNPCInterface.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zHUDCompass.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zHumanVehiclePlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zHumanVehiclePlayerActions.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zICompNPCEntity.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameAvoidTheStuffPlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameBase.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameCongaLine.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameDefendTheBase.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameDefendTheBasePlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameGrapeStomper.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameGrapeStomperPlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGamePickups.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGamePlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGamePufferoids.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGamePufferoidsPlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameRatOnBall.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniGameRatOnBallPlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMiniME.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zMission.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zModuleExample.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zModuleMgr.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zModuleMgr_Registry.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCAlarmer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCAnimViewer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCBase.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCChef.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCContextSensitive.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCDirectMode.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCGate.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCInstaKill.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCLeftArm.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCPourNSwirl.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCRightArm.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCSimpleton.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCSpringBoard.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCStates.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCStirringPlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCStirringRemy.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCSwarmBug.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCSwarmMember.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCSwarmOwl.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCThief.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCThiefOld.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCTypesIN2.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCWaiter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zNPCWalls.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zPlayerActionRopeClimb.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zPlayerActionWallClimb.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zPlayerActionWallRun.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zPlayerLocationPlatform.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zPourStream.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zPushableObject.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zRaftTrack.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zRatBallPlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zRatBallPlayerActions.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zRemyPlayer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zRemyPlayerActions.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zSpringboard.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/rt/zSweptCircle.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zActionLine.cpp", sym="on" if GAME != "RAT" else None),
            GameObject(Matching, "Engine/Game/zAnimCache.cpp"),
            GameObject(Matching, "Engine/Game/zAnimCustom.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zAnimList.cpp"),
            GameObject(Matching, "Engine/Game/zAssetTypes.cpp"),
            GameObject(Matching, "Engine/Game/zAsync.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zBase.cpp"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zBehavior.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zBomb.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zBulletMarkAsset.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zBulletTime.cpp"),
            GameObject(Matching, "Engine/Game/zCam.cpp", sym="on" if GAME == "RAT" else None),
            GameObject(Matching, "Engine/Game/zCam2Player.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCameraCurve.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCameraFly.cpp", sym="on" if GAME == "RAT" else None),
            GameObject(Matching, "Engine/Game/zCameraRBand.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCameraTweak.cpp", sym="on" if GAME == "RAT" else None),
            GameObject(Matching, "Engine/Game/zCamMarker.cpp", sym="on" if GAME == "RAT" else None),
            GameObject(Matching, "Engine/Game/zCamPlayer.cpp", sym="on" if GAME == "RAT" else None),
            GameObject(Matching, "Engine/Game/zCamPool.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCamPreset.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCamSpline.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCamSplineCommonMix.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCamTargetSpline.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCheat.cpp"),
            GameObject(Matching, "Engine/Game/zCheckpoint.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCineFX.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCineFXShared.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCineFXTableSceneUT11.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCineFXTableTest.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCollGeom.cpp"),
            GameObject(Matching, "Engine/Game/zCombat.cpp", sym="on" if GAME == "RAT" else None),
            GameObject(Matching, "Engine/Game/zCombatAttack.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCombatCombo.cpp"),
            GameObject(Matching, "Engine/Game/zCombatEffects.cpp", sym="on" if GAME == "RAT" else None),
            GameObject(Matching, "Engine/Game/zCombatSystem.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCombo.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCommonPlayer.cpp"),
            GameObject(Matching, "Engine/Game/zCommonPlayerActions.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zConditional.cpp"),
            GameObject(Matching, "Engine/Game/zConfiguration.cpp"),
            GameObject(Matching, "Engine/Game/zConversation.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zCutsceneMgr.cpp"),
            GameObject(Matching, "Engine/Game/zDestructible.cpp"),
            GameObject(Matching, "Engine/Game/zDispatcher.cpp"),
            GameObject(Matching, "Engine/Game/zDust.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zEconomics.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zEGenerator.cpp"),
            GameObject(Matching, "Engine/Game/zEnergyStream.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zEnt.cpp"),
            GameObject(Matching, "Engine/Game/zEntButton.cpp"),
            GameObject(Matching, "Engine/Game/zEntHangable.cpp"),
            GameObject(Matching, "Engine/Game/zEntSimpleObj.cpp"),
            GameObject(Matching, "Engine/Game/zEntTrigger.cpp"),
            GameObject(Matching, "Engine/Game/zEnv.cpp"),
            GameObject(Matching, "Engine/Game/zEvent.cpp"),
            GameObject(Matching, "Engine/Game/zExplosion.cpp"),
            GameObject(Matching, "Engine/Game/zFire.cpp"),
            GameObject(Matching, "Engine/Game/zFlameEmitter.cpp"),
            GameObject(Matching, "Engine/Game/zFlameThrower.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFMV.cpp"),
            GameObject(Matching, "Engine/Game/zForceFieldEffect.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFrostEffect.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFrozoneBlast.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFrozoneIce.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFX.cpp"),
            GameObject(Matching, "Engine/Game/zFXEnergySystem.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFXFireTrail.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFXGlint.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFXGoo.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFXLightDust.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFXPunchSnow.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFXPunchStars.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFXRibbonPool.cpp"),
            GameObject(Matching, "Engine/Game/zFXScreenDecal.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zFXShockwave.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zGame.cpp"),
            GameObject(Matching, "Engine/Game/zGameExtras.cpp"),
            GameObject(Matching, "Engine/Game/zGameState.cpp"),
            GameObject(Matching, "Engine/Game/zGoo.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zGrapple.cpp"),
            GameObject(Matching, "Engine/Game/zGrass.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zGrid.cpp"),
            GameObject(Matching, "Engine/Game/zHangable.cpp"),
            GameObject(Matching, "Engine/Game/zHitParameters.cpp"),
            GameObject(Matching, "Engine/Game/zHud.cpp", sym="on" if GAME == "RAT" else None),
            GameObject(Matching, "Engine/Game/zIncrediSlam.cpp", sym="on"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zInteraction.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zJSPExtraData.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zLaserBeam.cpp"),
            GameObject(Matching, "Engine/Game/zLight.cpp"),
            GameObject(Matching, "Engine/Game/zLightEffect.cpp"),
            GameObject(Matching, "Engine/Game/zLightning.cpp"),
            GameObject(Matching, "Engine/Game/zLightWeight.cpp"),
            GameObject(Matching, "Engine/Game/zLoadingScreen.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zLOD.cpp"),
            GameObject(Matching, "Engine/Game/zMain.cpp"),
            GameObject(Matching, "Engine/Game/zMenu.cpp"),
            GameObject(Matching, "Engine/Game/zMeshCollision.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zMeshNavigation.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zMeshPosition.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zMovePoint.cpp"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zMrIncrediblePlayer.cpp"),
            GameObject(Matching, "Engine/Game/zMusic.cpp"),
            GameObject(Matching, "Engine/Game/zNPCCombat.cpp"),
            GameObject(Matching, "Engine/Game/zNavigationMesh.cpp", sym="on"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zNPC.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCAsset.cpp", sym="on"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zNPCBehavior.cpp", sym="on"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zNPCCommon.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCCommonBehavior.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCCoverPoint.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCCustomAV.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCDodgeList.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCFootsteps.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCGroup.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCLevelSpecific.cpp", sym="on"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zNPCMelee.cpp", sym="on"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zNPCMgr.cpp"),
            GameObject(Matching, "Engine/Game/zNPCMove.cpp", sym="on"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zNPCNavigation.cpp"),
            GameObject(MatchingExcept("INCREDIBLES"), "Engine/Game/zNPCNavigationMesh.cpp"),
            GameObject(Matching, "Engine/Game/zNPCOneLiner.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCPerception.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCProjectileFrozen.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCProjectileGrub.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCProjectileGrubFX.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCProjectileMetalSheet.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCProjectileTrackingGrub.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCSquad.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zNPCTypes.cpp", sym="on" if GAME == "RAT" else None),
            GameObject(Matching, "Engine/Game/zOneLinerSystem.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zPad.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParCmd.cpp"),
            GameObject(Matching, "Engine/Game/zParEmitter.cpp"),
            GameObject(Matching, "Engine/Game/zParSysSnowsplosion.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleCustom.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleFXCommon.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleGenerator.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleLocator.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleSystemBurrowKickup.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleSystemEarthDust.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleSystemPop.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleSystemPuffer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleSystemRain.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleSystems.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleSystemSnow.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zParticleSystemWaterfall.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zPendulum.cpp"),
            GameObject(Matching, "Engine/Game/zPickup.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zPlatform.cpp"),
            GameObject(Matching, "Engine/Game/zPlayer.cpp"),
            GameObject(Matching, "Engine/Game/zPlayerAction.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zPlayerBase.cpp"),
            GameObject(Matching, "Engine/Game/zPlayerConstrainer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zPlayerContainer.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zPlayerInput.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zPlayerOneLinerData.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zPortal.cpp"),
            GameObject(Matching, "Engine/Game/zProgressScript.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zReactiveAnimation.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zReference.cpp"),
            GameObject(Matching, "Engine/Game/zRenderState.cpp"),
            GameObject(Matching, "Engine/Game/zReticle.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zRocket.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zRubbleGenerator.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zSaveLoad.cpp"),
            GameObject(Matching, "Engine/Game/zScene.cpp"),
            GameObject(Matching, "Engine/Game/zScreenWarp.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zScript.cpp"),
            GameObject(Matching, "Engine/Game/zShowerSystem.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zShrapnel.cpp"),
            GameObject(Matching, "Engine/Game/zShrapnelEmitter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zSlideCamera.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zSmashRing.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zSmoke.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zSparkEmitter.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zSplash.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zSpotlight.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zSurface.cpp"),
            GameObject(Matching, "Engine/Game/zSymbol.cpp"),
            GameObject(Matching, "Engine/Game/zTalkBox.cpp"),
            GameObject(Matching, "Engine/Game/zTaskBox.cpp"),
            GameObject(Matching, "Engine/Game/zTextBox.cpp"),
            GameObject(Matching, "Engine/Game/zThrowableSystem.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zTimeHandler.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zTimer.cpp"),
            GameObject(Matching, "Engine/Game/zToss.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zTrainCar.cpp"),
            GameObject(Matching, "Engine/Game/zTrainPath.cpp"),
            GameObject(Matching, "Engine/Game/zTransient.cpp"),
            GameObject(Matching, "Engine/Game/zTransientModel.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zTurretSmoke.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUberLaser.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUI.cpp"),
            GameObject(Matching, "Engine/Game/zUIBox.cpp"),
            GameObject(Matching, "Engine/Game/zUIController.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustom.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomArtworkManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomCheatsManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomCheckpoints.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomConditionallyDisabled.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomControllerManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomControlOverlay.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomImageSlideshow.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomJoinScreenManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomLevelManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomMissionCompleteManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomMissionSelect.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomOptionsManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomPauseScreenManager.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomPowerEffect.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomSaveLoad.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomSceneImage.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomScrollers.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomSecretsScreenControl.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomSoundMode.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomStatic.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomStatsScreen.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomSysMessage.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomUpgrade.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomVolume.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUICustomWireframe.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUIImage.cpp"),
            GameObject(Matching, "Engine/Game/zUIIncredibles.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zUIMgr.cpp"),
            GameObject(Matching, "Engine/Game/zUIModel.cpp"),
            GameObject(Matching, "Engine/Game/zUIText.cpp"),
            GameObject(Matching, "Engine/Game/zUIUserString.cpp"),
            GameObject(Matching, "Engine/Game/zUIUVs.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zVar.cpp"),
            GameObject(Matching, "Engine/Game/zVent.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zVentType.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zVolume.cpp"),
            GameObject(Matching, "Engine/Game/zWater.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zWaterhose.cpp"),
            GameObject(Matching, "Engine/Game/zWireFrameAsset.cpp", sym="on"),
            GameObject(Matching, "Engine/Game/zZipLine.cpp"),
        ],
    },
    {
        "lib": "binkngc",
        "mw_version": "GC/1.3.2",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "bink/src/sdk/decode/ngc/binkngc.c"),
            Object(NonMatching, "bink/src/sdk/decode/ngc/ngcsnd.c"),
            Object(NonMatching, "bink/src/sdk/decode/binkread.c"),
            Object(NonMatching, "bink/src/sdk/decode/ngc/ngcfile.c"),
            Object(NonMatching, "bink/shared/memory/ngc/radmem.c"),
            Object(NonMatching, "bink/src/sdk/decode/yuv.c"),
            Object(NonMatching, "bink/src/sdk/decode/binkacd.c"),
            Object(NonMatching, "bink/shared/time/radcb.c"),
            Object(NonMatching, "bink/src/sdk/decode/expand.c"),
            Object(NonMatching, "bink/src/sdk/popmal.c"),
            Object(NonMatching, "bink/src/sdk/decode/ngc/ngcrgb.c"),
            Object(NonMatching, "bink/src/sdk/decode/ngc/ngcyuy2.c"),
            Object(NonMatching, "bink/src/sdk/fft.c"),
            Object(NonMatching, "bink/src/sdk/dct.c"),
            Object(NonMatching, "bink/src/sdk/bitplane.c"),
        ],
    },
    {
        "lib": "fmod",
        "mw_version": "GC/1.3.2",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "fmod/fmusic.c"),
            Object(NonMatching, "fmod/format_fsb.c"),
            Object(NonMatching, "fmod/format_gcadpcm.c"),
            Object(NonMatching, "fmod/fsound.c"),
            Object(NonMatching, "fmod/fsound_3d.c"),
            Object(NonMatching, "fmod/fsound_async.c"),
            Object(NonMatching, "fmod/fsound_channel.c"),
            Object(NonMatching, "fmod/fsound_device.c"),
            Object(NonMatching, "fmod/fsound_dsp.c"),
            Object(NonMatching, "fmod/fsound_gc.c"),
            Object(NonMatching, "fmod/fsound_sample.c"),
            Object(NonMatching, "fmod/fsound_stream.c"),
            Object(NonMatching, "fmod/mixer.c"),
            Object(NonMatching, "fmod/fsound_stream_decode.c"),
            Object(NonMatching, "fmod/mixer_clipcopy.c"),
            Object(NonMatching, "fmod/music_formatfsb.c"),
            Object(NonMatching, "fmod/output_gc.c"),
            Object(NonMatching, "fmod/output_nosound.c"),
            Object(NonMatching, "fmod/sound_software.c"),
            Object(NonMatching, "fmod/sound_software_3d.c"),
            Object(NonMatching, "fmod/system_file.c"),
            Object(NonMatching, "fmod/system_memory.c"),
            Object(NonMatching, "fmod/system_misc_gc.c"),
            Object(NonMatching, "fmod/system_thread.c"),
            Object(NonMatching, "fmod/system_time.c"),
            Object(NonMatching, "fmod/system_string.c"),
        ],
    },
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/__va_arg.c"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/global_destructor_chain.c"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/__mem.c"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/NewMore.cp"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/CPlusLibPPC.cp"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/New.cp"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/NMWException.cp"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/ptmf.c"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/runtime.c"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/__init_cpp_exceptions.cpp"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/Gecko_ExceptionPPC.cp"),
            Object(NonMatching, "PowerPC_EABI_Support/Runtime/Src/GCN_mem_alloc.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/abort_exit.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/alloc.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/errno.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ansi_files.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Src/ansi_fp.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/arith.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/assert.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/bsearch.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/buffer_io.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/SRC/critical_regions.gamecube.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ctype.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/locale.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/direct_io.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/file_io.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/FILE_POS.C"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mbstring.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem_funcs.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/misc_io.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/printf.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/qsort.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/rand.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/scanf.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/signal.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/string.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/float.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtold.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtoul.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/time.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/wchar_io.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/SRC/time.dolphin.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/SRC/uart_console_io_gcn.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_acos.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_asin.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_exp.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_fmod.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_rem_pio2.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_tan.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_atan.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ceil.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_modf.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_tan.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_acos.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_asin.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_atan2.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_exp.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_fmod.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_sqrt.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/SRC/math_ppc.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_sqrt.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/extras.c"),
        ],
    },
    {
        "lib": "TRK_Minnow_Dolphin",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/mainloop.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/nubevent.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/nubinit.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/msg.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/msgbuf.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/serpoll.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Os/dolphin/usr_put.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/dispatch.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/msghndlr.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/support.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/mutex_TRK.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/notify.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Processor/ppc/Generic/flush_cache.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/mem_TRK.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Processor/ppc/Generic/targimpl.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Processor/ppc/Export/targsupp.s"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Processor/ppc/Generic/mpc_7xx_603e.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Processor/ppc/Generic/__exception.s"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Os/dolphin/dolphin_trk.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Portable/main_TRK.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Os/dolphin/dolphin_trk_glue.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Os/dolphin/targcont.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Os/dolphin/target_options.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Export/mslsupp.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/debugger/embedded/MetroTRK/Os/dolphin/UDP_Stubs.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/gamedev/cust_connection/cc/exi2/GCN/EXI2_DDH_GCN/main.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/gamedev/cust_connection/utils/common/CircleBuffer.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/gamedev/cust_connection/cc/exi2/GCN/EXI2_GDEV_GCN/main.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/gamedev/cust_connection/utils/common/MWTrace.c"),
            Object(NonMatching, "PowerPC_EABI_Support/MetroTRK/gamedev/cust_connection/utils/gc/MWCriticalSection_gc.cpp"),
        ],
    },
    DolphinLib(
        "ai",
        [
            Object(Matching, "dolphin/src/ai/ai.c"),
        ],
    ),
    DolphinLib(
        "amcstubs",
        [
            Object(Matching, "dolphin/src/amcstubs/AmcExi2Stubs.c"),
        ],
    ),
    DolphinLib(
        "ar",
        [
            Object(Matching, "dolphin/src/ar/ar.c"),
            Object(Matching, "dolphin/src/ar/arq.c"),
        ],
    ),
    DolphinLib(
        "ax",
        [
            Object(Matching, "dolphin/src/ax/AX.c"),
            Object(Matching, "dolphin/src/ax/AXAlloc.c"),
            Object(Matching, "dolphin/src/ax/AXAux.c"),
            Object(Matching, "dolphin/src/ax/AXCL.c"),
            Object(Matching, "dolphin/src/ax/AXOut.c"),
            Object(Matching, "dolphin/src/ax/AXSPB.c"),
            Object(Matching, "dolphin/src/ax/AXVPB.c"),
            Object(Matching, "dolphin/src/ax/AXComp.c"),
            Object(Matching, "dolphin/src/ax/DSPCode.c"),
            Object(Matching, "dolphin/src/ax/AXProf.c"),
        ],
    ),
    DolphinLib(
        "axfx",
        [
            Object(Matching, "dolphin/src/axfx/reverb_hi.c"),
            Object(Matching, "dolphin/src/axfx/reverb_std.c"),
            Object(Matching, "dolphin/src/axfx/chorus.c"),
            Object(Matching, "dolphin/src/axfx/delay.c"),
            Object(Matching, "dolphin/src/axfx/axfx.c"),
            Object(Matching, "dolphin/src/axfx/reverb_hi_4ch.c"),
        ],
    ),
    DolphinLib(
        "base",
        [
            Object(Matching, "dolphin/src/base/PPCArch.c"),
        ],
    ),
    DolphinLib(
        "card",
        [
            Object(Matching, "dolphin/src/card/CARDBios.c"),
            Object(Matching, "dolphin/src/card/CARDUnlock.c"),
            Object(Matching, "dolphin/src/card/CARDRdwr.c"),
            Object(Matching, "dolphin/src/card/CARDBlock.c"),
            Object(Matching, "dolphin/src/card/CARDDir.c"),
            Object(Matching, "dolphin/src/card/CARDCheck.c"),
            Object(Matching, "dolphin/src/card/CARDMount.c"),
            Object(Matching, "dolphin/src/card/CARDFormat.c"),
            Object(Matching, "dolphin/src/card/CARDOpen.c", extra_cflags=sdk_char_signed),
            Object(Matching, "dolphin/src/card/CARDCreate.c"),
            Object(Matching, "dolphin/src/card/CARDRead.c"),
            Object(Matching, "dolphin/src/card/CARDWrite.c"),
            Object(Matching, "dolphin/src/card/CARDDelete.c"),
            Object(Matching, "dolphin/src/card/CARDStat.c"),
            Object(Matching, "dolphin/src/card/CARDStatEx.c"),
            Object(Matching, "dolphin/src/card/CARDNet.c"),
        ],
    ),
    DolphinLib(
        "db",
        [
            Object(Matching, "dolphin/src/db/db.c"),
        ],
    ),
    DolphinLib(
        "dsp",
        [
            Object(Matching, "dolphin/src/dsp/dsp.c"),
            Object(Matching, "dolphin/src/dsp/dsp_debug.c"),
            Object(Matching, "dolphin/src/dsp/dsp_task.c"),
        ],
    ),
    DolphinLib(
        "dvd",
        [
            Object(Matching, "dolphin/src/dvd/dvdlow.c", extra_cflags=sdk_char_signed),
            Object(Matching, "dolphin/src/dvd/dvdfs.c", extra_cflags=sdk_char_signed),
            Object(Matching, "dolphin/src/dvd/dvd.c", extra_cflags=sdk_char_signed),
            Object(Matching, "dolphin/src/dvd/dvdqueue.c", extra_cflags=sdk_char_signed),
            Object(Matching, "dolphin/src/dvd/dvderror.c", extra_cflags=sdk_char_signed),
            Object(Matching, "dolphin/src/dvd/dvdidutils.c", extra_cflags=sdk_char_signed),
            Object(Matching, "dolphin/src/dvd/dvdFatal.c", extra_cflags=sdk_char_signed),
            Object(Matching, "dolphin/src/dvd/fstload.c", extra_cflags=sdk_char_signed),
        ],
    ),
    DolphinLib(
        "exi",
        [
            Object(Matching, "dolphin/src/exi/EXIBios.c", cflags=cflags_sdk_exibios),
            Object(Matching, "dolphin/src/exi/EXIUart.c"),
        ],
    ),
    DolphinLib(
        "gx",
        [
            Object(Matching, "dolphin/src/gx/GXInit.c"),
            # RotU's unofficial DEBUG and RELEASE link Rat's object here, so ROTU is named too.
            Object(MatchingExcept("RAT/PROTO/DEBUG", "ROTU"), "dolphin/src/gx/GXFifo.c"),
            Object(Matching, "dolphin/src/gx/GXAttr.c"),
            Object(Matching, "dolphin/src/gx/GXMisc.c"),
            Object(Matching, "dolphin/src/gx/GXGeometry.c"),
            Object(Matching, "dolphin/src/gx/GXFrameBuf.c"),
            Object(Matching, "dolphin/src/gx/GXLight.c"),
            Object(Matching, "dolphin/src/gx/GXTexture.c"),
            Object(Matching, "dolphin/src/gx/GXBump.c"),
            Object(Matching, "dolphin/src/gx/GXTev.c"),
            Object(Matching, "dolphin/src/gx/GXPixel.c"),
            Object(Matching, "dolphin/src/gx/GXDisplayList.c"),
            Object(Matching, "dolphin/src/gx/GXVert.c"),
            Object(Matching, "dolphin/src/gx/GXTransform.c"),
            Object(Matching, "dolphin/src/gx/GXVerify.c"),
            Object(NonMatching, "dolphin/src/gx/GXVerifXF.c"),
            Object(NonMatching, "dolphin/src/gx/GXVerifRAS.c"),
            Object(Matching, "dolphin/src/gx/GXSave.c"),
            Object(Matching, "dolphin/src/gx/GXPerf.c"),
        ],
    ),
    DolphinLib(
        "hio",
        [
            Object(Matching, "dolphin/src/hio/hio.c"),
        ],
    ),
    DolphinLib(
        "mix",
        [
            Object(Matching, "dolphin/src/mix/mix.c"),
        ],
    ),
    DolphinLib(
        "mtx",
        [
            Object(Matching, "dolphin/src/mtx/mtx.c", extra_cflags=sdk_char_signed),
            Object(Matching, "dolphin/src/mtx/mtx44.c", extra_cflags=sdk_char_signed),
        ],
    ),
    DolphinLib(
        "odenotstub",
        [
            Object(Matching, "dolphin/src/odenotstub/odenotstub.c"),
        ],
    ),
    DolphinLib(
        "os",
        [
            Object(Matching, "dolphin/src/os/OS.c"),
            Object(Matching, "dolphin/src/os/OSAddress.c"),
            Object(Matching, "dolphin/src/os/OSAlarm.c"),
            Object(Matching, "dolphin/src/os/OSAlloc.c"),
            Object(Matching, "dolphin/src/os/OSArena.c"),
            Object(Matching, "dolphin/src/os/OSAudioSystem.c"),
            Object(Matching, "dolphin/src/os/OSCache.c"),
            Object(Matching, "dolphin/src/os/OSContext.c"),
            Object(Matching, "dolphin/src/os/OSError.c"),
            Object(Matching, "dolphin/src/os/OSExec.c"),
            Object(Matching, "dolphin/src/os/OSFont.c"),
            Object(Matching, "dolphin/src/os/OSInterrupt.c"),
            Object(Matching, "dolphin/src/os/OSLink.c"),
            Object(Matching, "dolphin/src/os/OSMemory.c"),
            Object(Matching, "dolphin/src/os/OSMutex.c"),
            Object(Matching, "dolphin/src/os/OSReboot.c"),
            Object(Matching, "dolphin/src/os/OSReset.c"),
            Object(Matching, "dolphin/src/os/OSResetSW.c"),
            Object(Matching, "dolphin/src/os/OSRtc.c"),
            Object(Matching, "dolphin/src/os/OSSemaphore.c"),
            Object(Matching, "dolphin/src/os/OSSync.c"),
            Object(Matching, "dolphin/src/os/OSThread.c"),
            Object(Matching, "dolphin/src/os/OSTime.c"),
            Object(Matching, "dolphin/src/os/__start.c"),
            Object(Matching, "dolphin/src/os/__ppc_eabi_init.cpp"),
        ],
    ),
    DolphinLib(
        "pad",
        [
            Object(Matching, "dolphin/src/pad/Padclamp.c"),
            Object(Matching, "dolphin/src/pad/Pad.c"),
        ],
    ),
    DolphinLib(
        "si",
        [
            Object(Matching, "dolphin/src/si/SIBios.c"),
            Object(Matching, "dolphin/src/si/SISamplingRate.c"),
        ],
    ),
    DolphinLib(
        "vi",
        [
            Object(Matching, "dolphin/src/vi/vi.c"),
            Object(Matching, "dolphin/src/vi/i2c.c"),
            Object(Matching, "dolphin/src/vi/initphilips.c"),
            Object(Matching, "dolphin/src/vi/gpioexi.c"),
        ],
    ),
    {
        "lib": "OdemuExi2",
        "mw_version": "GC/1.3.2",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "OdemuExi2/DebuggerDriver.c"),
        ],
    },
    RenderWareLib(
        "rpcollis",
        cflags_rpcollis,
        [
            Object(NonMatching, "rwsdk/plugin/collis/ctdata.c"),
            Object(NonMatching, "rwsdk/plugin/collis/ctquery.c"),
            Object(NonMatching, "rwsdk/plugin/collis/colldata.c"),
            Object(NonMatching, "rwsdk/plugin/collis/collquery.c"),
            Object(NonMatching, "rwsdk/include/gcn/rpdbgerr_1.c"),
        ],
    ),
    RenderWareLib(
        "rphanim",
        cflags_rphanim,
        [
            Object(NonMatching, "rwsdk/plugin/hanim/stdkey.c"),
            Object(NonMatching, "rwsdk/plugin/hanim/rphanim.c"),
        ],
    ),
    RenderWareLib(
        "rpmatfx",
        cflags_rpmatfx,
        [
            Object(NonMatching, "rwsdk/plugin/matfx/rpmatfx.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/effectPipesGcn.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/multiTexGcnData.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/multiTexGcnPipe.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/multiTexGcn.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/nbtGen.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/multiTex.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/multiTexEffect.c"),
            Object(NonMatching, "rwsdk/include/gcn/rpdbgerr_2.c"),
        ],
    ),
    RenderWareLib(
        "rpptank",
        cflags_rpptank,
        [
            Object(NonMatching, "rwsdk/plugin/ptank/rpptank.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcncallbacks.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcnrender.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcntransforms.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_ppm.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_ppm.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_cs_nr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_cs_nr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_pps_nr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_pps_nr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_cs_ppr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_cs_ppr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_pps_ppr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_pps_ppr.c"),
        ],
    ),
    RenderWareLib(
        "rpskinmatfx",
        cflags_rpskinmatfx,
        [
            Object(NonMatching, "rwsdk/plugin/skin2/bsplit.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/rpskin.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skingcn.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skinstream.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/instance/instanceskin.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skinmatrixblend.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skingcnasm.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skinmatfxgcn.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skingcnm.c"),
            Object(NonMatching, "rwsdk/include/gcn/rpdbgerr_3.c"),
        ],
    ),
    RenderWareLib(
        "rpusrdat",
        cflags_rpusrdat,
        [
            # Release seems to have an older version of rpusrdat for some reason.
            Object(NonMatching, "rwsdk/plugin/userdata/debug/rpusrdat.c") if version_num == 0 else
            Object(NonMatching, "rwsdk/plugin/userdata/release/rpusrdat.c"),
        ],
    ),
    RenderWareLib(
        "rpworld",
        cflags_rpworld,
        [
            Object(NonMatching, "rwsdk/world/babinwor.c"),
            Object(NonMatching, "rwsdk/world/baclump.c"),
            Object(NonMatching, "rwsdk/world/bageomet.c"),
            Object(NonMatching, "rwsdk/world/balight.c"),
            Object(NonMatching, "rwsdk/world/bamateri.c"),
            Object(NonMatching, "rwsdk/world/bamatlst.c"),
            Object(NonMatching, "rwsdk/world/bamesh.c"),
            Object(NonMatching, "rwsdk/world/bameshop.c"),
            Object(NonMatching, "rwsdk/world/basector.c"),
            Object(NonMatching, "rwsdk/world/baworld.c"),
            Object(NonMatching, "rwsdk/world/baworobj.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/bapipew.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/gcpipe.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/vtxfmt.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/wrldpipe.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/nodeGameCubeAtomicAllInOne.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/nodeGameCubeWorldSectorAllInOne.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/gclights.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/gcmorph.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/native.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/setup.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/geomcond.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/geominst.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/ibuffer.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/instancegeom.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/instanceworld.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/itools.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/vbuffer.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/vtools.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/vtxdesc.c"),
            Object(NonMatching, "rwsdk/include/gcn/rpdbgerr_4.c"),
        ],
    ),
    RenderWareLib(
        "rtanim",
        cflags_rtanim,
        [
            Object(NonMatching, "rwsdk/tool/anim/rtanim.c"),
            Object(NonMatching, "rwsdk/include/gcn/rpdbgerr_5.c"),
        ],
    ),
    RenderWareLib(
        "rtcharse",
        cflags_rtcharse,
        [
            Object(NonMatching, "rwsdk/tool/charse/chrprint.c"),
            Object(NonMatching, "rwsdk/tool/charse/rtcharse.c"),
            Object(NonMatching, "rwsdk/include/gcn/rpdbgerr_6.c"),
        ],
    ),
    RenderWareLib(
        "rwcore",
        cflags_rwcore,
        [
            Object(NonMatching, "rwsdk/src/plcore/babinary.c"),
            Object(NonMatching, "rwsdk/src/plcore/bacolor.c"),
            Object(NonMatching, "rwsdk/src/plcore/badebug.c"),
            Object(NonMatching, "rwsdk/src/plcore/baerr.c"),
            Object(NonMatching, "rwsdk/src/plcore/baimmedi.c"),
            Object(NonMatching, "rwsdk/src/plcore/bamatrix.c"),
            Object(NonMatching, "rwsdk/src/plcore/bamemory.c"),
            Object(NonMatching, "rwsdk/src/plcore/baresour.c"),
            Object(NonMatching, "rwsdk/src/plcore/bastream.c"),
            Object(NonMatching, "rwsdk/src/plcore/batkbin.c"),
            Object(NonMatching, "rwsdk/src/plcore/batkreg.c"),
            Object(NonMatching, "rwsdk/src/plcore/bavector.c"),
            Object(NonMatching, "rwsdk/src/plcore/resmem.c"),
            Object(NonMatching, "rwsdk/src/plcore/rwdbgerr.c"),
            Object(NonMatching, "rwsdk/src/plcore/rwgrp.c"),
            Object(NonMatching, "rwsdk/src/plcore/rwstring.c"),
            Object(NonMatching, "rwsdk/os/gcn/osintf.c"),
            Object(NonMatching, "rwsdk/src/babbox.c"),
            Object(NonMatching, "rwsdk/src/babincam.c"),
            Object(NonMatching, "rwsdk/src/babinfrm.c"),
            Object(NonMatching, "rwsdk/src/babintex.c"),
            Object(NonMatching, "rwsdk/src/bacamera.c"),
            Object(NonMatching, "rwsdk/src/badevice.c"),
            Object(NonMatching, "rwsdk/src/baframe.c"),
            Object(NonMatching, "rwsdk/src/baimage.c"),
            Object(NonMatching, "rwsdk/src/baimras.c"),
            Object(NonMatching, "rwsdk/src/baraster.c"),
            Object(NonMatching, "rwsdk/src/baresamp.c"),
            Object(NonMatching, "rwsdk/src/basync.c"),
            Object(NonMatching, "rwsdk/src/batextur.c"),
            Object(NonMatching, "rwsdk/src/batypehf.c"),
            Object(NonMatching, "rwsdk/driver/common/palquant.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dl2drend.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dlconvrt.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dldevice.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dlraster.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dlrendst.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dlsprite.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dltexdic.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dltextur.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dltoken.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/baim3d.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/bapipe.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2altmdl.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2core.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2define.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2dep.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2heap.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2renderstate.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2resort.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/gcn/im3dpipe.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/gcn/nodeDolphinSubmitNoLight.c"),
        ],
    ),
    RenderWareLib(
        "rtfsyst",
        cflags_rtfsyst,
        [
            # Release seems to have a different (older?) version of rtfsyst for some reason.
            Object(NonMatching, "rwsdk/tool/fsyst/debug/rtfsmgr.c") if version_num == 0 else
            Object(NonMatching, "rwsdk/tool/fsyst/release/rtfsmgr.c"),
        ],
    ),
    RenderWareLib(
        "rtintsec",
        cflags_rtintsec,
        [
            Object(NonMatching, "rwsdk/tool/intsec/rtintsec.c"),
        ],
    ),
    RenderWareLib(
        "rtquat",
        cflags_rtquat,
        [
            Object(NonMatching, "rwsdk/tool/quat/rtquat.c"),
        ],
    ),
    RenderWareLib(
        "rtskinsp",
        cflags_rtskinsp,
        [
            Object(NonMatching, "rwsdk/tool/sknsplit/skinsplit.c"),
            Object(NonMatching, "rwsdk/tool/sknsplit/rtskinsp.c"),
        ],
    ),
    RenderWareLib(
        "rtslerp",
        cflags_rtslerp,
        [
            Object(NonMatching, "rwsdk/tool/slerp/rtslerp.c"),
        ],
    ),
    RenderWareLib(
        "rttilerd",
        cflags_rttilerd,
        [
            Object(NonMatching, "rwsdk/tool/tilerd/rttilerd.c"),
        ],
    ),
    DolphinLib(
        "kpad",
        [
            Object(NonMatching, "revolution/kpad/src/KPAD.c"),
        ],
    ),
    DolphinLib(
        "wpad",
        [
            Object(NonMatching, "revolution/wpad/src/wpadv3.c"),
        ],
    ),
]


# Another game's version builds only the units merged for it. Its SDK, RELs and other units link from its splits.
# An unofficial build with another version's `libraries` builds them as that version does, Rat's own at this config.
if GAME != "RAT":
    game = config.libs[0]
    libraries = config.link_only and UNOFFICIAL[config.version][2]
    config.libs = [{**game, "objects": [obj for obj in game["objects"] if obj.completed]}] + (
        config.libs[1:] if libraries else []
    )
    config.warn_missing_config = False

# The Crash Bandicoot / GOOL module (--crash). Its units have no original in any DOL, so they aren't in the splits:
# crash_link_order adds them to the DOL's link after the game's own units, and they link from source. They're named
# <game>/Engine/Game/crash/<unit> and tracked in their own progress category, apart from the decompiled game code.
CRASH_UNITS = [
    "cGfx.cpp",
    "cGool.cpp",
    "cGoolHost.cpp",
    "cMath.cpp",
    "cNS.cpp",
    "cPlatformEE.cpp",
    "cSolid.cpp",
    "zGoolCollide.cpp",
    "zGoolEnv.cpp",
    "zGoolEventBridge.cpp",
    "zGoolObject.cpp",
    "zGoolRender.cpp",
    "zGoolShadow.cpp",
    "zGoolSweep.cpp",
    "zModelView.cpp",
    "zDebugView.cpp",
    "zAnimConvert.cpp",
    "zRwClump.cpp",
    "zRwCompat.cpp",
    "zCrashAssets.cpp",
    "zCrashEnv.cpp",
]


def crash_unit_name(unit: str) -> str:
    game_dir = "GAME" if GAME == "INCREDIBLES" else "Engine/Game"
    return f"{game_root}/{game_dir}/crash/{unit}"


if args.crash:
    config.libs[0]["objects"].extend(
        Object(Matching, crash_unit_name(unit), source=f"Engine/Game/crash/{unit}", progress_category="crash")
        for unit in CRASH_UNITS
    )

# The all-games module (--allgames): units like the Crash ones, with no original, linked from source after the game's
# own. Each is a path under src/Engine/Game; Rise of the Underminer's and The Incredibles' ported units join this list
# as they're ported (docs/allgames.md).
ALLGAMES_UNITS = [
    "allgames/zAllGames.cpp",
    "allgames/zAllGamesCrashPlayer.cpp",  # Crash as a player (PLC1, with --crash; empty without)
    # Rise of the Underminer's NPCs (docs/allgames.md): the IN2 melee NPC and NPC combat Ratatouille doesn't build,
    # each NPC, and what they use (boss brain, freeze effect, boss meter)
    "zNPCMelee.cpp",
    "zNPCCombat.cpp",
    "in2/zNPCBlurFX.cpp",
    "in2/zNPCBomber.cpp",
    "in2/zNPCBossUnderminerDrill.cpp",
    "in2/zNPCBossUnderminerUM.cpp",
    "in2/zNPCChicken.cpp",
    "in2/zNPCChickenFX.cpp",
    "in2/zNPCDriller.cpp",
    "in2/zNPCDrillMovementDust.cpp",
    "in2/zNPCEnforcer.cpp",
    "in2/zNPCFireball.cpp",
    "in2/zNPCGroundShooter.cpp",
    "in2/zNPCProjectileExplodingGrub.cpp",
    "in2/zNPCRat.cpp",
    "in2/zNPCRobotTank.cpp",
    "in2/zNPCScientist.cpp",
    "in2/zFXBossBrain.cpp",
    "in2/zFXFreezeNPC.cpp",
    "in2/zUICustomGenericHUD.cpp",
    "zTurretSmoke.cpp",  # the robot tank's turret smoke
    "in2/zFreezableObject.cpp",  # Rise of the Underminer's freezable objects (stage 3)
    "allgames/zAllGamesInteractions.cpp",  # its lifts and ice bridges (stage 3)
    # Rise of the Underminer's players (docs/allgames.md, stage 3): its player layer and Mr. Incredible, Frozone, their
    # actions, the helper AI and the HUD meters, all generated into allgames/in2 (namespace in2)
    "allgames/in2/zIN2CommonPlayer.cpp",
    "allgames/in2/zIN2CommonPlayerActions.cpp",
    "allgames/in2/zIN2FXFrozoneDodge.cpp",
    "allgames/in2/zIN2FXFrozoneSkis.cpp",
    "allgames/in2/zIN2FXScreenCrack.cpp",
    "allgames/in2/zIN2FrozonePlayer.cpp",
    "allgames/in2/zIN2FrozonePlayerActions.cpp",
    "allgames/in2/zIN2HelperAI.cpp",
    "allgames/in2/zIN2HudExperiencePointMeter.cpp",
    "allgames/in2/zIN2HudHealthMeter.cpp",
    "allgames/in2/zIN2HudSuperMoveVials.cpp",
    "allgames/in2/zIN2MrIncrediblePlayer.cpp",
    "allgames/in2/zIN2MrIncrediblePlayerActions.cpp",
    "allgames/in2/zIN2Player.cpp",
    "allgames/in2/zIN2PlayerAction.cpp",
    "allgames/in2/zIN2UICustomHUD.cpp",  # its two-player HUD, which they and the pickups fill
    "zCombatCombo.cpp",  # Mr. Incredible's combo counter
]

# Units the game builds from shared source but doesn't link (they're not in its splits), which the all-games units
# use; the link adds each one its target version's splits leave out (Ratatouille's DEBUG also leaves out zFXPunchSnow.cpp)
ALLGAMES_SHARED_UNITS = [
    "Engine/Core/x/xLaserBolt.cpp",  # Rise of the Underminer's NPCs' laser bolts
    "Engine/Game/zFXPunchSnow.cpp",  # Frozone's punches
]


def allgames_unit_name(unit: str) -> str:
    # its own folder, so a unit another game builds under the same name (zNPCMelee.cpp) stays apart
    return f"{game_root}/allgames/{unit}"


if args.allgames:
    config.libs[0]["objects"].extend(
        Object(Matching, allgames_unit_name(unit), source=f"Engine/Game/{unit}", progress_category="allgames")
        for unit in ALLGAMES_UNITS
    )


def split_units(version: str) -> List[str]:
    """A target version's units in link order (its splits.txt)."""
    splits = (Path("config") / version / "splits.txt").read_text(encoding="utf-8")
    return [m[1] for m in re.finditer(r"^(\S[^:]*):", splits, re.M)][1:]


def unofficial_link_order(module_id: int, objects: List[str]) -> List[str]:
    """An unofficial build's DOL link (UNOFFICIAL's `libraries`), in this order:
    - the game's own units
    - the other version's game units its game's MASTER doesn't link (its debug-only units), when the tree builds them
      for this game from shared source, and UNOFFICIAL's `extra` units, each after its predecessor there
    - the other version's libraries, with the game's own library units the predicate leaves to the game's split and
      the other one lacks, each after its predecessor, and UNOFFICIAL's fifth field's library in the third
      version's order"""
    if module_id != 0:
        return objects
    foreign = UNOFFICIAL[config.version][0]
    f_game, f_version, _ = foreign.split("/")
    f_root = {"RAT": "rt", "ROTU": "in2"}[f_game] + "/"
    f_units = split_units(foreign)
    f_master = set(split_units(f"{f_game}/{f_version}/MASTER"))
    shared = {obj.name for obj in config.libs[0]["objects"] if f"Game/{f_root}" not in obj.options["source"]}
    extra = UNOFFICIAL[config.version][3] if len(UNOFFICIAL[config.version]) > 3 else []
    extra = {obj.name for obj in config.libs[0]["objects"] if obj.options["source"] in extra}
    # Each of this game's units under the other game's unit name, which GameObject gives it there
    names = {}
    for obj in config.libs[0]["objects"]:
        parts = obj.options["source"].split("/")
        if parts[1] == "Game" and len(parts) == 4:
            parts.pop(2)
        names[f_root + "/".join(parts)] = obj.name
    order = [name for name in objects if name.startswith(f"{game_root}/")]
    at = 0
    for name in f_units:
        if not name.startswith(f_root):
            continue
        mine = names.get(name)
        if mine in order:
            at = order.index(mine) + 1
        elif mine in shared and (name not in f_master or mine in extra):
            order.insert(at, mine)
            at += 1
    libs = [name for name in f_units if not name.startswith(f_root)]
    swap, prefixes = UNOFFICIAL[config.version][4] if len(UNOFFICIAL[config.version]) > 4 else (None, ())
    for prefix in prefixes:
        block = [i for i, name in enumerate(libs) if name.startswith(prefix)]
        assert block == list(range(block[0], block[-1] + 1)), f"{prefix} isn't one run in {foreign}'s link order"
        libs[block[0] : block[-1] + 1] = [name for name in split_units(swap) if name.startswith(prefix)]
    at = 0
    for name in objects:
        if name.startswith(f"{game_root}/"):
            continue
        if name in libs:
            at = libs.index(name) + 1
        elif not UNOFFICIAL[config.version][1](name):
            libs.insert(at, name)
            at += 1
    return order + libs


if config.link_only and UNOFFICIAL[config.version][2]:
    config.link_order_callback = unofficial_link_order


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


def crash_link_order(base, names=None):
    """Wraps a link order callback (or none) to add the Crash units (or the given unit names) to the DOL, after the
    game's last unit."""

    def callback(module_id: int, objects: List[str]) -> List[str]:
        if base is not None:
            objects = base(module_id, objects)
        if module_id != 0:
            return objects
        units = names if names is not None else [crash_unit_name(unit) for unit in CRASH_UNITS]
        objects = [name for name in objects if name not in units]
        at = max((i + 1 for i, name in enumerate(objects) if name.startswith(f"{game_root}/")), default=len(objects))
        return objects[:at] + units + objects[at:]

    return callback


if args.crash:
    config.link_order_callback = crash_link_order(config.link_order_callback)
def allgames_shared_names() -> List[str]:
    linked = set(split_units(config.version))
    names = []
    for path in ALLGAMES_SHARED_UNITS:
        name = GameObject(Matching, path).name
        if name not in linked:
            names.append(name)
    return names


if args.allgames:
    config.link_order_callback = crash_link_order(
        config.link_order_callback,
        allgames_shared_names() + [allgames_unit_name(unit) for unit in ALLGAMES_UNITS],
    )


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
]
if args.crash:
    config.progress_categories.append(ProgressCategory("crash", "Crash/GOOL Module"))
if args.allgames:
    config.progress_categories.append(ProgressCategory("allgames", "All-Games Module"))
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if MODE == "CONFIGURE":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif MODE == "PROGRESS":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + MODE)
