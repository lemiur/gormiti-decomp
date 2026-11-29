# Toolchain

The pinned toolchain, the per-library compiler hypotheses and what the debug information says. Everything below
marked provisional is a hypothesis carried over from the SHSM project (Silent Hill: Shattered Memories, Wii,
same Climax engine family, same FMOD Ex and RenderWare builds) until a unit of that library matches here.

## Pinned tools

**Getting them.** A fresh clone gets every tool below and the compilers with one command, after the C tools are
built (`tools\bootstrap.cmd` runs the three steps: `tools\build_c.cmd`, then
`build\tools\doctor.exe --fix toolchain orig`, then `build\tools\configure.exe`):
`build/tools/doctor.exe --fix toolchain` downloads what `tools/bin/` and `tools/compilers/` lack from the URLs below
and checks each download against its pin before anything is written (an executable's sha256, a zip's sha256, and
for the compilers zip the sha256 of every pinned file in it); a file that is already there with its pinned hash is
kept, one with another hash is refused ("move it away first"), never replaced. It is idempotent: a second run
downloads nothing. `build/tools/doctor.exe --fix orig` then checks the game files against the sha1 table of
`orig/INVENTORY.md` (they are never downloaded: copy them in from the source archive) and derives the gate target
`orig/GORMITI/sys/main.dol` from `GormitiFinal.elf` with `dtk elf2dol`, checked against `config/GORMITI/build.sha1`.
`SHSM_DOWNLOAD_TOOL_MIRROR` (a folder holding the assets at their URL paths, or an `http://host:port` server)
replaces the network for a rehearsal or an offline machine (`tools/c/tools/download_tool/DEVIATIONS.md`).

**Toolchain** (pinned; binaries are gitignored, versions recorded here):
The pins below are the table `build/tools/doctor.exe` checks (`tools/c/tools/doctor/doctor_checks.c`).
- decomp-toolkit v1.8.4: `tools/bin/dtk.exe`, from
  https://github.com/encounter/decomp-toolkit/releases/download/v1.8.4/dtk-windows-x86_64.exe
  (sha256 `6a693e95aa4d30acccc673343302a4abdfa3146bd0fb15cb1a2bce924cbc782a`).
- objdiff-cli v3.8.2: `tools/bin/objdiff-cli.exe`, from
  https://github.com/encounter/objdiff/releases/download/v3.8.2/objdiff-cli-windows-x86_64.exe
  (sha256 `36d229ac6ce74a26b47f42cf86ea8e808d8cd834a54aa62d7ed3f47b765d971b`).
- ninja v1.13.2: `tools/bin/ninja.exe`, from
  https://github.com/ninja-build/ninja/releases/download/v1.13.2/ninja-win.zip
  (sha256 `07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65`).
