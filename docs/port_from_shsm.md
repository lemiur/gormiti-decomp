# Porting from SHSM

How much of SHSM's matched source (`E:\Silent Hill Shattered Memories`, branch `main`) carries over to this
project, which units are directly portable, and the procedure for porting one. SHSM is reference source item 4 in
`AGENTS.md`; this game's DWARF and the gate decide.

## Procedure

1. Pick a unit whose SHSM functions all pair with this game's by identical normalised bodies: in the SHSM tree,
   `build/tools/sibling.exe of <SHSM symbol>` (tiers `exact` and `exact-seq`), and compare the function list and sizes
   of the Gormiti unit in `config/GORMITI/splits.txt` and `symbols.txt` with SHSM's. A unit whose function set differs
   (SHSM's `rtquat` has `RtQuatTransformVectors` where this game has `RtQuatQueryRotate`) is not a direct port.
2. Copy the source to the Gormiti unit path (`docs/setup.md`, "Notes for the next steps": `fmod/X.cpp` is
   `libs/FMOD/src/X.cpp`, `rwsdk/...` is `libs/Spirit/Graphics/...`) and the headers it includes to their DWARF paths
   (`docs/setup.md`, "RenderWare header layout"), rewriting the include lines. Each file carries
   `// Reference: SHSM <path>`; address comments take this game's addresses.
3. Check parameters, locals and types against this game's DWARF (`build/tools/sibling.exe fn|types|cu`, `--build
   debug` for what the Final build optimised away) and rename to its names. A declaration the bytes need in another
   scope or position is a `RULE-EXCEPTION: R30` (`AGENTS.md`, "Locals against the DWARF").
4. `build/tools/match.exe <unit>` to 100%, `build/tools/check_rules.exe --units <unit>` with no `[match]` finding,
   flip to `Matching`, gate, refresh the baseline and ledger (`AGENTS.md`, "Score baseline").

## Estimate

Method: SHSM `main`'s `Matching` units of `FMODLib`, `RenderWareLib` and `GameLib` (`game/`, `climax/`: "Climax");
their functions are the `type:function` symbols in each unit's `.text` range. Pairs are the `exact` and `exact-seq`
tiers of SHSM's `build/index/sibling/gormiti/sibling.sqlite` (what `sibling.exe pair` writes). The Gormiti
counterpart is the unit holding most of the paired bytes. **Direct**: every SHSM function pairs, all pairs fall in one
Gormiti unit, and that unit has no other function. **Partial**: some pairs. Bytes are SHSM's.

| library | SHSM `Matching` units | bytes | direct: units, bytes | partial: units, paired / total bytes | no pair: units, bytes |
|---|---|---|---|---|---|
| FMOD | 60 | 124,060 | 13, 16,420 | 45, 79,312 / 106,480 | 2, 1,160 |
| RenderWare | 100 | 239,000 | 18, 16,712 | 79, 142,516 / 221,912 | 3, 376 |
| Climax | 142 | 127,712 | 0 | 26, 27,036 / 53,744 | 116, 73,968 |

The figures are a lower bound for the direct class: very short functions (accessors of a few instructions) often
have several identical bodies and are left unpaired, so `rtdict` (ported 7/7) counts as partial here. A partial unit
is still a starting point for its paired functions; its other functions are another revision in one of the games.
The Climax code is mostly another revision: 116 of its 142 units have no pair.

zlib (outside the table): `adler32.c` and `crc32.c` are direct (1,056 and 2,060 bytes); `inflate.c` (4 of 6
functions), `zutil.c` (1 of 2) are partial; `inffast.c` and `inftrees.c` have no pair. Public zlib source is a
usable reference (`AGENTS.md`, "Reference policy"); the two direct units are the cheapest next ports: they compile to
100% unchanged (`docs/toolchain.md`).

## Directly portable units

Smallest first (SHSM path -> Gormiti path, functions, bytes).

| library | SHSM unit | Gormiti unit | functions | bytes |
|---|---|---|---|---|
| FMOD | `fmod/fmod_plugin.cpp` | `libs/FMOD/src/fmod_plugin.cpp` | 1 | 64 |
| FMOD | `fmod/fmod_listener.cpp` | `libs/FMOD/src/fmod_listener.cpp` | 1 | 84 |
| RenderWare | `rwsdk/plugin/matfx/gcn/multiTexGcn.c` | `libs/Spirit/Graphics/plugin/matfx/gcn/multiTexGcn.c` | 1 | 104 |
| RenderWare | `rwsdk/src/batypehf.c` | `libs/Spirit/Graphics/src/RwCore/batypehf.c` | 2 | 132 |
| RenderWare | `rwsdk/src/driver/wii/dltoken.c` | `libs/Spirit/Graphics/src/driver/wii/dltoken.c` | 1 | 152 |
| FMOD | `fmod/fmod_stringw.cpp` | `libs/FMOD/src/fmod_stringw.cpp` | 3 | 156 |
| RenderWare | `rwsdk/src/pipe/p2/p2altmdl.c` | `libs/Spirit/Graphics/src/RwCore/pipe/p2/p2altmdl.c` | 1 | 172 |
| FMOD | `fmod/fmod_soundgroupi.cpp` | `libs/FMOD/src/fmod_soundgroupi.cpp` | 3 | 296 |
| RenderWare | `rwsdk/src/baimras.c` | `libs/Spirit/Graphics/src/RwCore/baimras.c` | 3 | 380 |
| RenderWare | `rwsdk/plugin/random/mertwist.c` | `libs/Spirit/Graphics/plugin/random/mertwist.c` | 1 | 472 |
| FMOD | `fmod/fmod_file_user.cpp` | `libs/FMOD/src/fmod_file_user.cpp` | 4 | 504 |
| RenderWare | `rwsdk/plugin/skin2/skinmatrixblend.c` | `libs/Spirit/Graphics/plugin/skin2/gcn/skinmatrixblend.c` | 1 | 508 |
| FMOD | `fmod/fmod_time.cpp` | `libs/FMOD/src/fmod_time.cpp` | 4 | 612 |
| RenderWare | `rwsdk/src/pipe/p2/wii/im3dpipe.c` | `libs/Spirit/Graphics/src/RwCore/pipe/p2/wii/im3dpipe.c` | 4 | 616 |
| RenderWare | `rwsdk/plugin/uvanim/stdkey.c` | `libs/Spirit/Graphics/plugin/uvanim/stdkey.c` | 4 | 692 |
| RenderWare | `rwsdk/plugin/uvanim/linear.c` | `libs/Spirit/Graphics/plugin/uvanim/linear.c` | 6 | 840 |
| FMOD | `fmod/fmod_eventuserproperty.cpp` | `libs/FMOD/tools/fmod_event/src/fmod_eventuserproperty.cpp` | 4 | 872 |
| RenderWare | `rwsdk/tool/fsyst/rtfsyst.c` | `libs/Spirit/Graphics/plugin/fsyst/rtfsyst.c` | 7 | 1,040 |
| RenderWare | `rwsdk/src/basync.c` | `libs/Spirit/Graphics/src/RwCore/basync.c` | 6 | 1,068 |
| FMOD | `fmod/fmod_sample_revolution.cpp` | `libs/FMOD/wii/src/fmod_sample_revolution.cpp` | 5 | 1,128 |
| FMOD | `fmod/fmod_channelpool.cpp` | `libs/FMOD/src/fmod_channelpool.cpp` | 8 | 1,188 |
| FMOD | `fmod/fmod_string.cpp` | `libs/FMOD/src/fmod_string.cpp` | 15 | 1,300 |
| RenderWare | `rwsdk/plugin/dmorph/dmphanim.c` | `libs/Spirit/Graphics/plugin/dmorph/dmphanim.c` | 4 | 1,312 |
| RenderWare | `rwsdk/plugin/skin2/skinstream.c` | `libs/Spirit/Graphics/plugin/skin2/gcn/skinstream.c` | 3 | 1,408 |
| RenderWare | `rwsdk/src/plcore/batkbin.c` | `libs/Spirit/Graphics/src/RwCore/plcore/batkbin.c` | 8 | 1,428 |
| RenderWare | `rwsdk/src/pipe/p2/p2resort.c` | `libs/Spirit/Graphics/src/RwCore/pipe/p2/p2resort.c` | 3 | 1,464 |
| FMOD | `fmod/fmod_metadata.cpp` | `libs/FMOD/src/fmod_metadata.cpp` | 6 | 1,964 |
| RenderWare | `rwsdk/world/vbuffer.c` | `libs/Spirit/Graphics/plugin/world/pipe/p2/gcn/instance/vbuffer.c` | 3 | 2,104 |
| FMOD | `fmod/fmod_dsp_connectionpool.cpp` | `libs/FMOD/src/fmod_dsp_connectionpool.cpp` | 4 | 2,300 |
| RenderWare | `rwsdk/plugin/skin2/skingcnasm.c` | `libs/Spirit/Graphics/plugin/skin2/gcn/skingcnasm.c` | 6 | 2,820 |
| FMOD | `fmod/dlmalloc.cpp` | `libs/FMOD/lib/dlmalloc/dlmalloc.cpp` | 9 | 5,952 |

Notes: some Gormiti paths differ from the plain mapping (`rtfsyst.c` is under `plugin/fsyst/`, the skin units under
`plugin/skin2/gcn/`, `vbuffer.c` under `plugin/world/pipe/p2/gcn/instance/`). FMOD here was built with another
CodeWarrior install than SHSM's FMOD (`docs/toolchain.md`); a direct FMOD port that does not match is first a
compiler-version question.
