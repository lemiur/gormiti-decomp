#!/usr/bin/env python3

###
# The project table: compiler flags, libraries and the object matching status.
# Read (interpreted, never run by Python) by build/tools/configure.exe, which
# generates build.ninja and the related files.
#
# Usage:
#   build/tools/configure.exe
#   tools/bin/ninja.exe
#
# Not runnable with Python: the generator is the C port of dtk-template's
# tools/project.py (tools/c/tools/project). Build the C tools with tools/build_c.cmd.
###

import argparse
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

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GORMITI",  # 0: Gormiti: The Lords of Nature! (Wii, USA); placeholder ID, see orig/INVENTORY.md
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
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
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
parser.add_argument(
    "--objcache",
    action=argparse.BooleanOptionalAction,
    default=False,
    help="serve MWCC compiles from the shared object cache (build/tools/objcache.exe)",
)
args = parser.parse_args()

# Prefer locally pinned tools (see docs/toolchain.md) over downloads.
# tools/bin/ holds the release binaries, tools/compilers/ the mwcceppc versions.
_LOCAL_TOOLS = {
    "dtk": Path("tools/bin/dtk.exe"),
    "objdiff": Path("tools/bin/objdiff-cli.exe"),
    "ninja": Path("tools/bin/ninja.exe"),
    "compilers": Path("tools/compilers"),
    "binutils": Path("tools/bin/binutils"),
    "sjiswrap": Path("tools/bin/sjiswrap.exe"),
}
for _name, _path in _LOCAL_TOOLS.items():
    if getattr(args, _name) is None and _path.exists():
        setattr(args, _name, _path)

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
config.objcache = args.objcache
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.8.4"
config.objdiff_tag = "v3.8.2"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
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
]
if args.debug:
    config.ldflags.append("-gdwarf-2")
if args.map:
    config.ldflags.append("-mapunused")
    config.ldflags.append("-listclosure")

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# PROVISIONAL for GORMITI: no unit has been matched yet. The library profiles below
# are carried over from the SHSM project (same engine family, same FMOD Ex and
# RenderWare builds; see docs/toolchain.md) and are hypotheses until a unit of each
# library matches here.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    cflags_base.extend(["-sym dwarf-2", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks runtime (SHSM profile)
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline auto",
    "-func_align 4",
]

# MSL C and C++ (SHSM profile)
cflags_msl = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse",
    '-pragma "readonly_strings on"',
    "-gccinc",
    "-common off",
    "-inline auto",
    "-ipa file",
    "-func_align 4",
    "-fp_contract off",
]

# MetroTRK (SHSM profile)
cflags_trk = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool",
    "-gccinc",
    "-common off",
    "-pool off",
    "-inline auto",
    "-func_align 4",
]

# Climax engine and game code (SHSM profile)
cflags_game = [
    *cflags_base,
    "-func_align 4",
    "-fp_contract off",
    "-use_lmw_stmw on",
    "-str noreuse",
    "-O3",
    "-ipa file",
]

# RenderWare Graphics 3.7 (libs/Spirit/Graphics; SHSM profile)
cflags_rw = [*cflags_game]

# FMOD Ex and the Event system (libs/FMOD; SHSM profile)
cflags_fmod = [*cflags_game, "-i include/fmod"]

# Home Button Menu (SHSM profile)
cflags_hbm = [
    *cflags_base,
    "-ipa file",
    "-fp_contract off",
    "-sdata 0",
    "-sdata2 0",
    "-RTTI on",
    "-i include/revolution/hbm",
]

# RVL SDK banners: "Dec 11 2009 (0x4302_145)" -> CodeWarrior for Wii 1.0 (4.3 build 145).
config.linker_version = "Wii/1.0"


# GX: the SDK objects are built without fused multiply-add contraction (as in SHSM).
cflags_gx = ["-fp_contract off"]


def RVLSDKLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": [*cflags_base, "-ipa file"],
        "progress_category": "sdk",
        "objects": objects,
    }


# Broadcom BTE: the protocol stack is built with GC/3.0a5 and the Wii glue units (gki_*, hcisu_h2, uusb_ppc,
# bte_hcisu, bte_init, bte_logmsg, bte_main, btu_task1) with Wii/1.0 per object, as in SHSM.
def BTELib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/3.0a5",
        "cflags": [*cflags_base, "-ipa file", "-fp_contract off"],
        "progress_category": "sdk",
        "objects": objects,
    }


# HBM banner here is "Dec 10 2009 (0x4302_145)" (SHSM's HBM was 0x4201_142, Wii/1.0a).
def HBMLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_hbm,
        "progress_category": "sdk",
        "objects": objects,
    }


def RuntimeLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": objects,
    }


def MSLLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_msl,
        "progress_category": "sdk",
        "objects": objects,
    }


# MetroTRK is built with Wii/1.0a (4.2 build 142), user's ruling 2026-11-28: targimpl's TRKPPCAccessFPRegister
# matches only under the 4.2 compilers, and every other TRK unit is exact under both 4.2 and 4.3.
def TRKLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0a",
        "cflags": cflags_trk,
        "progress_category": "sdk",
        "objects": objects,
    }


def RenderWareLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_rw,
        "progress_category": "renderware",
        "objects": objects,
    }


# SHSM's FMOD is Wii/1.0a (4.2); its notes say Gormiti's copy of
# MusicSettings::MusicSettings has the Wii/1.0-and-later shape, so Wii/1.0 here.
def FMODLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_fmod,
        "progress_category": "fmod",
        "objects": objects,
    }


# Bullet physics, YanAI, zlib, Mobiclip: no profile yet (game flags assumed).
def MiddlewareLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_game,
        "progress_category": "middleware",
        "objects": objects,
    }


# zlib (libs/ZLib): the game's flags without its trailing -O3, i.e. the base -O4,p (level 4, speed,
# peephole, schedule) with -func_align 4: the -O3 of cflags_game costs inflate_fast 255 rows, inflate
# 137 and inflate_table 1 (a re-extended index, a value reloaded instead of kept, a hoisted constant).
# -str noreuse keeps inflate's duplicated messages as separate copies, as retail does.
cflags_zlib = [
    *cflags_base,
    "-func_align 4",
    "-fp_contract off",
    "-use_lmw_stmw on",
    "-str noreuse",
    "-ipa file",
    "-i include/libs/ZLib/include",
]


def ZlibLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_zlib,
        "progress_category": "middleware",
        "objects": objects,
    }


# Bullet Physics (libs/bullet): the zlib profile, i.e. the game's flags without its trailing -O3 (the base
# -O4,p with -func_align 4): under -O3 btUnionFind's sortIslands and the btAlignedObjectArray quickSortInternal
# and swap it instantiates differ (43 rows); every function of the ported units matches at -O4,p. The Bullet
# source root is on the include path (Bullet's headers include each other as "LinearMath/btScalar.h"), and
# -cwd include resolves the bare same-directory names ("btVector3.h") from the including header's directory.
cflags_bullet = [
    *cflags_base,
    "-func_align 4",
    "-fp_contract off",
    "-use_lmw_stmw on",
    "-str noreuse",
    "-ipa file",
    "-cwd include",
    "-i include/libs/bullet/src",
]


def BulletLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_bullet,
        "progress_category": "middleware",
        "objects": objects,
    }


def GameLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
# Every unit of the link map, grouped by its library (.a) in link order; plain
# objects (no library) are "game". Generated by tools/setup/configure_libs.awk
# (docs/setup.md). Flip NonMatching -> Matching only when the unit is byte-identical
# and the gate passes.
config.libs = [
    GameLib(
        "game",
        [
            Object(NonMatching, "game/AI/AiDebug.cpp"),
            Object(NonMatching, "game/AI/AiManager.cpp"),
            Object(NonMatching, "game/AI/AiMessages.cpp"),
            Object(NonMatching, "game/AI/AiWaypoints.cpp"),
            Object(NonMatching, "game/AI/StateMachine/AIEvents.cpp"),
            Object(NonMatching, "game/AI/StateMachine/AIStateMachine.cpp"),
            Object(NonMatching, "game/AI/StateMachine/AIVariableSet.cpp"),
            Object(NonMatching, "game/AI/SmartObject/AiLavaPoolHelper.cpp"),
            Object(NonMatching, "game/AI/SmartObject/AiSmartObject.cpp"),
            Object(NonMatching, "game/AI/SmartObject/AiWaterPushBlock.cpp"),
            Object(NonMatching, "game/Controllers/CursorEvents.cpp"),
            Object(NonMatching, "game/Controllers/DoubleClickWatcher.cpp"),
            Object(NonMatching, "game/Controllers/PadEvent.cpp"),
            Object(NonMatching, "game/Controllers/Wii/WiiControlBehaviour.cpp"),
            Object(NonMatching, "game/Controllers/Wii/WiiControlManager.cpp"),
            Object(NonMatching, "game/Controllers/Wii/WiiPad_FX.cpp"),
            Object(NonMatching, "game/Controllers/Wii/WiiPad_Rumble.cpp"),
            Object(NonMatching, "game/Controllers/Gestures/Gesture.cpp"),
            Object(NonMatching, "game/FMV/FMVPlayer.cpp"),
            Object(NonMatching, "game/FMV/MpegPlayer/gcn/MpegPlayer_Wii.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseStateMachine.cpp"),
            Object(NonMatching, "game/FuseTransition/Fuse/FuseAnchor.cpp"),
            Object(NonMatching, "game/FuseTransition/Fuse/FuseAnchorArray.cpp"),
            Object(NonMatching, "game/FuseTransition/Fuse/FuseBinaryRead.cpp"),
            Object(NonMatching, "game/FuseTransition/Fuse/FuseDiagram.cpp"),
            Object(NonMatching, "game/FuseTransition/Fuse/FuseProperty.cpp"),
            Object(NonMatching, "game/FuseTransition/Fuse/FusePropertyGroup.cpp"),
            Object(NonMatching, "game/FuseTransition/Fuse/FusePropertyGroupArray.cpp"),
            Object(NonMatching, "game/FuseTransition/Fuse/FuseWorkspace.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_AddVelocity.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_ClearHitCounter.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_CreateDamageArea.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_CreateSFX.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_EnemyTracking.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_LimbOrientationOverride.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_Message.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_Misc.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_PlaySound.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_RainingAttack.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_SetAtomicVisible.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_SetAttackType.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_SetAttackWindow.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_SetCollidable.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_SetDamageRecievedModifier.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_SpawnEntity.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_SpecialAttackAction.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_TeleportCharacter.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_ThrowProjectile.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_ToggleAttack.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_ToggleLaser.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CEvent_VariableAction.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseEvents/CSMEvent.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CNode_Animation.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CNode_AnimationBase.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CNode_AnimBlend.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CNode_State.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CNode_StateBase.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CNode_SubAnimation.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CNode_SubAnimState.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CNode_Transition.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CNode_VariableDeclarations.cpp"),
            Object(NonMatching, "game/FuseTransition/FuseNodes/CSMNode.cpp"),
            Object(NonMatching, "game/LoadSave/LoadSave.cpp"),
            Object(NonMatching, "game/Objects/ObjectEvents.cpp"),
            Object(NonMatching, "game/Objects/Animation/AnimationHolder.cpp"),
            Object(NonMatching, "game/Objects/Animation/AnimationLODSettings.cpp"),
            Object(NonMatching, "game/Objects/Animation/AnimationManager.cpp"),
            Object(NonMatching, "game/Objects/Animation/AnimBehaviour.cpp"),
            Object(NonMatching, "game/Objects/Animation/AnimSFX.cpp"),
            Object(NonMatching, "game/Objects/Animation/BasicAnimatedObject.cpp"),
            Object(NonMatching, "game/Objects/Animation/DMorphAnimSupport.cpp"),
            Object(NonMatching, "game/Objects/Animation/EnemySpecificPlayerAnim.cpp"),
            Object(NonMatching, "game/Objects/Animation/SimpleAnimation.cpp"),
            Object(NonMatching, "game/Objects/Animation/SkinnedAtomicBoundsUpdater.cpp"),
            Object(NonMatching, "game/Objects/Animation/StateChangingObject.cpp"),
            Object(NonMatching, "game/Objects/Audio/AudioLocatorBehaviour.cpp"),
            Object(NonMatching, "game/Objects/Audio/AudioLocatorBehaviour2D.cpp"),
            Object(NonMatching, "game/Objects/Audio/AudioManager.cpp"),
            Object(NonMatching, "game/Objects/Audio/AudioMaterialMap.cpp"),
            Object(NonMatching, "game/Objects/Audio/AudioRelay.cpp"),
            Object(NonMatching, "game/Objects/Audio/AudioReverb.cpp"),
            Object(NonMatching, "game/Objects/Audio/Music.cpp"),
            Object(NonMatching, "game/Objects/Cameras/BaseCamera.cpp"),
            Object(NonMatching, "game/Objects/Cameras/CameraDirector.cpp"),
            Object(NonMatching, "game/Objects/Cameras/CameraPair.cpp"),
            Object(NonMatching, "game/Objects/Cameras/ConstraintCam.cpp"),
            Object(NonMatching, "game/Objects/Cameras/ControllerCam.cpp"),
            Object(NonMatching, "game/Objects/Cameras/DorisCam.cpp"),
            Object(NonMatching, "game/Objects/Cameras/FmaCam.cpp"),
            Object(NonMatching, "game/Objects/Cameras/FollowCam.cpp"),
            Object(NonMatching, "game/Objects/Cameras/GRConstraintCam.cpp"),
            Object(NonMatching, "game/Objects/Cameras/MapCamera.cpp"),
            Object(NonMatching, "game/Objects/Cameras/PositionSmoother.cpp"),
            Object(NonMatching, "game/Objects/Cameras/StaticCam.cpp"),
            Object(NonMatching, "game/Objects/Cameras/TargetTrackingCam.cpp"),
            Object(NonMatching, "game/Objects/Cameras/ZeldaCam.cpp"),
            Object(NonMatching, "game/Objects/Cameras/ZeldaCamSettings.cpp"),
            Object(NonMatching, "game/Objects/Characters/AIController.cpp"),
            Object(NonMatching, "game/Objects/Characters/AttacksTable.cpp"),
            Object(NonMatching, "game/Objects/Characters/characterbehaviour.cpp"),
            Object(NonMatching, "game/Objects/Characters/CharacterController.cpp"),
            Object(NonMatching, "game/Objects/Characters/CharacterEvents.cpp"),
            Object(NonMatching, "game/Objects/Characters/CharacterFilter.cpp"),
            Object(NonMatching, "game/Objects/Characters/CharacterSwap.cpp"),
            Object(NonMatching, "game/Objects/Characters/playercontroller.cpp"),
            Object(NonMatching, "game/Objects/Characters/PlayerCursor.cpp"),
            Object(NonMatching, "game/Objects/Characters/PlayerData.cpp"),
            Object(NonMatching, "game/Objects/Characters/PlayerMarker.cpp"),
            Object(NonMatching, "game/Objects/Characters/PlayerWeaponManager.cpp"),
            Object(NonMatching, "game/Objects/Characters/CharacterEffects/PlayerRing.cpp"),
            Object(NonMatching, "game/Objects/Cheats/CheatManager.cpp"),
            Object(NonMatching, "game/Objects/Clumps/ClumpBehaviour.cpp"),
            Object(NonMatching, "game/Objects/Clumps/ClumpWithCollision.cpp"),
            Object(NonMatching, "game/Objects/Clumps/SimpleClumpBehaviour.cpp"),
            Object(NonMatching, "game/Objects/Effects/Decals.cpp"),
            Object(NonMatching, "game/Objects/Effects/DistortObject.cpp"),
            Object(NonMatching, "game/Objects/Effects/DynamicTrails.cpp"),
            Object(NonMatching, "game/Objects/Effects/DynamicWater.cpp"),
            Object(NonMatching, "game/Objects/Effects/EffectWrapper.cpp"),
            Object(NonMatching, "game/Objects/Effects/FlexFilter.cpp"),
            Object(NonMatching, "game/Objects/Effects/FogConfig.cpp"),
            Object(NonMatching, "game/Objects/Effects/FullScreenEffectCfg.cpp"),
            Object(NonMatching, "game/Objects/Effects/GrassClumpManager.cpp"),
            Object(NonMatching, "game/Objects/Effects/HitEffect.cpp"),
            Object(NonMatching, "game/Objects/Effects/HitEffectManager.cpp"),
            Object(NonMatching, "game/Objects/Effects/SFXManager.cpp"),
            Object(NonMatching, "game/Objects/Effects/SFXMaterialMap.cpp"),
            Object(NonMatching, "game/Objects/Effects/shadows.cpp"),
            Object(NonMatching, "game/Objects/Effects/RVL/WaterRender.cpp"),
            Object(NonMatching, "game/Objects/FMA/FMAController.cpp"),
            Object(NonMatching, "game/Objects/FMA/FMAPlayerAnim.cpp"),
            Object(NonMatching, "game/Objects/FMA/FMAPlayerMover.cpp"),
            Object(NonMatching, "game/Objects/Generic/basebehaviour.cpp"),
            Object(NonMatching, "game/Objects/Generic/CharacterTeleporter.cpp"),
            Object(NonMatching, "game/Objects/Generic/FallBox.cpp"),
            Object(NonMatching, "game/Objects/Generic/Laser.cpp"),
            Object(NonMatching, "game/Objects/Generic/MovePath.cpp"),
            Object(NonMatching, "game/Objects/Generic/SmashableObject.cpp"),
            Object(NonMatching, "game/Objects/Generic/ToTeleport.cpp"),
            Object(NonMatching, "game/Objects/FrontEnd/BootSequence.cpp"),
            Object(NonMatching, "game/Objects/FrontEnd/FMA_Borders/FMABorder.cpp"),
            Object(NonMatching, "game/Objects/FrontEnd/GameMessage/GameMessage.cpp"),
            Object(NonMatching, "game/Objects/IGC/Wii/IGCBorder.cpp"),
            Object(NonMatching, "game/Objects/IGC/Wii/IGCCamera.cpp"),
            Object(NonMatching, "game/Objects/IGC/Wii/IGCCharacter.cpp"),
            Object(NonMatching, "game/Objects/IGC/Wii/IGCStream.cpp"),
            Object(NonMatching, "game/Objects/IGC/Wii/IGCTrigger.cpp"),
            Object(NonMatching, "game/Objects/IGC/Wii/IGCUtils.cpp"),
            Object(NonMatching, "game/Objects/IGC/Wii/WiiStreamingLoader.cpp"),
            Object(NonMatching, "game/Objects/Lights/Baselight.cpp"),
            Object(NonMatching, "game/Objects/Lights/Colorlight.cpp"),
            Object(NonMatching, "game/Objects/Lights/DirectionalLight.cpp"),
            Object(NonMatching, "game/Objects/Lights/FastLight.cpp"),
            Object(NonMatching, "game/Objects/Lights/FastLightSource.cpp"),
            Object(NonMatching, "game/Objects/Lights/Spotlight.cpp"),
            Object(NonMatching, "game/Objects/POI/PointOfInterest.cpp"),
            Object(NonMatching, "game/Objects/POI/PointOfInterestManager.cpp"),
            Object(NonMatching, "game/Objects/POI/PointTrigger.cpp"),
            Object(NonMatching, "game/Objects/Physics/CollisionObject.cpp"),
            Object(NonMatching, "game/Objects/Physics/InvisibleCollisionObject.cpp"),
            Object(NonMatching, "game/Objects/Physics/Movers/ArcMover.cpp"),
            Object(NonMatching, "game/Objects/SequenceObjects/animsequence_resource.cpp"),
            Object(NonMatching, "game/Objects/Settings/GameSettings.cpp"),
            Object(NonMatching, "game/Objects/Settings/SettingsManager.cpp"),
            Object(NonMatching, "game/Objects/SkyDome/SkyDome.cpp"),
            Object(NonMatching, "game/Objects/Spawning/BaseSpawner.cpp"),
            Object(NonMatching, "game/Objects/Spawning/DrakkonSpawner.cpp"),
            Object(NonMatching, "game/Objects/Spawning/GenericSpawner.cpp"),
            Object(NonMatching, "game/Objects/Spawning/ItemSpawner.cpp"),
            Object(NonMatching, "game/Objects/Spawning/ItemSpawnerController.cpp"),
            Object(NonMatching, "game/Objects/Spawning/LavaSpawner.cpp"),
            Object(NonMatching, "game/Objects/Spawning/PlayerCheckpoint.cpp"),
            Object(NonMatching, "game/Objects/Spawning/PlayerSpawner.cpp"),
            Object(NonMatching, "game/Objects/Spawning/SpawnerController.cpp"),
            Object(NonMatching, "game/Objects/Spawning/SpawnerWithClump.cpp"),
            Object(NonMatching, "game/Objects/Spawning/TimedSpawner.cpp"),
            Object(NonMatching, "game/Objects/Spawning/WaveSpawner.cpp"),
            Object(NonMatching, "game/Objects/Triggers/Activator.cpp"),
            Object(NonMatching, "game/Objects/Triggers/ButtonTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/Counter.cpp"),
            Object(NonMatching, "game/Objects/Triggers/CounterAdv.cpp"),
            Object(NonMatching, "game/Objects/Triggers/DataManipulatorFloat.cpp"),
            Object(NonMatching, "game/Objects/Triggers/DataTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/DistortionTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/FadeTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/FMVTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/KeeperTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/MessageBoxTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/MessageRelay.cpp"),
            Object(NonMatching, "game/Objects/Triggers/MovieTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/MusicTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/PadRumbleTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/PlaceHolderMsgTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/PlaneTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/PushBlockTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/ScreenShakeTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/SlowMoTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/StaticInit.cpp"),
            Object(NonMatching, "game/Objects/Triggers/STDVariableModifier.cpp"),
            Object(NonMatching, "game/Objects/Triggers/SwirlTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/TimeCounterTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/TutorialTrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/UITrigger.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/AreaDamageSphere.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/AreaTrigger2DPoly.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/AreaTriggerBase.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/AreaTriggerBox.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/AreaTriggerBoxCamera.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/AreaTriggerLogic.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/KillBox.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/LifeBox.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/SetSDOBox.cpp"),
            Object(NonMatching, "game/Objects/Weapons/ProjectileWeapon.cpp"),
            Object(NonMatching, "game/Objects/Weapons/ProjectileWeaponManager.cpp"),
            Object(NonMatching, "game/Objects/Weapons/ProjectileWeaponType.cpp"),
            Object(NonMatching, "game/Objects/Weapons/RainingProjectiles.cpp"),
            Object(NonMatching, "game/Objects/Weapons/RangeDamageManager.cpp"),
            Object(NonMatching, "game/Objects/Zone/BaseZone.cpp"),
            Object(NonMatching, "game/Objects/Zone/BaseZoneGraphics.cpp"),
            Object(NonMatching, "game/Objects/Zone/ZoneManager.cpp"),
            Object(NonMatching, "game/Objects/Zone/ZoneTrigger.cpp"),
            Object(NonMatching, "game/Objects/Combat/Combat.cpp"),
            Object(NonMatching, "game/Objects/Combat/CombatSkeleton.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/Capstan.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/Door.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/GlideFilter.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/Gust.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/InteractiveObject.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/JumpToMe.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/MovingPlatform.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/MovingPressurePlatform.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/PickUp.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/PressurePad.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/ProjectileTarget.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/ProximityObject.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/PushObject.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/SummonPoint.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/SwingPoint.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/Switch.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/UpThrustTeleport.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/WaterFilter.cpp"),
            Object(NonMatching, "game/Objects/CrystalConsole/GenBackground.cpp"),
            Object(NonMatching, "game/Objects/CrystalConsole/JigsawPuzzle.cpp"),
            Object(NonMatching, "game/Objects/CrystalConsole/TilePuzzle.cpp"),
            Object(NonMatching, "game/Objects/CrystalConsole/UICrystalConsole.cpp"),
            Object(NonMatching, "game/Objects/Debug/DebugLevelTester.cpp"),
            Object(NonMatching, "game/Test/AudioStressTester.cpp"),
            Object(NonMatching, "game/ProgressTracking/CutscenesTracker.cpp"),
            Object(NonMatching, "game/ProgressTracking/GameStatTracker.cpp"),
            Object(NonMatching, "game/ProgressTracking/SessionData.cpp"),
            Object(NonMatching, "game/ResourceLoader/ResourceLoader.cpp"),
            Object(NonMatching, "game/ResourceLoader/TextureProcessing.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/AssetTracker/AssetTracker.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/CollisionBsp/CollisionUtils.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/CollisionBsp/GeomTypes.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/FileSystem/EmbededFS.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/FileSystem/FileSystem.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/FileSystem/MemFS.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/FileSystem/ZStream.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/FileSystem/ASync/ASync.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/FileSystem/ASync/Wii/ASyncWii.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Font/NewFont.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Font/NewFontCache.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/GeometryPlugin/GeometryData.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/GeometryPlugin/GeometryDataBuild.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/CallStack.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/CLargeImage.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/CSV.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/MathUtils.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/StringCache.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/ThreadSync.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/utils.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jcomapi.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdapimin.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdapistd.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdatasrc_rw.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdcoefct.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdcolor.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jddctmgr.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdhuff.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdinput.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdmainct.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdmarker.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdmaster.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdmerge.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdphuff.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdpostct.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jdsample.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jerror.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jidctflt.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jidctfst.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jidctint.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jidctred.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jmemmgr.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jmemnobs.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jquant1.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jquant2.c"),
            Object(NonMatching, "game/SpiritFrameWork/Utils/jpeg-6b/jutils.c"),
            Object(NonMatching, "game/SpiritFrameWork/attributehandler/attributehandlerstrfuncs.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/attributehandler/cattributehandler.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/attributehandler/cclassfactory.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/attributehandler/csystemcommands.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/eventhandler/ceventhandler.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/eventhandler/eventhandlerstrfuncs.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/memoryhandler/FullHeapAllocator.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/memoryhandler/HeapAllocator.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/memoryhandler/memoryhandler.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/memoryhandler/MicroAllocator.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/memoryhandler/PageAllocator.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/memoryhandler/TurboAllocator.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/memoryhandler/VolatileMemory.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/misc/debugoutput.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/misc/idfromstring.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/resourcemanager/cresourcehandler.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/resourcemanager/cresourcemanager.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/resourcemanager/resourcemanagerstrfunc.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/streamhandler/streamhandler.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/Time/Time.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/ResourceDebug/LightDebug.cpp"),
            Object(NonMatching, "game/SpiritFrameWork/ResourceDebug/TextureDebug.cpp"),
            Object(NonMatching, "game/StateTransition/Loaders/animationloader.cpp"),
            Object(NonMatching, "game/System/BootMenu/BootMenu.cpp"),
            Object(NonMatching, "game/System/Core/CPUUtils.cpp"),
            Object(NonMatching, "game/System/Core/FastMath.cpp"),
            Object(NonMatching, "game/System/Core/TypeFixes.cpp"),
            Object(NonMatching, "game/System/Core/DebugUtils/Ps2Debug.cpp"),
            Object(NonMatching, "game/System/DebugMenu/BuildInfoOverlay.cpp"),
            Object(NonMatching, "game/System/DebugMenu/DebugHelper.cpp"),
            Object(NonMatching, "game/System/DebugMenu/DebugMenu.cpp"),
            Object(NonMatching, "game/System/DebugMenu/DebugObjects.cpp"),
            Object(NonMatching, "game/System/FileSystem/gcn/DVDHandler.cpp"),
            Object(NonMatching, "game/System/FileSystem/gcn/ROMFontText.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxS1Lib/ClimaxS1Lib.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ClimaxT1Animation.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ClimaxT1Atomic.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ClimaxT1Clump.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ClimaxT1Dictionary.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ClimaxT1Effect.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ClimaxT1Frame.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ClimaxT1Geometry.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ClimaxT1KeyFrame.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ClimaxT1Material.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/CompAnim.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/ProcAnim.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/scalekey.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxT1Effects/StreamAnim.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxTrailEffects/ClimaxTrailEffect.cpp"),
            Object(NonMatching, "game/System/Graphics/ClimaxTrailEffects/ClimaxTrailKeyFrame.cpp"),
            Object(NonMatching, "game/System/Graphics/Distortion/Distortion.cpp"),
            Object(NonMatching, "game/System/Graphics/FadeFX/FadeManager.cpp"),
            Object(NonMatching, "game/System/Graphics/FadeFX/SyncFX.cpp"),
            Object(NonMatching, "game/System/Graphics/FullScreenEffects/FullScreenEffects.cpp"),
            Object(NonMatching, "game/System/Graphics/FullScreenEffects/rvl/Bloom.cpp"),
            Object(NonMatching, "game/System/Graphics/FullScreenEffects/rvl/MotionBlur.cpp"),
            Object(NonMatching, "game/System/Graphics/Geometry/clippolyhedra.cpp"),
            Object(NonMatching, "game/System/Graphics/ParticleX/PxEmitter.cpp"),
            Object(NonMatching, "game/System/Graphics/ParticleX/PxField.cpp"),
            Object(NonMatching, "game/System/Graphics/ParticleX/PxObjects.cpp"),
            Object(NonMatching, "game/System/Graphics/ParticleX/PxParticleSet.cpp"),
            Object(NonMatching, "game/System/Graphics/ParticleX/RwInterface.cpp"),
            Object(NonMatching, "game/System/Graphics/ParticleX/RwPlugin.cpp"),
            Object(NonMatching, "game/System/Graphics/ParticleX/RwRender.cpp"),
            Object(NonMatching, "game/System/Graphics/SplineFX/AnimatedSplineEffect.cpp"),
            Object(NonMatching, "game/System/Graphics/RenderState/RenderState.cpp"),
            Object(NonMatching, "game/System/Graphics/RenderState/Rvl/TevCBMgr.cpp"),
            Object(NonMatching, "game/System/Graphics/Animation/cAnimInterpolatorPool.cpp"),
            Object(NonMatching, "game/System/Locale/locale.cpp"),
            Object(NonMatching, "game/System/Physics/BulletObjectsHolder.cpp"),
            Object(NonMatching, "game/System/Physics/BulletPhysics.cpp"),
            Object(NonMatching, "game/System/Physics/DynamicCharacterController.cpp"),
            Object(NonMatching, "game/System/Physics/KinematicCharacterController.cpp"),
            Object(NonMatching, "game/System/PlatformSpecific/Wii/patch_wii.cpp"),
            Object(NonMatching, "game/System/Types/Atomic.cpp"),
            Object(NonMatching, "game/System/Types/Camera.cpp"),
            Object(NonMatching, "game/System/Types/ClipPoly.cpp"),
            Object(NonMatching, "game/System/Types/Frame.cpp"),
            Object(NonMatching, "game/System/Types/Light.cpp"),
            Object(NonMatching, "game/System/Types/Spline.cpp"),
            Object(NonMatching, "game/System/mainloop/logic.cpp"),
            Object(NonMatching, "game/System/mainloop/mainloop.cpp"),
            Object(NonMatching, "game/System/mainloop/render.cpp"),
            Object(NonMatching, "game/System/startup/attachplugins.cpp"),
            Object(NonMatching, "game/System/startup/debugmsghandler.cpp"),
            Object(NonMatching, "game/System/startup/loadgamedatabase.cpp"),
            Object(NonMatching, "game/System/startup/registerimageloaders.cpp"),
            Object(NonMatching, "game/System/startup/startup.cpp"),
            Object(NonMatching, "game/System/startup/videomode.cpp"),
            Object(NonMatching, "game/System/startup/gcn/dlmem.cpp"),
            Object(NonMatching, "game/System/startup/gcn/gcn.cpp"),
            Object(NonMatching, "game/System/startup/gcn/homemenu.cpp"),
            Object(NonMatching, "game/System/toolkits/math/maths.cpp"),
            Object(NonMatching, "game/System/toolkits/rwaudresource/rwaudresource.cpp"),
            Object(NonMatching, "game/System/toolkits/video/axseq.c"),
            Object(NonMatching, "game/System/toolkits/video/THPAudioDecode.c"),
            Object(NonMatching, "game/System/toolkits/video/THPPlayer.c"),
            Object(NonMatching, "game/System/Audio/AsyncHandle.cpp"),
            Object(NonMatching, "game/System/Audio/audio.cpp"),
            Object(NonMatching, "game/System/Audio/audiomemory.cpp"),
            Object(NonMatching, "game/System/Audio/ReverbPresetCSVLoader.cpp"),
            Object(NonMatching, "game/System/Audio/FMOD/AsyncEventSource.cpp"),
            Object(NonMatching, "game/System/Audio/FMOD/EventSource.cpp"),
            Object(NonMatching, "game/System/Audio/FMOD/Helper.cpp"),
            Object(NonMatching, "game/System/Audio/FMOD/Listener.cpp"),
            Object(NonMatching, "game/System/Audio/FMOD/Source.cpp"),
            Object(NonMatching, "game/System/Audio/FMOD/System.cpp"),
            Object(NonMatching, "game/UI/SubtitleManager.cpp"),
            Object(NonMatching, "game/UI/TribalTrialsSummaryScreen.cpp"),
            Object(NonMatching, "game/UI/UI3DLayer.cpp"),
            Object(NonMatching, "game/UI/UI3DObj.cpp"),
            Object(NonMatching, "game/UI/UIGlobalStrings.cpp"),
            Object(NonMatching, "game/UI/UIHud.cpp"),
            Object(NonMatching, "game/UI/UIMapButton.cpp"),
            Object(NonMatching, "game/UI/UIOptionsUtils.cpp"),
            Object(NonMatching, "game/UI/UIPauseMenu.cpp"),
            Object(NonMatching, "game/UI/UISummaryScreen.cpp"),
            Object(NonMatching, "game/UI/UITester.cpp"),
            Object(NonMatching, "game/UI/UITitleScreen.cpp"),
            Object(NonMatching, "game/UI/UITribalTrials.cpp"),
            Object(NonMatching, "game/UI/UITutorialBox.cpp"),
            Object(NonMatching, "game/UI/WiiUIScreen.cpp"),
            Object(NonMatching, "game/UI/Framework/MainMenu/MainMenu.cpp"),
            Object(NonMatching, "game/UI/Framework/NewGame/NewGame.cpp"),
            Object(NonMatching, "game/UI/Framework/Options/Options.cpp"),
            Object(NonMatching, "game/UI/Framework/PauseMenu/PauseMenu.cpp"),
            Object(NonMatching, "game/UI/Hud/BossUIText.cpp"),
            Object(NonMatching, "game/UI/Hud/credits.cpp"),
            Object(NonMatching, "game/UI/Hud/CursorShadow.cpp"),
            Object(NonMatching, "game/UI/Hud/hud.cpp"),
            Object(NonMatching, "game/UI/Hud/HudUtils.cpp"),
            Object(NonMatching, "game/UI/Hud/Icon3D.cpp"),
            Object(NonMatching, "game/UI/Hud/IconManager.cpp"),
            Object(NonMatching, "game/UI/Hud/IconTarget.cpp"),
            Object(NonMatching, "game/UI/Hud/ImageCache.cpp"),
            Object(NonMatching, "game/UI/Hud/layout.cpp"),
            Object(NonMatching, "game/UI/Hud/LoadingScreen.cpp"),
            Object(NonMatching, "game/UI/Hud/objectives.cpp"),
            Object(NonMatching, "game/UI/Hud/OnScreenText.cpp"),
            Object(NonMatching, "game/UI/Hud/ScreenFader.cpp"),
            Object(NonMatching, "game/UI/Hud/TabbedScreen.cpp"),
            Object(NonMatching, "game/UI/Hud/TabFrame.cpp"),
            Object(NonMatching, "game/UI/Hud/UI_Manager.cpp"),
            Object(NonMatching, "game/UI/Hud/UIHudSurvivalTimer.cpp"),
            Object(NonMatching, "game/UI/Hud/UIParameters.cpp"),
            Object(NonMatching, "game/UI/Hud/VsdFrontEnd.cpp"),
            Object(NonMatching, "game/UI/Hud/widget.cpp"),
            Object(NonMatching, "game/UI/MoviePlayer/MobiClipHelper.cpp"),
            Object(NonMatching, "game/UI/MoviePlayer/MoviePlayerWii.cpp"),
            Object(NonMatching, "game/UI/UICore/MessageBox.cpp"),
            Object(NonMatching, "game/UI/UICore/UIControl.cpp"),
            Object(NonMatching, "game/UI/UICore/UIManagerOld.cpp"),
            Object(NonMatching, "game/UI/UICore/UIScreenText.cpp"),
            Object(NonMatching, "game/UI/UICore/Util.cpp"),
            Object(NonMatching, "game/UI/Camel/UIDataStore.cpp"),
            Object(NonMatching, "game/UI/Camel/UIEvent.cpp"),
            Object(NonMatching, "game/UI/Camel/UIManager.cpp"),
            Object(NonMatching, "game/UI/Camel/UINavigator.cpp"),
            Object(NonMatching, "game/UI/Camel/UIObject.cpp"),
            Object(NonMatching, "game/UI/Camel/UIRendering.cpp"),
            Object(NonMatching, "game/UI/Camel/UIResourceManagement.cpp"),
            Object(NonMatching, "game/UI/Camel/XAML/XAMLObjects.cpp"),
            Object(NonMatching, "game/UI/Camel/XAML/XAMLObjectsAnim.cpp"),
            Object(NonMatching, "game/UI/Camel/XAML/XAMLObjectsLayout.cpp"),
            Object(NonMatching, "game/UI/Camel/XAML/XAMLObjectsWindow.cpp"),
            Object(NonMatching, "game/UI/Camel/XAML/XAMLSerialisation.cpp"),
            Object(NonMatching, "libs/FBXml/FBXML.cpp"),
            Object(NonMatching, "game/UI/Screens/ArcadeCharacterScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/AudioOptionsScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/CrystalConsoleScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/DisplayOptionsScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/FMV_Viewer.cpp"),
            Object(NonMatching, "game/UI/Screens/JigsawPuzzleScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/JigsawSelectionScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/OptionsScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/PrimalPadScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/ProfileEditScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/ProfileScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/StartScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/TilePuzzleScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/TilePuzzleSelectScreen.cpp"),
            Object(NonMatching, "game/UI/Screens/VanityScreen.cpp"),
            Object(NonMatching, "game/misc/AiWorldDataLoader.cpp"),
            Object(NonMatching, "game/misc/AtomicTags.cpp"),
            Object(NonMatching, "game/misc/CollQueries.cpp"),
            Object(NonMatching, "game/misc/CombatCollisionLoader.cpp"),
            Object(NonMatching, "game/misc/CRC.cpp"),
            Object(NonMatching, "game/misc/CsvStreamingParser.cpp"),
            Object(NonMatching, "game/misc/PolyAreaHandler.cpp"),
            Object(NonMatching, "game/misc/PolygonAreaLoader.cpp"),
            Object(NonMatching, "game/misc/RWSHandler.cpp"),
            Object(NonMatching, "game/misc/ShadowTags.cpp"),
            Object(NonMatching, "game/misc/SkeletalHierarchy.cpp"),
            Object(NonMatching, "game/misc/StateTransitionLoader.cpp"),
            Object(NonMatching, "game/misc/StringHash.cpp"),
            Object(NonMatching, "game/misc/SurfaceTags.cpp"),
            Object(NonMatching, "game/misc/XmlParser.cpp"),
            Object(NonMatching, "game/PersistantData/ObjRefData.cpp"),
            Object(NonMatching, "game/PersistantData/PersistantData.cpp"),
            Object(NonMatching, "game/Build/BuildVersion.cpp"),
            Object(NonMatching, "game/AI/AiCellBlocker.cpp"),
            Object(NonMatching, "game/AI/AiPortalGenerator.cpp"),
            Object(NonMatching, "game/Objects/Triggers/AreaTriggers/CharacterCounterBox.cpp"),
            Object(NonMatching, "game/UI/Screens/CreditsScreen.cpp"),
            Object(NonMatching, "game/UI/EndSummaryScreen.cpp"),
            Object(NonMatching, "game/Objects/InteractiveObjects/Grabber.cpp"),
            Object(NonMatching, "game/Controllers/Gestures/KonamiCodeManager.cpp"),
            Object(NonMatching, "game/UI/LevelInfo.cpp"),
            Object(NonMatching, "game/PauseManager/PauseManager.cpp"),
            Object(NonMatching, "game/UI/Screens/PuzzleStructs.cpp"),
            Object(NonMatching, "game/UI/UIOctopusBehaviour.cpp"),
        ],
    ),
    TRKLib(
        "TRK_Hollywood_Revolution",
        [
            Object(Matching, "MetroTRK/targsupp.c"),
            Object(Matching, "MetroTRK/custconn/cc_gdev.c"),
            Object(Matching, "MetroTRK/custconn/MWCriticalSection_gc.c"),
            Object(Matching, "MetroTRK/custconn/CircleBuffer.c"),
            Object(Matching, "MetroTRK/flush_cache.c"),
            Object(Matching, "MetroTRK/main_TRK.c"),
            Object(Matching, "MetroTRK/mainloop.c"),
            Object(Matching, "MetroTRK/mem_TRK.c"),
            Object(Matching, "MetroTRK/dispatch.c"),
            Object(Matching, "MetroTRK/dolphin_trk.c"),
            Object(Matching, "MetroTRK/dolphin_trk_glue.c"),
            Object(Matching, "MetroTRK/notify.c"),
            Object(Matching, "MetroTRK/nubevent.c"),
            Object(Matching, "MetroTRK/nubinit.c"),
            Object(Matching, "MetroTRK/serpoll.c"),
            Object(Matching, "MetroTRK/string_TRK.c"),
            Object(Matching, "MetroTRK/support.c"),
            Object(Matching, "MetroTRK/targcont.c"),
            Object(Matching, "MetroTRK/mpc_7xx_603e.c"),
            Object(Matching, "MetroTRK/msg.c"),
            Object(Matching, "MetroTRK/msgbuf.c"),
            Object(Matching, "MetroTRK/msghndlr.c"),
            Object(Matching, "MetroTRK/mslsupp.c"),
            Object(NonMatching, "MetroTRK/targimpl.c"),
            Object(Matching, "MetroTRK/target_options.c"),
            Object(Matching, "MetroTRK/__exception.s"),
        ],
    ),
    MSLLib(
        "MSL_C.PPCEABI.bare.H",
        [
            Object(Matching, "MSL_C/MSL_Common/Src/alloc.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/errno.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/ansi_files.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Src/ansi_fp.c", extra_cflags=["-str reuse,pool,readonly"]),
            Object(Matching, "MSL_C/MSL_Common/Src/ctype.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/locale.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/arith.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/bsearch.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/buffer_io.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/char_io.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/direct_io.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/file_io.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/FILE_POS.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/mbstring.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/mem.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/mem_funcs.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/math_api.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/misc_io.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/printf.c", extra_cflags=["-str reuse,pool,readonly"]),
            Object(Matching, "MSL_C/MSL_Common/Src/qsort.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/rand.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/scanf.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/signal.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/string.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/float.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/strtold.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/wctype.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/strtoul.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/wmem.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/wprintf.c", extra_cflags=["-str reuse,pool,readonly"]),
            Object(Matching, "MSL_C/MSL_Common/Src/wstring.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/wchar_io.c"),
            Object(Matching, "MSL_C/PPC_EABI/SRC/sysenv.GCN.c"),
            Object(Matching, "MSL_C/PPC_EABI/SRC/uart_console_io_gcn.c"),
            Object(Matching, "MSL_C/PPC_EABI/SRC/abort_exit_ppc_eabi.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/secure_error.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Src/math_sun.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_acos.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_asin.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_exp.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_fmod.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log10.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/k_rem_pio2.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/k_tan.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/s_atan.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ceil.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/s_tan.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/w_acos.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/w_asin.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/w_atan2.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/w_exp.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/w_fmod.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log10.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/e_sqrt.c"),
            Object(Matching, "MSL_C/PPC_EABI/SRC/math_ppc.c"),
            Object(Matching, "MSL_C/MSL_Common_Embedded/Math/Double_precision/w_sqrt.c"),
            Object(Matching, "MSL_C/MSL_Common/Src/extras.c"),
        ],
    ),
    MSLLib(
        "MSL_C++.PPCEABI.bare.H",
        [
            Object(NonMatching, "MSL_C++/MSL_Common/Src/ios.cpp"),
            Object(NonMatching, "MSL_C++/MSL_Common/Src/iostream.cpp"),
            Object(NonMatching, "MSL_C++/MSL_Common/Src/locale.cpp"),
            Object(NonMatching, "MSL_C++/MSL_Common/Src/msl_thread.cpp"),
        ],
    ),
    RuntimeLib(
        "Runtime.PPCEABI.H",
        [
            Object(Matching, "Runtime.PPCEABI.H/__mem.c"),
            Object(Matching, "Runtime.PPCEABI.H/__va_arg.c"),
            Object(Matching, "Runtime.PPCEABI.H/global_destructor_chain.c"),
            Object(
                Matching,
                "Runtime.PPCEABI.H/NMWException.cp",
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Runtime.PPCEABI.H/ptmf.c"),
            Object(Matching, "Runtime.PPCEABI.H/runtime.c"),
            Object(Matching, "Runtime.PPCEABI.H/__init_cpp_exceptions.cpp"),
            Object(
                NonMatching,
                "Runtime.PPCEABI.H/Gecko_ExceptionPPC.cp",
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Runtime.PPCEABI.H/GCN_mem_alloc.c"),
        ],
    ),
    MiddlewareLib(
        "YanAI",
        [
            Object(NonMatching, "libs/YanAI/AICommon/AiMemory.cpp"),
            Object(NonMatching, "libs/YanAI/AICommon/AiSegment.cpp"),
            Object(NonMatching, "libs/YanAI/AIAgents/AIUnit.cpp"),
            Object(NonMatching, "libs/YanAI/AICommon/AIUtils.cpp"),
            Object(NonMatching, "libs/YanAI/NavMesh/AINavMesh.cpp"),
            Object(NonMatching, "libs/YanAI/NavMesh/AIWorldConverter.cpp"),
            Object(NonMatching, "libs/YanAI/Pathfinder/AIPath.cpp"),
            Object(NonMatching, "libs/YanAI/Pathfinder/AIPortalSearchNode.cpp"),
            Object(NonMatching, "libs/YanAI/AIEngine/AIEngine.cpp"),
            Object(NonMatching, "libs/YanAI/GeometryTests/AIGeometryTests.cpp"),
            Object(NonMatching, "libs/YanAI/GeometryTests/GTPolyCube.cpp"),
        ],
    ),
    RenderWareLib(
        "RtSlerp",
        [
            Object(Matching, "libs/Spirit/Graphics/tool/slerp/rtslerp.c"),
        ],
    ),
    RenderWareLib(
        "RtPitexd",
        [
            Object(NonMatching, "libs/Spirit/Graphics/tool/pitexd/rtpitexd.c"),
        ],
    ),
    RenderWareLib(
        "RtIntsec",
        [
            Object(NonMatching, "libs/Spirit/Graphics/tool/intsec/rtintsec.c"),
        ],
    ),
    RenderWareLib(
        "RpAdc",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/adc/rpadc.c"),
        ],
    ),
    RenderWareLib(
        "RpAnisot",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/anisot/rpanisot.c"),
        ],
    ),
    RenderWareLib(
        "RPCollis",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/collis/collbuild.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/collis/colldata.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/collis/collquery.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/collis/ctbuild.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/collis/ctdata.c"),
        ],
    ),
    RenderWareLib(
        "RPCrowd",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/crowd/gcn/crowdgcn.c"),
        ],
    ),
    RenderWareLib(
        "RpDMorph",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/dmorph/gcn/dmorphasm.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/dmorph/gcn/dmorphcommon.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/dmorph/dmphanim.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/dmorph/dmphgeom.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/dmorph/dmphintp.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/dmorph/rpdmorph.c"),
        ],
    ),
    RenderWareLib(
        "RpFSyst",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/fsyst/wii/rtfsgdvd.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/fsyst/rtfsmgr.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/fsyst/rtfsyst.c"),
        ],
    ),
    RenderWareLib(
        "RPId",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/id/rpid.c"),
        ],
    ),
    RenderWareLib(
        "RpLodatm",
        [
            Object(Matching, "libs/Spirit/Graphics/plugin/lodatm/rplodatm.c"),
        ],
    ),
    RenderWareLib(
        "RpMatFx",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/matfx/gcn/effectPipesGcn.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/matfx/multiTex.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/matfx/multiTexEffect.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/matfx/gcn/multiTexGcn.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/matfx/gcn/multiTexGcnData.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/matfx/gcn/multiTexGcnPipe.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/matfx/gcn/nbtGen.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/matfx/rpmatfx.c"),
        ],
    ),
    RenderWareLib(
        "RpHAnim",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/hanim/hanimopt.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/hanim/rphanim.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/hanim/stdkey.c"),
        ],
    ),
    RenderWareLib(
        "RpPvs",
        [
            Object(Matching, "libs/Spirit/Graphics/plugin/pvs/rppvs.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/pvs/rppvsaux.c", extra_cflags=["-O4,p", "-func_align 4"]),
        ],
    ),
    RenderWareLib(
        "RpRandom",
        [
            Object(Matching, "libs/Spirit/Graphics/plugin/random/mertwist.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/random/rprandom.c", extra_cflags=["-O4,p", "-func_align 4"]),
        ],
    ),
    RenderWareLib(
        "RpSpline",
        [
            Object(NonMatching, "libs/Spirit/Graphics/plugin/spline/rpspline.c"),
        ],
    ),
    RenderWareLib(
        "RpUserData",
        [
            Object(Matching, "libs/Spirit/Graphics/plugin/userdata/rpusrdat.c", extra_cflags=["-O4,p", "-func_align 4"]),
        ],
    ),
    RenderWareLib(
        "RpUVAnim",
        [
            Object(Matching, "libs/Spirit/Graphics/plugin/uvanim/linear.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/uvanim/param.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/uvanim/rpuvanim.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/uvanim/stdkey.c"),
        ],
    ),
    RenderWareLib(
        "RPworld",
        [
            Object(Matching, "libs/Spirit/Graphics/plugin/world/babinwor.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/baclump.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/world/bageomet.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/balight.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/bamateri.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/bamatlst.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/bamesh.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/bameshop.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/bapipew.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/basector.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/baworld.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/baworobj.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/climaxcommon.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/climaxplatform.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gclights.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcmorph.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/gcpipe.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/geomcond.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/geominst.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/ibuffer.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/instancegeom.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/instanceworld.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/itools.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/native.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/nodeGameCubeAtomicAllInOne.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/nodeGameCubeWorldSectorAllInOne.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/setup.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/vbuffer.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/vtools.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/vtxdesc.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/vtxfmt.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/wrldpipe.c", extra_cflags=["-O4,p", "-func_align 4"]),
        ],
    ),
    RenderWareLib(
        "rtanim",
        [
            Object(Matching, "libs/Spirit/Graphics/tool/anim/rtanim.c"),
        ],
    ),
    RenderWareLib(
        "RwCore",
        [
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/babbox.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/babinary.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/babincam.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/babinfrm.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/babintex.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/RwCore/bacamera.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/RwCore/bacamval.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/bacolor.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/badevice.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/baerr.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(NonMatching, "libs/Spirit/Graphics/src/RwCore/baframe.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/baim3d.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(NonMatching, "libs/Spirit/Graphics/src/RwCore/baimage.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/baimras.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/balist.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/RwCore/plcore/bamatrix.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/bamemory.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/bapipe.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/baraster.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/baresamp.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/baresour.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/bastream.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/basync.c", extra_cflags=["-inline noauto"]),  # retail inlines no call (docs/toolchain.md)
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/batextur.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/batkbin.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/batkreg.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/batypehf.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/bavector.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(NonMatching, "libs/Spirit/Graphics/src/driver/wii/dl2drend.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/driver/wii/dlconvrt.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/driver/wii/dlddstex.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/driver/wii/dldevice.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/driver/wii/dlraster.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/driver/wii/dlrendst.c"),
            Object(Matching, "libs/Spirit/Graphics/src/driver/wii/dlsprite.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/driver/wii/dltexdic.c"),
            Object(Matching, "libs/Spirit/Graphics/src/driver/wii/dltextur.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/driver/wii/dltoken.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/wii/im3dpipe.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/wii/nodeDolphinSubmitNoLight.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/os/wii/osintf.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/p2altmdl.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/p2core.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(NonMatching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/p2define.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/p2dep.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/p2heap.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(NonMatching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/p2renderstate.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/pipe/p2/p2resort.c"),
            Object(NonMatching, "libs/Spirit/Graphics/src/driver/common/palquant.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/resmem.c"),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/rwgrp.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/src/RwCore/plcore/rwstring.c"),
        ],
    ),
    RenderWareLib(
        "RpSkin2",
        [
            Object(Matching, "libs/Spirit/Graphics/plugin/skin2/bsplit.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/skin2/gcn/instance/instanceskin.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/skin2/gcn/rescache.c"),
            Object(NonMatching, "libs/Spirit/Graphics/plugin/skin2/rpskin.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/skin2/gcn/skingcn.c", extra_cflags=["-O4,p", "-func_align 4"]),
            Object(Matching, "libs/Spirit/Graphics/plugin/skin2/gcn/skingcnasm.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/skin2/gcn/skingcng.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/skin2/gcn/skinmatrixblend.c"),
            Object(Matching, "libs/Spirit/Graphics/plugin/skin2/gcn/skinstream.c"),
        ],
    ),
    RenderWareLib(
        "RtQuat",
        [
            Object(Matching, "libs/Spirit/Graphics/tool/quat/rtquat.c"),
        ],
    ),
    RenderWareLib(
        "rtdict",
        [
            Object(Matching, "libs/Spirit/Graphics/tool/dict/rtdict.c"),
        ],
    ),
    RenderWareLib(
        "RtSkinSplit",
        [
            Object(Matching, "libs/Spirit/Graphics/tool/sknsplit/rtskinsp.c"),
            Object(NonMatching, "libs/Spirit/Graphics/tool/sknsplit/skinsplit.c"),
        ],
    ),
    HBMLib(
        "homebuttonLib",
        [
            Object(Matching, "revolution/hbm/HBMFrameController.cpp"),
            Object(Matching, "revolution/hbm/HBMAnmController.cpp"),
            Object(Matching, "revolution/hbm/HBMGUIManager.cpp"),
            Object(Matching, "revolution/hbm/HBMController.cpp"),
            Object(Matching, "revolution/hbm/HBMRemoteSpk.cpp"),
            Object(Matching, "revolution/hbm/HBMAxSound.cpp"),
            Object(Matching, "revolution/hbm/HBMCommon.cpp"),
            Object(Matching, "revolution/hbm/HBMBase.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_animation.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_arcResourceAccessor.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_bounding.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_common.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_drawInfo.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_group.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_layout.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_material.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_pane.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_picture.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_resourceAccessor.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_textBox.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/lyt/lyt_window.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/math/math_triangular.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_binaryFileFormat.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_CharStrmReader.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_CharWriter.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_Font.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_LinkList.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_list.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_ResFont.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_ResFontBase.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_TagProcessorBase.cpp"),
            Object(Matching, "revolution/hbm/nw4hbm/ut/ut_TextWriterBase.cpp"),
            Object(Matching, "revolution/hbm/sound/mix.cpp"),
            Object(Matching, "revolution/hbm/sound/syn.cpp"),
            Object(Matching, "revolution/hbm/sound/synctrl.cpp"),
            Object(Matching, "revolution/hbm/sound/synenv.cpp"),
            Object(Matching, "revolution/hbm/sound/synmix.cpp"),
            Object(Matching, "revolution/hbm/sound/synpitch.cpp"),
            Object(Matching, "revolution/hbm/sound/synsample.cpp"),
            Object(Matching, "revolution/hbm/sound/synvoice.cpp"),
            Object(Matching, "revolution/hbm/sound/seq.cpp"),
        ],
    ),
    RVLSDKLib(
        "wpad",
        [
            Object(Matching, "revolution/wpad/WPAD.c", extra_cflags=["-lang c99"]),
            Object(Matching, "revolution/wpad/WPADHIDParser.c", extra_cflags=["-lang c99", "-fp_contract off"]),
            Object(Matching, "revolution/wpad/WPADEncrypt.c"),
            Object(Matching, "revolution/wpad/WPADMem.c"),
            Object(NonMatching, "revolution/wpad/lint.c"),
            Object(Matching, "revolution/wpad/WUD.c"),
            Object(Matching, "revolution/wpad/WUDHidHost.c"),
        ],
    ),
    ZlibLib(
        "Zlib",
        [
            Object(Matching, "libs/ZLib/src/adler32.c"),
            Object(NonMatching, "libs/ZLib/src/compress.c"),
            Object(Matching, "libs/ZLib/src/crc32.c"),
            Object(NonMatching, "libs/ZLib/src/deflate.c"),
            Object(NonMatching, "libs/ZLib/src/infback.c"),
            Object(Matching, "libs/ZLib/src/inffast.c"),
            Object(Matching, "libs/ZLib/src/inflate.c"),
            Object(Matching, "libs/ZLib/src/inftrees.c"),
            Object(NonMatching, "libs/ZLib/src/trees.c"),
            Object(Matching, "libs/ZLib/src/zutil.c"),
        ],
    ),
    RVLSDKLib(
        "exi",
        [
            Object(Matching, "revolution/exi/EXIBios.c", extra_cflags=["-schedule off"]),
            Object(Matching, "revolution/exi/EXIUart.c"),
            Object(Matching, "revolution/exi/EXICommon.c"),
        ],
    ),
    RVLSDKLib(
        "si",
        [
            Object(Matching, "revolution/si/SIBios.c"),
            Object(Matching, "revolution/si/SISamplingRate.c"),
        ],
    ),
    RVLSDKLib(
        "base",
        [
            Object(Matching, "revolution/base/PPCArch.c"),
        ],
    ),
    RVLSDKLib(
        "os",
        [
            Object(Matching, "revolution/os/OS.c"),
            Object(Matching, "revolution/os/OSAlarm.c"),
            Object(Matching, "revolution/os/OSAlloc.c"),
            Object(Matching, "revolution/os/OSArena.c"),
            Object(Matching, "revolution/os/OSAudioSystem.c"),
            Object(Matching, "revolution/os/OSCache.c"),
            Object(Matching, "revolution/os/OSContext.c"),
            Object(Matching, "revolution/os/OSError.c"),
            Object(NonMatching, "revolution/os/OSExec.c"),
            Object(Matching, "revolution/os/OSFatal.c", extra_cflags=["-fp_contract off"]),
            Object(Matching, "revolution/os/OSFont.c"),
            Object(Matching, "revolution/os/OSInterrupt.c"),
            Object(Matching, "revolution/os/OSLink.c"),
            Object(Matching, "revolution/os/OSMessage.c"),
            Object(Matching, "revolution/os/OSMemory.c"),
            Object(Matching, "revolution/os/OSMutex.c"),
            Object(Matching, "revolution/os/OSReboot.c"),
            Object(Matching, "revolution/os/OSReset.c"),
            Object(Matching, "revolution/os/OSRtc.c"),
            Object(Matching, "revolution/os/OSSemaphore.c"),
            Object(Matching, "revolution/os/OSSync.c"),
            Object(Matching, "revolution/os/OSThread.c"),
            Object(Matching, "revolution/os/OSTime.c"),
            Object(Matching, "revolution/os/OSUtf.c"),
            Object(Matching, "revolution/os/OSIpc.c"),
            Object(Matching, "revolution/os/OSStateTM.c"),
            Object(Matching, "revolution/os/__start.c"),
            Object(NonMatching, "revolution/os/OSPlayRecord.c"),
            Object(NonMatching, "revolution/os/OSStateFlags.c"),
            # OSNet.c: -inline noauto is the only setting found that matches it; a lever while it is the only evidence
            # (SHSM ruling of 2026-11-16), so the unit stays NonMatching.
            Object(NonMatching, "revolution/os/OSNet.c", extra_cflags=["-inline noauto"]),
            Object(Matching, "revolution/os/OSNandbootInfo.c"),
            Object(Matching, "revolution/os/OSPlayTime.c"),
            Object(Matching, "revolution/os/OSCrc.c"),
            Object(Matching, "revolution/os/OSLaunch.c"),
            Object(Matching, "revolution/os/__ppc_eabi_init.c"),
        ],
    ),
    RVLSDKLib(
        "mtx",
        [
            Object(NonMatching, "revolution/mtx/mtx.c"),
            Object(Matching, "revolution/mtx/mtxvec.c"),
            Object(NonMatching, "revolution/mtx/mtx44.c"),
        ],
    ),
    RVLSDKLib(
        "dvd",
        [
            Object(Matching, "revolution/dvd/dvdfs.c"),
            Object(Matching, "revolution/dvd/dvd.c"),
            Object(Matching, "revolution/dvd/dvdqueue.c"),
            Object(Matching, "revolution/dvd/dvderror.c"),
            Object(Matching, "revolution/dvd/dvdidutils.c"),
            Object(Matching, "revolution/dvd/dvdFatal.c"),
            Object(Matching, "revolution/dvd/dvdDeviceError.c"),
            Object(Matching, "revolution/dvd/dvd_broadway.c"),
        ],
    ),
    RVLSDKLib(
        "vi",
        [
            Object(Matching, "revolution/vi/vi.c"),
            Object(Matching, "revolution/vi/i2c.c"),
            Object(Matching, "revolution/vi/vi3in1.c"),
        ],
    ),
    RVLSDKLib(
        "sp",
        [
            Object(Matching, "revolution/sp/sp.c"),
        ],
    ),
    RVLSDKLib(
        "pad",
        [
            Object(Matching, "revolution/pad/Pad.c"),
        ],
    ),
    RVLSDKLib(
        "ai",
        [
            Object(Matching, "revolution/ai/ai.c"),
        ],
    ),
    RVLSDKLib(
        "ax",
        [
            Object(Matching, "revolution/ax/AX.c"),
            Object(Matching, "revolution/ax/AXAlloc.c"),
            Object(Matching, "revolution/ax/AXAux.c"),
            Object(Matching, "revolution/ax/AXCL.c"),
            Object(Matching, "revolution/ax/AXOut.c"),
            Object(Matching, "revolution/ax/AXSPB.c"),
            Object(Matching, "revolution/ax/AXVPB.c", extra_cflags=["-fp_contract off"]),
            Object(Matching, "revolution/ax/AXComp.c"),
            Object(Matching, "revolution/ax/DSPCode.c"),
            Object(Matching, "revolution/ax/AXProf.c"),
        ],
    ),
    RVLSDKLib(
        "axfx",
        [
            Object(Matching, "revolution/axfx/AXFXReverbHi.c"),
            Object(Matching, "revolution/axfx/AXFXReverbHiDpl2.c"),
            Object(Matching, "revolution/axfx/AXFXReverbHiExp.c", extra_cflags=["-fp_contract off"]),
            Object(Matching, "revolution/axfx/AXFXReverbHiExpDpl2.c", extra_cflags=["-fp_contract off"]),
            Object(Matching, "revolution/axfx/AXFXReverbStd.c"),
            Object(Matching, "revolution/axfx/AXFXReverbStdExp.c", extra_cflags=["-fp_contract off"]),
            Object(Matching, "revolution/axfx/AXFXHooks.c"),
        ],
    ),
    RVLSDKLib(
        "dsp",
        [
            Object(Matching, "revolution/dsp/dsp.c"),
            Object(Matching, "revolution/dsp/dsp_debug.c"),
            Object(Matching, "revolution/dsp/dsp_task.c"),
        ],
    ),
    RVLSDKLib(
        "gx",
        [
            Object(Matching, "revolution/gx/GXInit.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXFifo.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXAttr.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXMisc.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXGeometry.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXFrameBuf.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXLight.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXTexture.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXBump.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXTev.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXPixel.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXDisplayList.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXTransform.c", extra_cflags=cflags_gx),
            Object(Matching, "revolution/gx/GXPerf.c", extra_cflags=cflags_gx),
        ],
    ),
    RVLSDKLib(
        "mem",
        [
            Object(Matching, "revolution/mem/mem_heapCommon.c"),
            Object(Matching, "revolution/mem/mem_expHeap.c"),
            Object(Matching, "revolution/mem/mem_allocator.c"),
            Object(Matching, "revolution/mem/mem_list.c"),
        ],
    ),
    RVLSDKLib(
        "euart",
        [
            Object(Matching, "revolution/euart/euart.c"),
        ],
    ),
    RVLSDKLib(
        "fs",
        [
            Object(Matching, "revolution/fs/fs.c"),
        ],
    ),
    RVLSDKLib(
        "ipc",
        [
            Object(Matching, "revolution/ipc/ipcMain.c"),
            Object(Matching, "revolution/ipc/ipcclt.c"),
            Object(Matching, "revolution/ipc/memory.c"),
            Object(Matching, "revolution/ipc/ipcProfile.c"),
        ],
    ),
    RVLSDKLib(
        "nand",
        [
            Object(Matching, "revolution/nand/nand.c", mw_version="Wii/1.1"),
            Object(Matching, "revolution/nand/NANDOpenClose.c", mw_version="Wii/1.1"),
            Object(Matching, "revolution/nand/NANDCore.c", mw_version="Wii/1.1"),
            Object(Matching, "revolution/nand/NANDCheck.c", mw_version="Wii/1.1"),
            Object(Matching, "revolution/nand/NANDLogging.c", mw_version="Wii/1.1"),
            Object(Matching, "revolution/nand/NANDErrorMessage.c", mw_version="Wii/1.1"),
        ],
    ),
    RVLSDKLib(
        "sc",
        [
            Object(Matching, "revolution/sc/scsystem.c"),
            Object(Matching, "revolution/sc/scapi.c"),
            Object(Matching, "revolution/sc/scapi_prdinfo.c"),
        ],
    ),
    RVLSDKLib(
        "wenc",
        [
            # wenc.c: exact only under GC/3.0a5.2 (Wii/1.0 and the other Wii/ versions: 53 differing rows, GC/3.0a5: 49);
            # the map gives WENCGetEncodeData 4-byte alignment, as the GC compilers emit.
            Object(Matching, "revolution/wenc/wenc.c", mw_version="GC/3.0a5.2"),
        ],
    ),
    RVLSDKLib(
        "esp",
        [
            Object(Matching, "revolution/esp/esp.c"),
        ],
    ),
    RVLSDKLib(
        "arc",
        [
            Object(Matching, "revolution/arc/arc.c"),
        ],
    ),
    BTELib(
        "bte",
        [
            Object(Matching, "revolution/bte/gki_buffer.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/gki_time.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/gki_ppc.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/hcisu_h2.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/uusb_ppc.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/bta_dm_cfg.c"),
            Object(Matching, "revolution/bte/bta_hh_cfg.c"),
            Object(Matching, "revolution/bte/bta_sys_cfg.c"),
            Object(Matching, "revolution/bte/bte_hcisu.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/bte_init.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/bte_logmsg.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/bte_main.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/btu_task1.c", mw_version="Wii/1.0"),
            Object(Matching, "revolution/bte/bd.c"),
            Object(Matching, "revolution/bte/bta_sys_conn.c"),
            Object(Matching, "revolution/bte/bta_sys_main.c"),
            Object(Matching, "revolution/bte/ptim.c"),
            Object(Matching, "revolution/bte/utl.c"),
            Object(Matching, "revolution/bte/bta_dm_act.c"),
            Object(Matching, "revolution/bte/bta_dm_api.c"),
            Object(Matching, "revolution/bte/bta_dm_main.c"),
            Object(Matching, "revolution/bte/bta_dm_pm.c"),
            Object(Matching, "revolution/bte/bta_hh_act.c"),
            Object(Matching, "revolution/bte/bta_hh_api.c"),
            Object(Matching, "revolution/bte/bta_hh_main.c"),
            Object(Matching, "revolution/bte/bta_hh_utils.c"),
            Object(Matching, "revolution/bte/btm_acl.c"),
            Object(Matching, "revolution/bte/btm_dev.c"),
            Object(Matching, "revolution/bte/btm_devctl.c"),
            Object(Matching, "revolution/bte/btm_discovery.c"),
            Object(Matching, "revolution/bte/btm_inq.c"),
            Object(Matching, "revolution/bte/btm_main.c"),
            Object(Matching, "revolution/bte/btm_pm.c"),
            Object(Matching, "revolution/bte/btm_sco.c"),
            Object(Matching, "revolution/bte/btm_sec.c"),
            Object(Matching, "revolution/bte/btu_hcif.c"),
            Object(Matching, "revolution/bte/btu_init.c"),
            Object(Matching, "revolution/bte/wbt_ext.c"),
            Object(Matching, "revolution/bte/gap_api.c"),
            Object(Matching, "revolution/bte/gap_conn.c"),
            Object(Matching, "revolution/bte/gap_utils.c"),
            Object(Matching, "revolution/bte/hcicmds.c"),
            Object(Matching, "revolution/bte/hidd_api.c"),
            Object(Matching, "revolution/bte/hidd_conn.c"),
            Object(Matching, "revolution/bte/hidd_mgmt.c"),
            Object(Matching, "revolution/bte/hidd_pm.c"),
            Object(Matching, "revolution/bte/hidh_api.c"),
            Object(Matching, "revolution/bte/hidh_conn.c"),
            Object(Matching, "revolution/bte/l2c_api.c"),
            Object(Matching, "revolution/bte/l2c_csm.c"),
            Object(Matching, "revolution/bte/l2c_link.c"),
            Object(Matching, "revolution/bte/l2c_main.c"),
            Object(Matching, "revolution/bte/l2c_utils.c"),
            Object(Matching, "revolution/bte/port_api.c"),
            Object(Matching, "revolution/bte/port_rfc.c"),
            Object(Matching, "revolution/bte/port_utils.c"),
            Object(Matching, "revolution/bte/rfc_l2cap_if.c"),
            Object(Matching, "revolution/bte/rfc_mx_fsm.c"),
            Object(Matching, "revolution/bte/rfc_port_fsm.c"),
            Object(Matching, "revolution/bte/rfc_port_if.c"),
            Object(Matching, "revolution/bte/rfc_ts_frames.c"),
            Object(Matching, "revolution/bte/rfc_utils.c"),
            Object(Matching, "revolution/bte/sdp_api.c"),
            Object(Matching, "revolution/bte/sdp_db.c"),
            Object(Matching, "revolution/bte/sdp_discovery.c"),
            Object(Matching, "revolution/bte/sdp_main.c"),
            Object(Matching, "revolution/bte/sdp_server.c"),
            Object(Matching, "revolution/bte/sdp_utils.c"),
        ],
    ),
    RVLSDKLib(
        "tpl",
        [
            Object(Matching, "revolution/tpl/TPL.c"),
        ],
    ),
    RVLSDKLib(
        "kpad",
        [
            Object(NonMatching, "revolution/kpad/KPAD.c", extra_cflags=["-fp_contract off"]),
            Object(NonMatching, "revolution/kpad/KMPLS.c", extra_cflags=["-fp_contract off"]),
            Object(NonMatching, "revolution/kpad/KZMplsTestSub.c", extra_cflags=["-fp_contract off"]),
        ],
    ),
    RVLSDKLib(
        "mix",
        [
            Object(Matching, "revolution/mix/mix.c"),
            Object(Matching, "revolution/mix/remote.c"),
        ],
    ),
    BulletLib(
        "libbulletcollision",
        [
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btActivatingCollisionAlgorithm.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/BroadphaseCollision/btAxisSweep3.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btBoxBoxCollisionAlgorithm.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btBoxBoxDetector.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btBoxShape.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionShapes/btBvhTriangleMeshShape.cpp"),  # parked: local-class unique-ID names (needs the real MSL headers)
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btCapsuleShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/BroadphaseCollision/btCollisionAlgorithm.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btCollisionDispatcher.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btCollisionObject.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btCollisionShape.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionDispatch/btCollisionWorld.cpp"),  # parked: local-class unique-ID names (needs the real MSL headers)
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btCompoundCollisionAlgorithm.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btCompoundShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btConcaveShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btConeShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btContinuousConvexCollision.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btConvexCast.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionDispatch/btConvexConcaveCollisionAlgorithm.cpp"),  # parked: local-class unique-ID names (needs the real MSL headers)
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btConvexConvexAlgorithm.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btConvexHullShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btConvexInternalShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btConvexPlaneCollisionAlgorithm.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionShapes/btConvexPointCloudShape.cpp"),  # empty: every function UNUSED in the map, no .text; no source
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btConvexShape.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionShapes/btConvexTriangleMeshShape.cpp"),  # empty: every function UNUSED in the map, no .text; no source
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btCylinderShape.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/BroadphaseCollision/btDbvt.cpp"),  # parked: optimizeIncremental CSE wall (n->parent reuse)
            Object(Matching, "libs/bullet/src/BulletCollision/BroadphaseCollision/btDbvtBroadphase.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btDefaultCollisionConfiguration.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/BroadphaseCollision/btDispatcher.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btEmptyCollisionAlgorithm.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btGhostObject.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/Gimpact/btGImpactBvh.cpp"),  # empty: every function UNUSED in the map, no .text; no source
            Object(Matching, "libs/bullet/src/BulletCollision/Gimpact/btGImpactCollisionAlgorithm.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/Gimpact/btGImpactQuantizedBvh.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/Gimpact/btGImpactShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btGjkConvexCast.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btGjkEpa2.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btGjkEpaPenetrationDepthSolver.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btGjkPairDetector.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btInternalEdgeUtility.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btManifoldResult.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionShapes/btMultiSphereShape.cpp"),  # empty: every function UNUSED in the map, no .text; no source
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionShapes/btOptimizedBvh.cpp"),  # parked: local-class unique-ID names (needs the real MSL headers)
            Object(NonMatching, "libs/bullet/src/BulletCollision/BroadphaseCollision/btOverlappingPairCache.cpp"),  # parked: local-class unique-ID names (needs the real MSL headers)
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btPersistentManifold.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btPolyhedralConvexShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/BroadphaseCollision/btQuantizedBvh.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btRaycastCallback.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionDispatch/btSimulationIslandManager.cpp"),  # parked: quickSortInternal register wall
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btSphereShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btSphereSphereCollisionAlgorithm.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btSphereTriangleCollisionAlgorithm.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btStaticPlaneShape.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionShapes/btStridingMeshInterface.cpp"),  # parked: local-class unique-ID names (needs the real MSL headers)
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btSubSimplexConvexCast.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btTetrahedronShape.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btTriangleCallback.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionShapes/btTriangleIndexVertexArray.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletCollision/CollisionShapes/btTriangleMeshShape.cpp"),  # parked: local-class unique-ID names (needs the real MSL headers)
            Object(Matching, "libs/bullet/src/BulletCollision/Gimpact/btTriangleShapeEx.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/btUnionFind.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/NarrowPhaseCollision/btVoronoiSimplexSolver.cpp"),
            Object(Matching, "libs/bullet/src/BulletCollision/CollisionDispatch/SphereTriangleDetector.cpp"),
        ],
    ),
    BulletLib(
        "libbulletdynamics",
        [
            Object(Matching, "libs/bullet/src/BulletDynamics/ConstraintSolver/btConeTwistConstraint.cpp"),
            Object(Matching, "libs/bullet/src/BulletDynamics/ConstraintSolver/btContactConstraint.cpp"),
            Object(Matching, "libs/bullet/src/BulletDynamics/Dynamics/btContinuousDynamicsWorld.cpp"),
            Object(NonMatching, "libs/bullet/src/BulletDynamics/Dynamics/btDiscreteDynamicsWorld.cpp"),  # parked: quickSortInternal register wall; local-class unique-ID names
            Object(Matching, "libs/bullet/src/BulletDynamics/ConstraintSolver/btGeneric6DofConstraint.cpp"),
            Object(Matching, "libs/bullet/src/BulletDynamics/Dynamics/btRigidBody.cpp"),
            Object(Matching, "libs/bullet/src/BulletDynamics/ConstraintSolver/btSequentialImpulseConstraintSolver.cpp"),
        ],
    ),
    BulletLib(
        "libbulletmath",
        [
            Object(Matching, "libs/bullet/src/LinearMath/btAlignedAllocator.cpp"),
        ],
    ),
    BulletLib(
        "libBulletBinConverter",
        [
            Object(Matching, "libs/bullet/Extras/BulletBinaryConverter/BinaryConverter.cpp"),
        ],
    ),
    FMODLib(
        "fmodex",
        [
            Object(Matching, "libs/FMOD/src/fmod.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_async.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_channel_emulated.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_channel_real.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_channel_realmanual3d.cpp"),
            Object(NonMatching, "libs/FMOD/src/fmod_channel_software.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_channel_stream.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_channelgroup.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_channelgroupi.cpp"),
            Object(NonMatching, "libs/FMOD/src/fmod_channeli.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_channelpool.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_globals.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_listener.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_metadata.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_music.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_plugin.cpp"),
            Object(NonMatching, "libs/FMOD/src/fmod_pluginfactory.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_reverb.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_reverbi.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_sample_software.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_sound_sample.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_sound_stream.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_soundgroupi.cpp"),
            Object(NonMatching, "libs/FMOD/src/fmod_soundi.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_speakerlevels_pool.cpp"),
            Object(NonMatching, "libs/FMOD/src/fmod_systemi.cpp"),
            Object(NonMatching, "libs/FMOD/wii/src/fmod_channel_revolution.cpp"),
            Object(NonMatching, "libs/FMOD/wii/src/fmod_codec_dsp.cpp"),
            Object(NonMatching, "libs/FMOD/wii/src/fmod_dsp_connection_wii.cpp"),
            Object(NonMatching, "libs/FMOD/wii/src/fmod_dsp_convert_wii.cpp"),
            Object(Matching, "libs/FMOD/wii/src/fmod_os_misc.cpp"),
            Object(Matching, "libs/FMOD/wii/src/fmod_os_output.cpp"),
            Object(Matching, "libs/FMOD/wii/src/fmod_output_revolution.cpp"),
            Object(Matching, "libs/FMOD/wii/src/fmod_sample_revolution.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_codec.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_codecpool.cpp"),
            Object(NonMatching, "libs/FMOD/src/fmod_dsp_connectioni.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_connectionpool.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_convert.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_filter.cpp"),
            Object(NonMatching, "libs/FMOD/src/fmod_dsp_resampler.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_resampler_linear.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_resampler_multiinput.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_resampler_nointerp.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_soundcard.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp_wavetable.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dspi.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_codec.cpp"),
            Object(NonMatching, "libs/FMOD/src/fmod_codec_fsb.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_codec_raw.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_codec_user.cpp"),
            Object(NonMatching, "libs/FMOD/src/fmod_codec_xm.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_output_emulated.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_output_polled.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_output_software.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_file.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_file_disk.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_file_memory.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_file_null.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_file_user.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_memory.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_string.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_stringw.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_thread.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_time.cpp"),
            Object(Matching, "libs/FMOD/lib/dlmalloc/dlmalloc.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_channel.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_dsp.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_output.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_sound.cpp"),
            Object(Matching, "libs/FMOD/src/fmod_system.cpp"),
        ],
    ),
    FMODLib(
        "fmod_event",
        [
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_buckethash.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_compositionconditions.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_compositioncore.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_compositionentities.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_event.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_eventcategoryi.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_eventenvelope.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_eventgroupi.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_eventi.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_eventimpl_complex.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_eventimpl_simple.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_eventinstancepool.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_eventlayer.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_eventparameteri.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_eventprojecti.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_eventreverb.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_eventsound.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_eventsystemi.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_eventuserproperty.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_musicengine.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_musicsystemi.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_segmentplayer.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_simplemempool.cpp"),
            Object(NonMatching, "libs/FMOD/tools/fmod_event/src/fmod_soundbank.cpp"),
            Object(Matching, "libs/FMOD/tools/fmod_event/src/fmod_sounddef.cpp"),
        ],
    ),
    MiddlewareLib(
        "libMobiclip",
        [
            Object(NonMatching, "libMobiclip/Bignum.cpp"),
            Object(NonMatching, "libMobiclip/CodecFast.cpp"),
            Object(NonMatching, "libMobiclip/Digits.cpp"),
            Object(NonMatching, "libMobiclip/ImaAdpcm.cpp"),
            Object(NonMatching, "libMobiclip/MoApi.cpp"),
            Object(NonMatching, "libMobiclip/MoDeblockWii.cpp"),
            Object(NonMatching, "libMobiclip/MoSdk.cpp"),
            Object(NonMatching, "libMobiclip/MoSdkAdpcmDecoder.cpp"),
            Object(NonMatching, "libMobiclip/MoSdkAudioDecoder.cpp"),
            Object(NonMatching, "libMobiclip/MoSdkDemux.cpp"),
            Object(NonMatching, "libMobiclip/MoSdkFastAudioDecoder.cpp"),
            Object(NonMatching, "libMobiclip/MoSdkHeaders.cpp"),
            Object(NonMatching, "libMobiclip/MoSdkInput.cpp"),
            Object(NonMatching, "libMobiclip/MoSdkMem.cpp"),
            Object(NonMatching, "libMobiclip/MoSdkProcessImage.cpp"),
            Object(NonMatching, "libMobiclip/MoSdkVideoDecoder.cpp"),
            Object(NonMatching, "libMobiclip/VX2_BitStream.cpp"),
            Object(NonMatching, "libMobiclip/VX2_Cpu.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock16x16.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock16x2.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock16x4.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock16x8.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock2x16.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock2x2.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock2x4.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock2x8.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock4x16.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock4x2.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock4x4.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock4x8.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock8x16.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock8x2.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock8x4.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeBlock8x8.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecodeIntra.cpp"),
            Object(NonMatching, "libMobiclip/VX2_Decoder.cpp"),
            Object(NonMatching, "libMobiclip/VX2_DecoderMeFct.cpp"),
            Object(NonMatching, "libMobiclip/VX2_InvMc.cpp"),
            Object(NonMatching, "libMobiclip/VX2_InverseQuantization.cpp"),
            Object(NonMatching, "libMobiclip/VX2_MotionCompensation.cpp"),
            Object(NonMatching, "libMobiclip/VX2_Pred.cpp"),
        ],
    ),
    RVLSDKLib(
        "NdevExi2A",
        [
            # NdevExi2A: GC/3.0a5 with the SDK flags (the map gives every function 4-byte alignment; every Wii/ version
            # differs, GC/3.0a5 is exact). SHSM's build of the library was -O0 -inline off.
            Object(Matching, "revolution/NdevExi2AD/DebuggerDriver.c", mw_version="GC/3.0a5"),
            Object(Matching, "revolution/NdevExi2AD/exi2.c", mw_version="GC/3.0a5"),
        ],
    ),
    RVLSDKLib(
        "usb",
        [
            Object(Matching, "revolution/usb/usb.c"),
        ],
    ),
]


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


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
    ProgressCategory("renderware", "RenderWare Graphics"),
    ProgressCategory("fmod", "FMOD Ex"),
    ProgressCategory("middleware", "Other middleware (Bullet, YanAI, zlib, Mobiclip)"),
]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