- gc-wii-binutils 2.42-2: `tools/bin/binutils/` (`powerpc-eabi-*`; the assembler step, and `readelf` for the
  importer), from the release asset 2.42-2 `windows-x86_64.zip`,
  https://github.com/encounter/gc-wii-binutils/releases/download/2.42-2/windows-x86_64.zip
  (sha256 `bd95bd57607efb45c437e97b77ec199073e242869027eb72196b0720611bb1c1`).
  The build uses the copies in `tools/bin/` (`configure.py` pins them). Tools that run binutils outside the build
  (`permute`, `doctor`'s optional binutils check) look in `build/binutils`, the path the pin table names:
  `build/tools/doctor.exe --fix binutils` downloads the pinned release there, or copy `tools/bin/binutils`.
- sjiswrap v1.2.2: `tools/bin/sjiswrap.exe`, the release asset v1.2.2 `sjiswrap-windows-x86.exe`,
  https://github.com/encounter/sjiswrap/releases/download/v1.2.2/sjiswrap-windows-x86.exe
  (sha256 `01d50fa1148cfc3c3b16658c6c9b1c0d9f5324cde79ed6c09ef8353af9d63adf`).
- decomp-permuter (optional): https://github.com/simonlindholm/decomp-permuter at commit
  `059609d4aec73eb0650726772954e1ad575825f8`, cloned into `tools/permuter/` (gitignored), with the Python packages
  `toml`, `Levenshtein` and `capstone` in a venv at `tools/venv/` (gitignored; `build/tools/doctor.exe --fix`, which runs
  `pip install toml Levenshtein capstone`). An external tool, not a project tool.
- The gate target `orig/GORMITI/sys/main.dol`, sha1 `1ee4a081a067879913c917b865980a2500067eb8` (`orig/INVENTORY.md`).
- CodeWarrior: the compilers zip 20251118 (`configure.py`'s `compilers_tag`), https://files.decomp.dev/compilers_20251118.zip,
  unpacked into `tools/compilers/` (`GC/`, `Wii/`, `info.txt`, which lists the build numbers):
  `tools/compilers/Wii/{0x4201_127,1.0RC1,1.0a,1.0,1.1,1.3,1.5,1.6,1.7}` and `tools/compilers/GC/{2.7,3.0a3,3.0a5,3.0a5.2,...}`.
  Required by `doctor` (every version `configure.py` names): `Wii/1.0`, `Wii/1.0a`, `Wii/1.1`, `GC/3.0a5`,
  `GC/3.0a5.2`. Linker: `Wii/1.0` mwldeppc. The zip itself is not pinned; the files of the required versions are
  (below), so a zip revision that changes one is refused.
- Scaffold: dtk-template at commit `95a941f755919ebe50c1725a4ce73524470e7a02` (as taken by SHSM's first commit), with its
  generator replaced by the C tools ported from SHSM (`tools/c`, built by `tools/build_c.cmd` with CMake and Visual
  Studio 2022 into `build/tools/`): `build/tools/configure.exe` reads `configure.py` (it is not run by Python) and
  writes `build.ninja`, `objdiff.json` and `compile_commands.json`. `configure.py` picks up `tools/bin/*`,
  `tools/bin/binutils` and `tools/compilers` automatically. The C tools take the game ID from the CMake cache variable
  `SHSM_GAME_ID` (default `GORMITI`) and the hash contract from `config/GORMITI/build.sha1`.

**Compiler pins** (the `compilers:` entries of the pin table): the sha256 of each file `doctor` checks under
`tools/compilers/`, taken from the copies this project's matches were made with (believed to be those of the
20251118 zip; `--fix toolchain` refuses a zip whose copy differs, and prints the zip's own sha256 for the record).
`doctor`'s required `compilers` line checks the same hashes.

| file | sha256 |
|---|---|
| `Wii/1.0/mwcceppc.exe` | `88b1cb542abc17a99f1087cbfc1daa4b5da2ef5ea8204410b7d766ce08ec3e71` |
| `Wii/1.0/mwldeppc.exe` | `511f03933dd01562ebd3174a403862ef55c20371b0ea25ef454829c28a7643dd` |
| `Wii/1.0/mwasmeppc.exe` | `ebdcef2c85b286c80abcc6274e321ccc83513f7312ff5d176e58ed25b23072f5` |
| `Wii/1.0/lmgr8c.dll` | `9fe9d8939383ffec02752b86f7b18b8005426bac021c9066e64a5c220ed863b0` |
| `Wii/1.0a/mwcceppc.exe` | `edc130f6843d61f1374d071c820bcc5bf20acb7cc50733bd95bb189636214e54` |
| `Wii/1.0a/mwldeppc.exe` | `4abefbf70c469e721de57624e413cd299a9e1bc10b8954021ba3963274aa14ac` |
| `Wii/1.0a/mwasmeppc.exe` | `e6913e71b836b12c59c7823688ac568c05ef8c5b63cfe3ae3c19582f395ae8aa` |
| `Wii/1.0a/lmgr8c.dll` | `9fe9d8939383ffec02752b86f7b18b8005426bac021c9066e64a5c220ed863b0` |
| `Wii/1.1/mwcceppc.exe` | `14f99570099c6ddee35759d7f9f668ee014c460758f89e0cdf2a51f8f4d8fbe5` |
| `Wii/1.1/mwldeppc.exe` | `ad6746c6add523db1893c7351e27c535cf608d539313f8936b02df896bbc5a76` |
| `Wii/1.1/mwasmeppc.exe` | `ebed00bb423c71a34e9aa4f52897e2d691c9f8e67a2403b1c246872049fd820c` |
| `Wii/1.1/lmgr8c.dll` | `9fe9d8939383ffec02752b86f7b18b8005426bac021c9066e64a5c220ed863b0` |
| `GC/3.0a5/mwcceppc.exe` | `3e7b352594acd0657995962139b6c51d2a194dd7875d3dd3809d4511cfc54ba1` |
| `GC/3.0a5/mwldeppc.exe` | `92087f56db8bc0c8bc61caac2ec3309a5c8bf3745cb19c7c125283b55758925c` |
| `GC/3.0a5/mwasmeppc.exe` | `c91357746ab1672bb4cbef21e3e0faf33c81f2f32857df4aa97f1cf26692eb01` |
| `GC/3.0a5/lmgr8c.dll` | `9fe9d8939383ffec02752b86f7b18b8005426bac021c9066e64a5c220ed863b0` |
| `GC/3.0a5/lmgr326b.dll` | `9fe9d8939383ffec02752b86f7b18b8005426bac021c9066e64a5c220ed863b0` |
| `GC/3.0a5.2/mwcceppc.exe` | `bfa9fd1794736e0aaa937ad8786956b2bc5cd7fddcc6fe20af45798812e1918d` |
| `GC/3.0a5.2/mwldeppc.exe` | `92087f56db8bc0c8bc61caac2ec3309a5c8bf3745cb19c7c125283b55758925c` |
| `GC/3.0a5.2/mwasmeppc.exe` | `c91357746ab1672bb4cbef21e3e0faf33c81f2f32857df4aa97f1cf26692eb01` |
| `GC/3.0a5.2/lmgr8c.dll` | `9fe9d8939383ffec02752b86f7b18b8005426bac021c9066e64a5c220ed863b0` |
| `GC/3.0a5.2/lmgr326b.dll` | `9fe9d8939383ffec02752b86f7b18b8005426bac021c9066e64a5c220ed863b0` |

## What the debug information says
- DWARF 2 in all three ELFs (`.debug_info`, `.debug_line`, `.debug_loc`, `.debug_pubnames`). dtk's `dwarf dump`
  reads only DWARF 1.1, so the importer uses binutils `readelf --debug-dump=info`.
- Producer: every one of the Final ELF's 842 compile units says `DW_AT_producer: MW EABI PPC C-Compiler`, with
  no version number (the string also occurs 935 times in the Debug ELF, 872 in Release). The producer cannot
  separate the 4.2 and 4.3 compilers; versions come from SDK banners and byte comparison.
- Languages: 662 C++ units, 180 C units (`DW_AT_language` 4 / 2). `DW_AT_comp_dir` is the source directory.
- Which code has DWARF: all plain objects (game, `Z:\Gormiti\Code\Main\game\...`, and `libs\FBXml`) and the
  Climax-built libraries: FMOD (`libs\FMOD`), RenderWare (`libs\Spirit\Graphics`), Bullet (`libs\bullet`), YanAI,
  zlib (`libs\ZLib`). No DWARF: RVL SDK, HBM, BTE, MSL C/C++, the Metrowerks runtime, MetroTRK, Mobiclip (prebuilt
  vendor libraries).
- Banners: RVL SDK `release build: Dec 11 2009 (0x4302_145)` for AI, AX, DSP, DVD, EXI, GX, KPAD, NAND, OS, SC,
  SI, VI, WPAD; HBM `Dec 10 2009 (0x4302_145)`; Mobiclip `RVL_MWM - ACTIMAGINE_MO Apr 29 2009 (0x4302_145)`.
  `0x4302_145` is CodeWarrior for Wii 4.3 build 145, `Wii/1.0`. SHSM's SDK is the Feb 2009 drop and its HBM
  `0x4201_142`; this is a later SDK, so SHSM's SDK units may differ.

## Per-library profile (all provisional)
Base cflags (dtk-template / SHSM): `-nodefaults -proc gekko -align powerpc -enum int -fp hardware -Cpp_exceptions off
-O4,p -inline auto -pragma "cats off" -pragma "warn_notinlined off" -maxerrors 1 -nosyspath -RTTI off -fp_contract on
-str reuse -multibyte -i include`. The helpers in `configure.py` add, per library:

| helper | libraries | compiler | cflags over base | evidence |
|---|---|---|---|---|
| `RVLSDKLib` | `ai arc ax axfx base dsp dvd esp euart exi fs gx ipc kpad mem mix mtx nand NdevExi2A os pad sc si sp tpl usb vi wenc wpad` | `Wii/1.0` (nand: `Wii/1.1`, PROVISIONAL; NdevExi2A: `GC/3.0a5`; wenc: `GC/3.0a5.2`, PROVISIONAL) | `-ipa file` | banners `0x4302_145`; SHSM's SDK profile (its per-object exceptions: EXIBios `-schedule off`, OSFatal/AXVPB/KPAD/GX/AXFX Exp `-fp_contract off`, NdevExi2AD `GC/3.0a5 -O0`). NdevExi2A here: `GC/3.0a5` with the plain SDK flags (no `-O0`/`-inline off`): all 15 functions exact, every `Wii/` version differs, the map gives every function 4-byte alignment and this build inlines the helpers SHSM's `-O0` build keeps. wenc: only `GC/3.0a5.2` matches `WENCGetEncodeData` (`Wii/` versions 53-54 rows, `GC/3.0a3`..`3.0a5` 49 rows); 4-byte alignment in the map. nand: only `__NANDShowErrorMessage` (NANDErrorMessage) tells the versions apart (8 differing rows under `Wii/1.0`, `1.0a`, `1.0RC1`, `0x4201_127`; exact under `Wii/1.1`); the other five nand units match under every `Wii/` version, so the whole library takes `Wii/1.1` as one prebuilt-library build, pending a user ruling |
| `HBMLib` | `homebuttonLib` | `Wii/1.0` | `-ipa file -fp_contract off -sdata 0 -sdata2 0 -RTTI on` | banner `0x4302_145` (SHSM: `0x4201_142`, `Wii/1.0a`); flags from SHSM |
| `BTELib` | `bte` | `GC/3.0a5` | `-ipa file -fp_contract off` | Confirmed: stack `GC/3.0a5`, ten glue units (gki_buffer, gki_time, gki_ppc, hcisu_h2, uusb_ppc, bte_hcisu, bte_init, bte_logmsg, bte_main, btu_task1) `Wii/1.0` per object, as in SHSM; all 731 functions match with SHSM's source unchanged (the Dec 2009 BTE has the same function list and sizes as SHSM's) |
| `RuntimeLib` | `Runtime.PPCEABI.H` | `Wii/1.0` | `-use_lmw_stmw on -str reuse,pool,readonly -gccinc -common off -func_align 4` | SHSM |
| `MSLLib` | `MSL_C.PPCEABI.bare.H`, `MSL_C++.PPCEABI.bare.H` | `Wii/1.0` | `-use_lmw_stmw on -str reuse -pragma "readonly_strings on" -gccinc -common off -ipa file -func_align 4 -fp_contract off` | SHSM (MSL C only; MSL C++ untested anywhere) |
| `TRKLib` | `TRK_Hollywood_Revolution` | `Wii/1.0a` (ruling 2026-11-28) | `-use_lmw_stmw on -str reuse,pool -gccinc -common off -pool off -func_align 4` | SHSM |
| `GameLib` | plain objects (`game/`, `libs/FBXml`) | `Wii/1.0` | `-func_align 4 -fp_contract off -use_lmw_stmw on -str noreuse -O3 -ipa file` (`cflags_game`) | SHSM's Climax profile |
| `RenderWareLib` | `RwCore RPworld RPCollis RPCrowd RPId Rp* Rt* rtanim rtdict` | `Wii/1.0` | `cflags_game` | SHSM |
| `FMODLib` | `fmodex`, `fmod_event` | `Wii/1.0` | `cflags_game -i include/fmod` | SHSM rules its own FMOD `Wii/1.0a` (4.2), but records that `MusicSettings::MusicSettings` hoists its loop-invariant copy under `Wii/1.0` and later, "reproducing Gormiti's copy". Gormiti's FMOD is therefore taken as a 4.3 build; to confirm per unit. |
| `ZlibLib` | `Zlib` | `Wii/1.0` | `cflags_zlib`: `cflags_game` without its trailing `-O3` (so the base `-O4,p` holds: level 4, speed, peephole, schedule), `-i include/libs/ZLib/include` | ruled by the inflate side, see below |
| `BulletLib` | `libbulletcollision libbulletdynamics libbulletmath libBulletBinConverter` | `Wii/1.0` | `cflags_bullet`: the zlib profile (`cflags_game` without its trailing `-O3`, so the base `-O4,p -inline auto` holds, with `-func_align 4`), `-cwd include -i include/libs/bullet/src` | ruled by `btUnionFind`, see below |
| `MiddlewareLib` | `YanAI libMobiclip` | `Wii/1.0` | `cflags_game` | none: a guess. Mobiclip is a prebuilt vendor library (banner `0x4302_145`) |

zlib (`libs/ZLib`, all six live units matched). The source is upstream zlib 1.2.3, unchanged (SHSM's port): the
version string `"1.2.3"` (`.sdata`), `inflate_copyright`'s map size (0x2F), the map's `UNUSED` members and their
sizes, and the Final line tables (inflate at line 554, inflate_table at 32, as upstream) all agree. Only the
optimisation level differs from SHSM: under `cflags_game` (`-O3` last) `adler32`, `crc32`, `zutil` and five of
`inflate`'s six functions already match, but `inflate_fast` differs in 255 rows, `inflate` in 137 and
`inflate_table` in 1; `-opt level=4` (the base `-O4,p` without the game's `-O3`) makes all three exact and leaves the
others exact. `-O4` written last is not the same: it also sets `func_align 16`. No compiler version changes the
result (`Wii/1.0` through `Wii/1.7` agree; `Wii/1.0a`, `1.0RC1` and `0x4201_127` are worse). The headers sit at
the DWARF's `libs/ZLib/include/`; the MSL `string.h`, `stdlib.h`, `stddef.h`, `errno.h` and `limits.h` come from
`include/` (`crc32.c` needs `limits.h` for its four-table BYFOUR path). Every dead-stripped function of the six units
compiles to the size the map gives its `UNUSED` entry, `crc32_combine` (0x3D4) only at `-O4,p`. `compress.c`,
`deflate.c`, `infback.c` and `trees.c` are linked with no live function or data (all members `UNUSED`, empty
`.text`); they have no source and stay `NonMatching`: nothing of theirs is in the image.

Bullet (`libs/bullet`, 11 units ported, every function exact, still `NonMatching`). The base is the Bullet 2.74
release (the svn trunk of its release day, `bulletphysics/bullet3` git `3317f172`), not 2.75: of the 309 functions
with an out-of-line copy whose declaration line the Final DWARF records, all but those of the files named below sit
on 2.74's lines, while 2.75 moves `btCollisionShape.h`, `btCollisionWorld.h`, `btConvexInternalShape.h`,
`btRigidBody.h`, the constraint headers and others; `btCollisionObject`'s constructor stores `1e30f` (2.75 has
`BT_LARGE_FLOAT`) and does not call `setIdentity` (2.75 does); `btRigidBody::m_angularFactor` is a float (a
`btVector3` after 2.74) and `btActionInterface` (added on the release day) is present. The svn trunk graft that
brought `btInternalEdgeUtility` (git `d4c36334`) also brought `btScalar.h`, `btVector3.h`, `btQuaternion.h`,
`btMatrix3x3.h`, `btHashMap.h`, `btTransformUtil.h` and `btGjkEpa2.cpp`, which sit on that revision's lines (only
that revision of `btScalar.h` puts `btSqrt` at line 234); the trunk `btVector4::maxAxis4` is why
`btPersistentManifold::sortCachedPoints` loads `-1e18f` where 2.74 has `-1e30`. Climax replaced `btSqrt`'s body (35
lines longer, the DWARF's locals `in_x`, `x`, `c_half`, `c_three`, `E`, `w0`, `w1`, `result`) by an `asm` block: a
`frsqrte` estimate and two Newton-Raphson steps, the first in single precision, inlined at every call; the other
math wrappers are upstream (`sinf` and the like are MSL's float inlines over the double functions: `bl sin`). The
profiler is compiled out (`BT_NO_PROFILE`: no `CProfileManager`, `CProfileNode` or `btClock` in any ELF). The headers
sit at the DWARF's `libs/bullet/src/` paths; units include their own directory's headers by the source-root path
(`"BulletCollision/CollisionDispatch/btCollisionObject.h"`). Profile: under `cflags_game` (`-O3` last) the small
units already match, but `btUnionFind` differs in 43 rows (`sortIslands`, and the `quickSortInternal` and `swap` of
`btAlignedObjectArray` it instantiates); at `-O4,p` with `-func_align 4` all 11 units match. `-inline noauto` breaks
`btUnionFind` (123 rows) and `btCollisionObject` (18 rows); `-inline smart`, `deferred`, `auto,deferred` and
`level=8` give the same bytes as `auto`. Every compiler from `Wii/1.0RC1` to `Wii/1.7` gives the same bytes for these
units (`0x4201_127` is worse), so `Wii/1.0` stays. The dead-stripped functions (`btAlignedAllocDefault`,
`btUnionFind::allocate`, `btBulletCollisionProbe`, ...) compile to the sizes of the map's `UNUSED` entries. The
objects' symbol bindings agree with `symbols.txt`; the vtables of `btDispatcher`, `btCollisionShape`,
`btTriangleCallback` and `btInternalTriangleIndexCallback` are emitted in their own objects, as the Debug map shows,
and the Final map lists them nowhere, not even as `UNUSED`.

RenderWare (first linked unit, `libs/Spirit/Graphics/tool/dict/rtdict.c`, ported from SHSM): all 7 functions match
under `RenderWareLib` (`Wii/1.0`, `cflags_rw` = `cflags_game`); `flagsweep` gives the same 7/7 under `Wii/1.0a`,
`Wii/1.1` and `Wii/1.3`, so the unit does not tell the versions apart and `Wii/1.0` stays. The 18 units ported
from SHSM's directly portable list (core, plugins and toolkits) match under the same profile unchanged, with one
per-object flag carried over from SHSM: `basync.c` takes `-inline noauto` (under the library's `-inline auto` the
compiler inlines the hierarchy walkers into each other; the target inlines no call). PROVISIONAL, as in SHSM.

RenderWare optimisation level is mixed per object. Most of the functions whose bytes differ from SHSM's (the
"partial" units of `docs/port_from_shsm.md`) are SHSM's source compiled at `-O4,p` instead of the profile's `-O3`
(`flagsweep --vary "-O3|-O4,p"`: `baerr`, `rwgrp`, `p2heap`, `bastream`, `bavector`, `baresamp` in the core,
`baworobj`, `bamesh`, `bapipew`, `wrldpipe`, `gclights`, `ibuffer`, `itools` in RPworld, `rprandom`, `rppvsaux`
reach 100% only there), while units such as `p2resort`, `babinary`, `batkbin`, `resmem`, `mertwist`, `rtdict` and
`rtskinsp` match only at `-O3`. Those objects take `extra_cflags=["-O4,p", "-func_align 4"]`: `-O4,p` resets the
function alignment to 16 bytes, and the target's functions follow each other at 4. Both levels give the same bytes
for the rest. PROVISIONAL: a per-object level, not a ruling about which build setting the original used.

FMOD (13 units ported from SHSM, all `Matching`: `fmod_plugin`, `fmod_listener`, `fmod_stringw`, `fmod_soundgroupi`,
`fmod_file_user`, `fmod_time`, `fmod_eventuserproperty`, `fmod_sample_revolution`, `fmod_channelpool`, `fmod_string`,
`fmod_metadata`, `fmod_dsp_connectionpool`, `dlmalloc`): every function matches under `FMODLib` (`Wii/1.0`,
`cflags_fmod`) with SHSM's source unchanged apart from header paths and names. 47 more FMOD units ported from SHSM
match the same way (60 `Matching` FMOD units in all); where a function differs, the difference has been another
revision of the source (a statement written differently, a narrowing cast, a function SHSM's link lacks), never
the compiler: `flagsweep` over `ChannelEmulated::update` gives the same 13-row difference under every version. `flagsweep` over `dlmalloc`,
`fmod_dsp_connectionpool`, `fmod_metadata`, `fmod_sample_revolution` and `fmod_channelpool` gives the same full match
under every compiler in `tools/compilers/Wii/` (`0x4201_127` to `1.7`), so these units do not tell the versions apart
and `Wii/1.0` stays. The `-i include/fmod` of `cflags_fmod` is unused: the FMOD headers are included by their DWARF
paths (`docs/setup.md`, "FMOD header layout").

Which CodeWarrior installation built each compile unit: the MSL include directories in the Final ELF's line-table
directory lists name the install. `CW for Wii v1.1`: the game (509 units), FBXml, YanAI, zlib, Bullet and the
RenderWare plugins and toolkits (`libs/Spirit/Graphics/plugin`, `tool`, 89 units). `CW for Wii v1.2`: FMOD (96).
`Radix Studio\Nintendo Revolution`: the RenderWare core (`libs/Spirit/Graphics/src`, 52). An install's product version
is not the compiler build it ships; `Wii/1.1` in `tools/compilers/` is 4.3 build 151, and no `Wii/1.2` folder exists.
A hypothesis for the per-library sweeps, not a ruling: where a library's units do not tell the versions apart, the
helper's version stays.

## Libraries and sizes
`.text` bytes per library from the Final link map (its `.text` section lines), units in `splits.txt`, and how many
of them have a DWARF compile unit. Total `.text` is 0x4FD30C (5,231,372 bytes); objdiff counts 5,227,980 code bytes
in 24,232 functions.

| library | `.text` bytes | units | DWARF units | helper | compiler (provisional) |
|---|---|---|---|---|---|
| `game` | 2788932 | 510 | 510 | GameLib | `Wii/1.0` |
| `fmodex` | 328952 | 71 | 71 | FMODLib | `Wii/1.0` |
| `libbulletcollision` | 263860 | 65 | 65 | BulletLib | `Wii/1.0` |
| `fmod_event` | 234000 | 25 | 25 | FMODLib | `Wii/1.0` |
| `bte` | 186248 | 68 | 0 | BTELib | `GC/3.0a5` (+ `Wii/1.0` glue, per SHSM) |
| `libMobiclip` | 148944 | 41 | 0 | MiddlewareLib | `Wii/1.0` |
| `homebuttonLib` | 145172 | 41 | 0 | HBMLib | `Wii/1.0` |
| `RwCore` | 143688 | 52 | 52 | RenderWareLib | `Wii/1.0` |
| `RPworld` | 115720 | 32 | 32 | RenderWareLib | `Wii/1.0` |
| `wpad` | 94040 | 7 | 0 | RVLSDKLib | `Wii/1.0` |
| `YanAI` | 88168 | 11 | 11 | MiddlewareLib | `Wii/1.0` |
| `MSL_C.PPCEABI.bare.H` | 68904 | 71 | 0 | MSLLib | `Wii/1.0` |
| `libbulletdynamics` | 62000 | 7 | 7 | BulletLib | `Wii/1.0` |
| `os` | 58664 | 35 | 0 | RVLSDKLib | `Wii/1.0` |
| `MSL_C++.PPCEABI.bare.H` | 42120 | 4 | 0 | MSLLib | `Wii/1.0` |
| `RpMatFx` | 37876 | 8 | 8 | RenderWareLib | `Wii/1.0` |
| `dvd` | 35568 | 8 | 0 | RVLSDKLib | `Wii/1.0` |
| `kpad` | 31356 | 3 | 0 | RVLSDKLib | `Wii/1.0` |
| `gx` | 30696 | 14 | 0 | RVLSDKLib | `Wii/1.0` |
| `RpSkin2` | 26352 | 9 | 9 | RenderWareLib | `Wii/1.0` |
| `TRK_Hollywood_Revolution` | 20796 | 26 | 0 | TRKLib | `Wii/1.0a` |
| `RPCollis` | 19260 | 5 | 5 | RenderWareLib | `Wii/1.0` |
| `vi` | 18976 | 3 | 0 | RVLSDKLib | `Wii/1.0` |
| `nand` | 15744 | 6 | 0 | RVLSDKLib | `Wii/1.1` (PROVISIONAL) |
| `ax` | 14964 | 10 | 0 | RVLSDKLib | `Wii/1.0` |
| `libBulletBinConverter` | 14820 | 1 | 1 | BulletLib | `Wii/1.0` |
| `mix` | 14428 | 2 | 0 | RVLSDKLib | `Wii/1.0` |
| `Zlib` | 13364 | 10 | 10 | ZlibLib | `Wii/1.0` |
| `RpHAnim` | 11464 | 3 | 3 | RenderWareLib | `Wii/1.0` |
| `RpSpline` | 11452 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `axfx` | 10916 | 7 | 0 | RVLSDKLib | `Wii/1.0` |
| `Runtime.PPCEABI.H` | 10752 | 9 | 0 | RuntimeLib | `Wii/1.0` |
| `ipc` | 9088 | 4 | 0 | RVLSDKLib | `Wii/1.0` |
| `sc` | 8716 | 3 | 0 | RVLSDKLib | `Wii/1.0` |
| `RtSkinSplit` | 7616 | 2 | 2 | RenderWareLib | `Wii/1.0` |
| `exi` | 7612 | 3 | 0 | RVLSDKLib | `Wii/1.0` |
| `RpFSyst` | 7416 | 3 | 3 | RenderWareLib | `Wii/1.0` |
| `RpUVAnim` | 7228 | 4 | 4 | RenderWareLib | `Wii/1.0` |
| `RpDMorph` | 7176 | 6 | 6 | RenderWareLib | `Wii/1.0` |
| `RtIntsec` | 7120 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `usb` | 5452 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `fs` | 5344 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `si` | 4380 | 2 | 0 | RVLSDKLib | `Wii/1.0` |
| `RpUserData` | 4328 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `rtanim` | 4196 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `mem` | 4148 | 4 | 0 | RVLSDKLib | `Wii/1.0` |
| `RpPvs` | 3852 | 2 | 2 | RenderWareLib | `Wii/1.0` |
| `RtSlerp` | 3236 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `RpLodatm` | 3176 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `dsp` | 2948 | 3 | 0 | RVLSDKLib | `Wii/1.0` |
| `NdevExi2A` | 2752 | 2 | 0 | RVLSDKLib | `Wii/1.0` |
| `arc` | 2520 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `RtQuat` | 2148 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `sp` | 1636 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `esp` | 1568 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `ai` | 1516 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `RpRandom` | 1432 | 2 | 2 | RenderWareLib | `Wii/1.0` |
| `rtdict` | 1360 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `mtx` | 1300 | 3 | 0 | RVLSDKLib | `Wii/1.0` |
| `euart` | 896 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `wenc` | 728 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `base` | 528 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `tpl` | 320 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `libbulletmath` | 224 | 1 | 1 | BulletLib | `Wii/1.0` |
| `pad` | 92 | 1 | 0 | RVLSDKLib | `Wii/1.0` |
| `RtPitexd` | 0 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `RpAnisot` | 0 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `RpAdc` | 0 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `RPId` | 0 | 1 | 1 | RenderWareLib | `Wii/1.0` |
| `RPCrowd` | 0 | 1 | 1 | RenderWareLib | `Wii/1.0` |

The last five RenderWare plugins have units but no `.text` in the Final link (data only, or every function
dead-stripped).

## Data and linking notes
- `force_active` in `config.yml` keeps `__init_cpp_exceptions_reference`, `__destroy_global_chain_reference` and
  `__fini_cpp_exceptions_reference`. Nothing names them; without them `.ctors` links 0x51C bytes and `.dtors` 8, and
  the hash fails.
- The linker warns that "runtime sources 'global_destructor_chain.c' and '__init_cpp_exceptions.cpp' both need to be
  updated to latest version". It is harmless for the asm link.
- `extab` is 0x17B0 bytes (SHSM: 0x60), but only six units own it: MSL C++ `ios`, `iostream`, `locale`,
  `msl_thread` and the runtime's `NMWException`, `Gecko_ExceptionPPC`. They need `-Cpp_exceptions on`; the game and
  middleware were built without exceptions. dtk warns once, `Failed to decode extab entry gap_01_80007C4E_extab`
  (alignment padding).
- `.sdata2` is typed `rodata` in `splits.txt` (dtk's DOL naming); `fill_gaps: true` stays on.
