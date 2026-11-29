# Matching decompilation: agent guide

Gormiti: The Lords of Nature! (Wii, USA, Climax 2010; version name `GORMITI`, a placeholder until the disc ID is
known, see `orig/INVENTORY.md`), built with decomp-toolkit and the C port of dtk-template's generator.

Use Opus 5.5 agents for work requiring reasoning, Sonnet 5.5 High for tasks that are well bounded, and Haiku 5.5 Max for mechanical tasks like reading large files. Do not read large files into your own memory or write code yourself. Use agents for these tasks. Prefer a cheaper/faster model when applicable. Keep agent context for Haiku models below 100k at all times, and context for other models below 200k.
Please have agents and this session use Haiku 5.5 Max subagents for reading large files.

Reconstruct original source so the original compiler, with the original flags, emits object code that matches
the shipped binary byte for byte, function by function. Correct structure outranks any score: classes, types,
ownership, storage, control flow, calling conventions and referents.

The point of the project is source a reader can understand. Matching bytes prove the source is faithful; they
don't make it readable. Every function must pass the reader test of the `decomp-code-rules` skill: would a
programmer on the original team have typed this? Source that matches through tricks (a fakematch) is not a
match.

The skills (`decomp-code-rules`, `matcher`, `wall-identifier`, `helper-recovery`, `permute`, `orchestrator`) are in
`.claude/skills/` (Claude Code loads them from there; other agents read each `SKILL.md` as a file) and use the generic
verbs defined in the project adapter (`docs/tools.md`).

This project follows the practices of its sibling, the Silent Hill: Shattered Memories decomp ("SHSM", Wii,
`R5WEA4`, the same Climax engine family and the same FMOD Ex and RenderWare builds). Rulings below that carry a date
were made by the user in SHSM and carried over; they apply here unchanged unless the text says otherwise.

## Working one function

Run everything from the repository root. On a fresh clone, with the game files in `orig/GORMITI/`, run
`tools\bootstrap.cmd` once: it builds the tools with `tools\build_c.cmd` (CMake and Visual Studio 2022; executables in
`build/tools/`), installs the pinned toolchain and compilers and derives the target (`doctor.exe --fix toolchain
orig`), and configures the build. Every tool prints its options with `--help`; the full verb table (all tools,
all flags) is `docs/tools.md`; compiler flags and per-library profiles are `docs/toolchain.md` (read only your
library's row). The handful a matcher needs:

- `build/tools/brief.exe <symbol or address>`: the starting briefing (identity, status, twins, context, listing).
- `build/tools/match.exe <unit> [SYMBOL] [--changed] [--diff SYMBOL]`: compile the unit with its exact flags, score
  every function against the target, show an aligned diff. Units are `main/<path without extension>`, for example
  `main/libs/ZLib/src/adler32`.
- `build/tools/wall.exe <unit> <symbol>`: why a function does not match (referent, call set, control flow, schedule).
- `build/tools/query.exe fn|callers|xref|notes <symbol or term>`: target assembly, callers, references, docs mentions.
- `build/tools/names.exe demangle|mangle|find|rename`: names and mangling; rename moves symbols and source together.
- `build/tools/sibling.exe types|fn|cu <name>`: this game's own DWARF (types, a function's locals and lines, a
  compile unit).
- `build/tools/check_rules.exe --units main/<unit>`: the rule checker; a `[match]` finding makes a function
  `MATCH-PENDING`.
- `build/tools/gate.exe`: the byte gate, before any commit or merge.

## Project rules and policies

**Target.** No retail disc image exists (`orig/INVENTORY.md`). The shipped build is `GormitiFinal.elf`; the gate
target is `tools/bin/dtk.exe elf2dol orig/GORMITI/GormitiFinal.elf orig/GORMITI/sys/main.dol`.

**Byte gate.** `config/GORMITI/build.sha1` holds the one hash contract
(`1ee4a081a067879913c917b865980a2500067eb8`, `orig/GORMITI/sys/main.dol`; `config.yml` carries the same hash so dtk
refuses a wrong input DOL, and the C tools read it from `build.sha1` when they are built). The link takes `Matching`
units from source and everything else from dtk's split asm objects, so the gate is green at 0%; coverage comes from
the objdiff report (`build/GORMITI/report.json`, "linked" figures). Gate only from a clean build:
`build/tools/gate.exe` rebuilds from scratch in `build/gate/tree`.

**Score baseline.** `config/GORMITI/baseline_report.json` is the objdiff report of the last merged state, copied
from `build/GORMITI/report.json` after a green gate. `build/tools/gate.exe` compares against it (its regressions
step); by hand: `cp config/GORMITI/baseline_report.json build/GORMITI/baseline.json && tools/bin/ninja.exe changes`
(any regression is a defect). At each merge, refresh the baseline from the gate's report and regenerate the ledger
`docs/progress.md` (both numbers and the per-function status) and the exceptions record `docs/exceptions.md`
(`MATCH-PENDING`, `RULE-EXCEPTION`, `ORIGINAL-ASM`, listed helpers) in the same commit: the ledger with
`build/tools/ledger.exe progress --report config/GORMITI/baseline_report.json`, the exceptions record by hand,
checked with `build/tools/ledger.exe exceptions-check`.

**Parking mechanism.** Per unit, in `configure.py` `config.libs`:
- `Object(NonMatching, "<path>")`: source is compiled and scored by objdiff but **not linked**; the target asm is
  linked instead. This is where unfinished or `MATCH-PENDING` work lives.
- `Object(Matching, "<path>")`: linked into the gated DOL. Flip only after the unit is 100% and the gate passes.
- `Object(Equivalent, "<path>")`: linked only with `--non-matching` (functionally equivalent builds).

A unit is linked as a whole, so one unfinished function parks the unit. `configure.py` is the project table, read
by `build/tools/configure.exe` (an interpreter for the subset of Python the file is written in,
`tools/c/tools/configure/DESIGN.md`); it is not run by Python, and an edit outside that subset fails `configure.exe`
loudly. Every unit already has its address ranges in `config/GORMITI/splits.txt`, taken from the link map.

`.s` source units are allowed (user's ruling, 2026-11-14): assembled with binutils `as`, every function in them is
`ORIGINAL-ASM` (listed in docs/exceptions.md; the rule checker does not read them, the ledger needs no R18 hit).
**Assembly functions in C sources (user's ruling, 2026-11-15).** An object whose original source was a C or C++ file
of hand-written assembly functions (its compile-unit path is a `.c`/`.cpp`, its line table has one line per
instruction, the frames are not the compiler's) is reconstructed as that C file with `asm` functions (`nofralloc`
where the frame is hand-written); a `.s` source unit is used only where the original was an assembly file
(MetroTRK's `__exception.s`, which the link map names). Either way every such function is `ORIGINAL-ASM`, listed in
docs/exceptions.md and counted neither as matched nor as open.

**Annotations.** Function identity is the symbol name in `config/GORMITI/symbols.txt` (address, size, scope), which
was generated from the Final link map and ELF (`docs/setup.md`); source functions match by that name. Renaming a
function means renaming it in `symbols.txt` and the source together. Each reconstructed function's header comment
ends with its address, `// 0x8XXXXXXX`. Stubs: the unit stays `NonMatching`. Data: defined in its owning unit under
its `symbols.txt` name; compiler-generated data (`@stringBase0`, `@NNN` float constants, `lbl_` string literals)
keeps the compiler's form. The map and the ELF name most compiler-generated objects (`@NNN`); an `@NNN` name is used
only where they supply it, never guessed.

**Unit paths.** Units are named after their real translation units (`docs/setup.md`, "Unit names"): the DWARF
compile unit's path relative to `Z:\Gormiti\Code\Main\` (`game/AI/AiDebug.cpp`, `libs/FMOD/src/fmod_systemi.cpp`,
`libs/Spirit/Graphics/src/RwCore/babbox.c`), else the object path the map records (MSL, MetroTRK), else the path SHSM
uses for the same SDK object, else a rule-derived path. Source lives at `src/<unit path>`. A unit path no evidence
names is allowed: mark it "unit name unconfirmed" in a comment at the top of the file and list it under open items
in `docs/exceptions.md`; rename it when evidence appears. Headers take the path the DWARF file tables give them
where they do (relative to `Z:\Gormiti\Code\Main\`); the include-directory layout is to be confirmed by the first
ported units of each library.

**Reference sources** (trust order):
1. **The Final ELF's bytes** (as the gate target DOL) decide every question of code and data.
2. **This game's own debug information**: the DWARF 2 of the Final, Release and Debug ELFs and their three link
   maps (`orig/GORMITI/`). Primary evidence for function and data names, unit (object-file) names and boundaries,
   link order, types, struct and class layouts, member names, parameters and locals, and source line order. The
   Final ELF's DWARF and map describe the build the gate checks; Release and Debug are other builds of the same
   source: where they differ from Final (debug-only code, assertions, other inlining), they are reading aids and the
   Final bytes decide. The maps list dead-stripped functions as `UNUSED` in their objects. The prebuilt vendor
   libraries (RVL SDK, HBM, BTE, MSL, the Metrowerks runtime, MetroTRK, Mobiclip) have no DWARF; for them the map's
   symbols and objects are the evidence. Read the DWARF with `build/tools/sibling.exe types|fn|cu` or binutils
   `readelf --debug-dump`, through a Haiku agent for anything large (the ELFs are 21 to 26 MB).
3. Public Wii decomps for RVL SDK, HBM, MSL, the Metrowerks runtime and MetroTRK names, text and unit layout (the
   reference-first ruling below). This game's SDK is the December 2009 drop (banners `0x4302_145`), later than SHSM's.
4. **SHSM's matched source** (its `main` branch, from a local checkout where one is available; without one, the files
   already ported here, which name their SHSM unit in a `// Reference: SHSM` header, stand in for it), a secondary reference for the
   code the two games share: FMOD Ex and the Event system, RenderWare Graphics, zlib, the Climax engine, and the SDK
   and runtime units. Where `sibling.exe` (in SHSM) pairs a function with this game's by identical normalised bodies,
   SHSM's matched source is the starting point; it is brought to this project's unit paths, names and layouts (this
   game's DWARF wins where the two disagree) and must match here through this project's gate. A file ported from SHSM
   says so in its header comment (`// Reference: SHSM <unit path>`). SHSM's paths differ for the DWARF-named
   middleware (`docs/setup.md`, "Notes for the next steps").
5. RenderWare Graphics 3.7 SDK headers and documentation (Rw/Rp/Rt API names) and FMOD Ex 4.x headers (public API,
   `FMOD::` classes; internal `*I` classes follow FMOD's naming).
6. Other Climax titles: SHSM's retail DOL and its reference material (the Ghost Rider and Silent Hill Origins PS2
   builds with stabs symbols, the Ghost Rider class-name literals). Names and member names only, never offsets
   (other compilers, other revisions).

**Policies.** Running the game in an emulator for observation is allowed. A decompiler (Ghidra etc.) may be used
for reading; never paste its output as source. Generated output goes in `build/` (ignored). Original game files
in `orig/`, the source archive and any disc image are never committed. Commit messages name the change
(`match: reconstruct OSInit`, `split: add RVL SDK os units`).

**Reference policy (user's ruling, 2026-11-26).** Any public source may be used as a reference, including other
public decompilation projects' reconstructed source (for example zeldaret/tp, ogws), the public releases of the
open-source middleware in this link (zlib, Bullet Physics) and SHSM (item 4 above). This covers every library and the
game (Climax) code. Every source file that used such a reference carries a header comment naming the project and the
file, e.g. `// Reference: zeldaret/tp libs/revolution/src/os/OSThread.c`. The vendor-source ruling below still
applies.

**Reference first (user's ruling, 2026-10-23).** Before working on any library, check whether a public Wii (or
GameCube, for shared libraries) decomp project, or SHSM, has already decompiled it. If one has, start from that
project's code rather than reconstructing from scratch, and bring it to this project's practices and quality
standards: our unit layout, headers and naming per module, the reader test and every [match] rule, the
`// Reference:` header comment, and the byte gate on our binary. A reference body that matches only through a
fakematch, or that differs from our build, is adapted, not copied as-is. The vendor-source ruling below still
applies.

**Vendor source (user's ruling, 2026-10-18, narrowed 2026-11-14).** Vendor `.c` source re-hosted without a licence
is not used, not even for reading, and no vendor text is copied: declarations are written in this project's headers,
in this project's form. Re-hosted vendor header files (`*.h`) may be read to confirm names, types, macros and struct
layouts (for example RenderWare's `RWALIGN` and `RwMatrix`); their text is not copied wholesale. No tracked file and
no commit message names a re-hosted vendor tree.

**Dead-stripped functions (user's ruling, 2026-10-23).** A function the reference defines but the original link
dropped (no copy in the target) is handled per library family. SDK C units (RVL SDK, including WPAD/WUD/KPAD and
BTE) keep the reference's body, marked `// no copy in retail` at the code. nw4hbm and other C++ libraries declare it
only, unless the target's data proves the body was compiled (for example constants or strings it alone owns), in
which case the body is kept and the evidence noted. That proof includes (user's ruling, 2026-11-15) a function the
link map lists as `UNUSED` in the same object when the unit's emitted layout needs it (it is what gives the target's
weak destructor, vtable order or constant-pool order); such a body is kept, marked
`// no copy in retail (dead-stripped)`, with the evidence noted. Here the Debug and Release ELFs may hold a compiled
copy of a function the Final link dropped: that copy is evidence for its body, not a reference text.
R17 does not apply inside a `// no copy in retail` body: it is the reference's text, not matched code (user's ruling,
2026-10-23). The rule checker skips R17 in bodies whose closing line carries the plain marker, `(dead-stripped)` or
`(dead-stripped or inlined)`; an `(inlined)`-only body does not exempt, because that code reaches the target through
its callers.
A dead-stripped function whose text no reference has (user's ruling, 2026-11-16) may still have a body when the
link map lists it `UNUSED` in the same object and the target holds data that only it owns (its `__FUNCTION__` or
string literals). The body is modelled on its live twin, is never counted, and is marked
`// no copy in retail (dead-stripped)` with a line naming the twin and what is unconfirmed. Defining the literal as
free-standing data instead would invent an owner for compiler-generated data.

**Embedded line numbers (user's ruling, 2026-11-15).** Where the target's bytes embed a source line number (FMOD's
allocator and debug calls pass `__LINE__`), the project form is one `#line N` directly before the statement whose
code carries line N, with N taken from the target constant and confirmed by the Final ELF's line table. Nothing else
sits between the directive and that statement, and `#line` moves no other code. Padding a file with blank lines to
reach a line is fake layout and is not used.

**Locals against the DWARF (user's ruling, 2026-11-15, adapted).** The Final ELF's DWARF describes the build the
gate checks, so its locals, their scopes and their order are the default. A local the DWARF does not list, or lists
in another scope or position, is accepted with a note in the function's header comment only when it has a meaning
of its own (not a carrier) and the DWARF could not record it (MWCC's DWARF drops locals the optimiser eliminates and
records no `const`/`volatile`). A deviation that is only a declaration moved to get the target's register numbering
is a `RULE-EXCEPTION` under "the bytes win": `// RULE-EXCEPTION: R30, <reason>` at the code, listed in
docs/exceptions.md; the function counts.

**Compound literals in C++ (user's ruling, 2026-11-15).** The compound literal in FMOD's
`MusicSettings::MusicSettings` (an MWCC extension in C++) is accepted with its comment: the line table puts the
copy and the `memcpy` on one line and names only `cprop`.

**Const-qualified reads (user's ruling, 2026-11-16).** MWCC's common-subexpression pass treats a read through a
const-qualified lvalue as its own expression, so the target reloads a value that is read once through a const
accessor and once through a plain one. Such a read is accepted where the module's own API supplies the const
accessor: a const macro (RenderWare's `RWPLUGINOFFSETCONST`), a const member function, a const parameter, or a ruled
accessor. A cast to const written at one site, with no such accessor, is a lever and the function stays open.

**Surviving source against a lever (user's ruling, 2026-11-16).** A respelling of surviving original source that a
lever search found, and that only stops the compiler reusing a value, is not adopted when the target's instructions
are equally the surviving text's own; the unit stays parked on the surviving text.

## Objective and scores

- The goal is an exact match for every function: identical instructions, constants and *ordered relocation
  targets*. Fuzzy and aggregate percentages are navigation only.
- If the project tracks per-function history, keep three numbers per function:
  - **current**: the score at the latest build;
  - **best**: the best score of the function's current source. It resets when the source changes;
  - **historical**: the best score ever, across all source revisions.

  `historical > best` means an earlier source matched better: a lost match to recover from version control
  before inventing anything new.
- A current-score dip in an *unchanged* function, caused by codegen shifting elsewhere in its translation unit,
  is not a regression.
- Masked bytes are not enough. A matching body that calls the wrong function, or names the wrong global, is a
  defect.

## Workflow

1. **Pick work** (`pick`, then `brief`). Choose the lowest-scoring or never-matched functions, lost matches, or a
   unit close to complete; prefer units whose SHSM counterpart is matched (reference item 4). Check existing notes
   and verdicts (source comments, history) first. `docs/toolchain.md` ("Libraries and sizes") gives the library
   layout of `.text`.
2. **Classify the gap** (`wall-identifier`; `wall`): referent, then inline/call set, then control flow, then
   register/schedule. Fix the earliest class that still differs. For an inline/call-set question, the DWARF of the
   Final ELF records inlined subroutines, and the Debug build shows what it kept out of line.
3. **Reconstruct** with `matcher` (an unstarted function with a matched twin starts from a mechanical `draft`);
   recover hidden helpers with `helper-recovery`. Use `permute` only for a diagnosed register/schedule residue, and
   only after compiler and linker tracing (`mwtrace`, `wdbg`) has failed to name the cause (user's ruling). Permuter
   output is never committed unless the resulting source passes the reader test; record each permuter use in
   `docs/exceptions.md`.
4. **Iterate** with `match <unit>` (`build/tools/match.exe`). Run `build` (`build/tools/configure.exe &&
   tools/bin/ninja.exe`) when a change spans units, for example a shared-header edit.
5. **Gate** (`gate`) before committing or merging. The gates must stay green.
6. **Stop.** Leave a complete body whose remaining difference is bounded by evidence (`eqcheck`) in a
   `NonMatching` unit, with a one-line reason in its header comment.

## The byte gate

A function is done when **the whole binary, linked with that function compiled from source, still hashes to the
target binary's hash**. Nothing else counts: not "looks equivalent", not a passing test, not a local diff of zero,
not a closeness score, not an agent's verdict. Every other signal is a filter feeding this gate. That is what makes
automation safe: a weak model or a buggy tool can waste time, but a wrong answer cannot land.

- **The gate has two states**, identical or failed; there is no third. It needs:
  - one hash contract per binary;
  - a build that links matched objects together with fallback bytes from the original for everything not yet
    matched;
  - a check that exits non-zero on any mismatch.

  Unmatched or non-matching source never enters the gated build.
- **Build it first.** A link made entirely from the original's bytes must reproduce the hash before progress is
  measured against it. (Done: the all-asm link of GORMITI passes; `build/tools/gate.exe` prints
  `GATE OK 1ee4a081a067879913c917b865980a2500067eb8 units=0 functions=0 (<s>s)` on it.)
- **What the gate is blind to, and the rule that covers each blind spot:**

| blind to | rule |
|---|---|
| **coverage**: the gate is green at 0%, because the fallback supplies the original bytes | report how much of the image came from source, counted from the link's own record of where each byte came from; keep a second, independent check (per-function match) and treat any disagreement between the two as a bug |
| **which hash** | the gate verifies that its contract belongs to the binary it builds, and that the configured original still has that hash |
| **whether the build ran**: a failed link leaves the old binary in place | delete the output first, and judge from the linker's and the build's exit codes, never from the file |
| **incremental state** | gate only from a clean rebuild into a fresh directory |
| **whether the body is source**: pasted assembly (`__asm`, emitted bytes) matches trivially | inline-asm bodies are "verbatim", never counted as matched source; audit them (functions that were assembly in the original are `ORIGINAL-ASM`, listed apart) |
| **whether the source is honest**: fake code (dummy locals, `volatile` carriers, offset casts) matches too | the rule checker (`rules`) runs over every matched function; [match] findings make it `MATCH-PENDING` |
| **what was committed**: a gate that substitutes drafts can destroy uncommitted work | commit matched work the moment it exists, and never gate on a dirty tree (other than tool-database churn) |

- **"Banked" is a printed line, not an intention.** Write "matched" or "banked" only from the gate's printed success
  line. A helper must refuse an empty work list. Count from the source, never from a ledger.
- **A red gate is a hash, not a diagnosis.** Turn it into a named symbol: attribute the differing bytes to the
  function and unit that hold them (`build/tools/gatecheck.exe attribute`), or substitute the one draft into a copy
  of its unit and read the compiler's first conflict or redefinition error.
- **Batch, then bisect.** One clean rebuild verifies a batch of drafts. On red, bisect, or drop the units the byte
  attribution names, so that one bad draft cannot sink the rest. When parallel drafters declare a shared callee
  differently, the failure is the clash, not either draft: normalise the declarations, gate one at a time, and re-gate.
- **A slow gate is a bug.** Measure it before you fear it; run builds in parallel, and give the expensive binary its
  own lane rather than excluding it. (A clean all-asm gate takes about 15 seconds.)

## Code rules

The full catalogue is the user-level `decomp-code-rules` skill (`references/rules.md`). Two laws apply always:

1. **The bytes win.** A change made for style must not change what the compiler emits. When a rule and the bytes
   disagree, keep the bytes and write `// RULE-EXCEPTION: <rule>, <reason the bytes give>` at the code.
2. **Identical bytes alone are not a match.** A function counts as matched only when its bytes match *and* it
   passes every **[match]** rule:
   - R1: each type declared once, in a shared header;
   - R2: each global declared once, as `extern` in a header, and defined in its owning unit;
   - R4: no fixed-offset casts, and no offset arithmetic on `this`;
   - R13: real vtables: every slot in the binary's vtable declared, none added (a slot of unknown purpose keeps
     a placeholder name);
   - R17: no fake code (probes, `volatile` carriers, dummy locals, steering blocks);
   - R18: no assembly bodies.

   A function that fails is `MATCH-PENDING`: keep its source, report it, and don't count it. A function the
   evidence shows was originally assembly is `ORIGINAL-ASM`, listed apart. Naming (R7) is **not** required for a
   match; placeholder names are open work.

**R18 and inline-assembly helpers (user's ruling, 2026-11-15).** A small inline helper whose body is hand-written
assembly (paired-single vector helpers, the SDK's `OSFastCast.h` casts and the like) is `ORIGINAL-ASM`: listed once,
by name and header path, in docs/exceptions.md, counted neither as matched nor as open. A function that calls or
inlines such a helper is not itself an R18 finding: its own body is C++ and it counts when it matches and passes the
other [match] rules. The helper must be a real unit of the original (the same instruction sequence at several call
sites, `fragments.exe in <function>` / `twins.exe`, or an inlined subroutine the DWARF names); a function-specific
assembly block wrapped in a helper to dodge R18 is still a fakematch. The checker reports R18 on the function whose
own body holds assembly (an `asm` function, an `asm { }` block, or a helper defined in the same file and called
once), and a header-level `asm` inline that is not listed as "helper not listed as ORIGINAL-ASM".

**Special-purpose register moves (user's ruling, 2026-11-16).** `asm` statements that only move a special-purpose
register (`mfspr`, `mtspr`; such a register has no C spelling) inside a function the DWARF shows to be C (it lists
the function's C locals, those the statements name among them) are not an R18 finding: the function counts when it
matches and passes the other [match] rules. The source models those locals under the DWARF's names, carries
`// ASM-HELPER: <registers>, <evidence>` at the function, and is listed in docs/exceptions.md (in SHSM:
RenderWare skinning's `_rpSkinBlendBodyP`, `_rpSkinBlendBodyPN`, GQR5 to GQR7). Any other instruction in such a block
is still R18.

Progress reports two numbers: **matched under the rules** (the headline) and **bytes matched**.

### Project profile

| item | this project |
|---|---|
| compiler dialect: what it accepts and rejects (R22) | CodeWarrior C/C++ for Wii (mwcceppc 4.3 build 145, `Wii/1.0`, from the SDK, HBM and Mobiclip banners; the DWARF producer `MW EABI PPC C-Compiler` carries no version). C99-ish C with `//` comments and mixed declarations, C++98 with templates. Accepts `asm` functions and `__declspec(section)`, `#pragma` controls. C++ exceptions are **off** for the game and middleware; only six units own `extab` (MSL C++ `ios`, `iostream`, `locale`, `msl_thread`, the runtime's `NMWException`, `Gecko_ExceptionPPC`) and need `-Cpp_exceptions on`. RTTI: PROVISIONAL `-RTTI off` (HBM `-RTTI on`), to check per library. 662 C++ and 180 C compile units. Per-library profiles: `docs/toolchain.md`. |
| naming-style table, one row per module (R8) | See "Naming and layout by module" below. |
| layout style: braces, indent, line limit, banners (R23, R32, R33) | Per module, below. Engine and game code default to the `style-defaults.md` Table 2 layout (id Tech 4) where no evidence exists. |
| placeholder patterns (R7) | `fn_[0-9A-F]{8}`, `lbl_[0-9A-F]{8}`, `unk_[0-9A-Fa-f]+`, `field_0x[0-9A-Fa-f]+`, plus dtk's `dtor_`, `sinit_`, `jumptable_`, `gap_`, `pad_` and `@stringBase` generated names. Most names here are real: the map and the DWARF name every function and most data. |
| evidence sources for names (R7) | The Final, Release and Debug ELFs' DWARF and link maps first; then the target's strings (FMOD `fmod_*.cpp`, RenderWare `rwID_*`, SDK banners, error messages); public Wii decomps (SDK/HBM/MSL/runtime/TRK); SHSM's matched source; RenderWare 3.7 SDK; FMOD Ex headers. See "Reference sources" above. |
| does the binary record source lines? | The gate target (the DOL) does not, but the Final ELF's DWARF line tables record the source line of every instruction of the DWARF-covered code: evidence for statement order, line breaks and inlining. Layout changes are [free] for the gate unless the unit uses `__LINE__`, `assert`, or `__FILE__`-style debug macros (FMOD passes source file names and `__LINE__` to its debug and allocator calls). Where the target's bytes embed a line number, the project form is `#line N` (see "Embedded line numbers"). |
| parking mechanism (exempt from R37) | dtk-template unit status in `configure.py`: `Object(NonMatching, ...)` (compiled, scored, not linked) versus `Object(Matching, ...)` (linked, gated); `Equivalent` for `--non-matching` builds. No `#ifdef NON_MATCHING` bodies in Matching units. |
| rules this project tightens or relaxes | **R17, SDK delay loops (user's ruling, 2026-10-18).** R17 accepts a `volatile` local used only as the counter of an empty-bodied busy-wait loop (the SDK's own delay idiom, e.g. zeldaret/tp's `volatile u32 a; for (a = 0; a < 1000; a++) {}` in `__VIInit`) when its declaration carries `// volatile: delay loop, <reference project and file>` and the same form appears in the public reference. The checker accepts exactly that shape: a plain scalar declared without an initialiser, every other use in the header of one `for (v = A; <test of v>; v++)` loop whose body is `{}` or `;`. **R17, `volatile` (user's ruling, 2026-11-15)** accepts two more shapes, and nothing wider. (a) A file-scope or global variable that the target reloads at every use and that is written from interrupt or callback context, with `// volatile: <evidence>` on its declaration (the RenderWare display-list tokens `_RwDlTokenCurrent`, `_RwDlTokenLastSeen`, written by the GX draw-sync token callback). (b) A local read only by a release-disabled assertion, as tp's `volatile u32 mail` in `__DSP_boot_task`: a scalar declared without an initialiser, assigned once by a statement that does not read it, every other use inside the arguments of a macro that compiles to nothing in release (`ASSERTMSG1`, `ASSERTLINE` and the like), its declaration carrying `// volatile: read by a release-disabled assertion, <reference project and file>`. Any other volatile local is still a carrier. |

### Naming and layout by module

The per-module evidence style follows the user's SHSM ruling (2026-10-17), with this game's DWARF and map as the
first source of names.

| module | names | layout |
|---|---|---|
| RVL SDK (`revolution/`), HBM, BTE, MSL C/C++, Metrowerks runtime (`Runtime.PPCEABI.H`), MetroTRK | The Nintendo and Metrowerks names (the map's symbols) and the unit layout used by existing public Wii decomps (`OSInit`, `__OSInitAlarm`, `DVDLowInit`, `GXInit`, `TRKInitializeNub`, `__destroy_global_chain`); file paths as in those decomps and SHSM (`revolution/os/OSAlarm.c`, `Runtime.PPCEABI.H/global_destructor_chain.c`), or the map's object paths (MSL, MetroTRK). | As in those decomps (C, K&R-ish braces, 4-space indent). |
| RenderWare Graphics 3.7 (`libs/Spirit/Graphics/`) | The DWARF's names, which follow the RW 3.7 SDK conventions, in C: `Rw` core (`RwFrameCreate`, `RwRaster`), `Rp` plugins (`RpClump`, `RpWorld`), `Rt` toolkits (`RtAnim`); `rwID_*` chunk constants; struct types as the DWARF and the SDK headers give them. | RW SDK source style (C). |
| FMOD Ex + Event system (`libs/FMOD/`) | The DWARF's names: `FMOD::` namespace, public classes (`FMOD::System`, `FMOD::Channel`, `FMOD::EventSystem`) wrapping internal `*I` classes (`SystemI`, `ChannelI`, `EventSystemI`); units at the DWARF's `libs/FMOD/src/fmod_*.cpp` paths. | FMOD source style (C++). |
| zlib, Bullet Physics, YanAI, FBXml | The DWARF's names and paths (`libs/ZLib/src/`, `libs/bullet/src/`, ...), which follow each library's own conventions. | Each library's own style. |
| Mobiclip (`libMobiclip`) | The map's symbols (prebuilt vendor library, no DWARF). | C++, Table 2 layout until evidence. |
| Climax engine and game code (`game/`) | The DWARF's names for classes, members, functions, parameters and locals, and its paths for units. Names the DWARF does not give (compiler-generated or stripped) use the `decomp-code-rules` `style-defaults.md` Table 2 fallback (`PascalCase` methods, `lowerCamel` members, `UPPER_SNAKE` constants), keeping the module's own prefixes (`C`-prefixed classes such as `CAnimBehaviour`, the `RWS::` namespace). | `style-defaults.md` Table 2 layout (id Tech 4 banners, K&R braces), until evidence says otherwise. |

**Debug-only assertions and warnings (user's rulings, 2026-10-23, 2026-11-15 and 2026-11-16).** A debug check
compiled out in release is written in the source where this game's Debug build (`GormitiDebug.elf`) shows it, and
only there. RenderWare's own `RWASSERT` is defined as a release no-op (`badebug.h`); the code carries
`// Debug build: assertion at this point (Gormiti Debug)` or a comment already in that form
(`/* Debug build: ... */`). The Climax engine's debug-warning macro `RWS_WARN( condition, text )` (SHSM's
`include/climax/Debug.h`, a release no-op named, name invented, after the debug stream `RWS::cdbg()` that the Debug
build writes to) is written only where the Debug build shows a file-and-line warning, with the comment
`// Debug build: warning at this point (Gormiti Debug)` and the text that build prints, spelling included. The case
extends to a parameter that only a compiled-out debug report reads: where the public reference's helper reports
through a parameter and the target's data proves the release source still read it (`__FUNCTION__` caller-name
literals the compiler emits only when the helper reads the parameter), the helper carries one `(void)parameter;`
statement at the report's place, with the comment `// Debug build: report at this point (<reference project and
file>)`.

## Matching rules that are easy to get wrong

- **Levers are disposable experiments.** Never keep probes, unused declarations, fake locals, `volatile`
  carriers, padding or distorted source to move a score. A trick that closes a gap is a clue to the real source
  (`decomp-code-rules`, Section F), not the answer.
- **A dip is not a rejection.** If a change moves codegen toward the target's shape, keep it and compose the next
  lever on top. The gate decides only what is committed.
- **Prefer original spellings.** An inline function or macro is more likely the original spelling than a
  hand-expanded body; prefer it as the base unless the evidence says otherwise. The DWARF's inlined-subroutine
  entries name the inlines a function used.
- **Trust surviving source.** Surviving original or lineage source is presumed authentic; record the decision
  to adopt it where the project keeps such decisions.
- **Bank exacts reached by experiment.** If unchanged source reaches exact under a disposable translation-unit
  experiment, record the exact state, then remove the experiment.
- **Keep every exact match, and count it honestly.** Keep a 100% match even when its source breaks a rule.
  - **A style rule the bytes defeat:** write a `RULE-EXCEPTION` at the code. The function counts.
  - **A [match] rule:** the function is `MATCH-PENDING`. Keep its source as the best-known state, and list it
    as open work.

  Record either case (function, rule, deviation) where the project keeps exceptions, and admit it through the
  gate's allow list.
- **Compiler version is a hypothesis** until ruled. `Wii/1.0` (4.3 build 145) is taken from the banners for the
  whole link; SHSM ruled its own FMOD the 4.2 series (`Wii/1.0a`), but its record suggests this game's FMOD is a 4.3
  build (`docs/toolchain.md`). Middleware may have been prebuilt with another CodeWarrior version; if a library
  resists matching with plausible source, try the neighbouring versions in `tools/compilers/Wii/` before distorting
  source (`build/tools/flagsweep.exe`).
  **MetroTRK compiler (user's ruling, 2026-11-28).** `TRK_Hollywood_Revolution` (`TRKLib` in `configure.py`) is
  built with `Wii/1.0a` (4.2 build 142): `targimpl`'s `TRKPPCAccessFPRegister` matches only under the 4.2
  compilers, and every other TRK unit is exact under both 4.2 and 4.3 (`docs/exceptions.md`, Runtime & MetroTRK).

## Source rules

- **One class, one definition**, in a shared header. No unit-local copies, layout views or placeholder shells.
- **Each function and global lives in its evidence-backed owner** unit and header (the DWARF's compile unit and
  declaration file). No scattered `extern`s and no macro aliases onto address names.
- **Access goes through typed members.** No raw offset casts, offset macros or offset arithmetic on `this`. Use named casts
  only at real boundaries. A cast is usually a symptom: retype the member until it disappears.
- **Unclear identity: chase the evidence** (DWARF, map, callers, storage, callees, mangling, vptr stores, offsets).
  If it is still unclear, leave an identity-TODO marker. Never fabricate.
- **Names are semantic.** No address-derived names, compiler ordinals or `local_10`-style names in finished
  code. Take names from evidence first: the DWARF, the map, error strings that start with a function name, assert
  text. A name you invent is marked as invented wherever the project records provenance. Follow the module's own
  naming style.
- **Readable by default.** Recovered source should read like the original team's code:
  - one local per meaning (R30);
  - named constants and flag groups (R11, R29);
  - documented structs (R27);
  - a header comment per function (R33);
  - the original's bugs kept and labelled, not fixed (R36).
- **Use the era's real headers** (RVL SDK, RenderWare 3.7, FMOD Ex) instead of hand-rolled declarations. Mirror
  the original precompiled-header or prelude structure when the evidence shows one (the DWARF file tables list the
  headers each unit included).
- **Typed enums for proven numeric domains.** Remember that retyping a parameter changes its mangled name.
- **Aggregates are proven from whole-object use** (`Vec`, `Mtx`, `RwV3d`, `RwMatrix`) and from the DWARF's types. Do
  not split one object into overlapping globals, and never model an interior address as separate storage: refine the
  owner.
- **Vtables are recovered mechanically:**
  - one vtable per polymorphic base;
  - inherited slots are not redeclared;
  - overrides are marked (a comment, or a repeated `virtual`, in C++98);
  - new slots are `virtual`;
  - there are never dummy virtuals: a padded vtable can truncate the real one and crash. A real slot of unknown
    purpose keeps a placeholder name.
- **No fake code**, storage, labels, aliases or padding to improve a score or the final layout.

## Data

- A datum gets a real definition under its `symbols.txt` name. Compiler-generated data (string pools, FP
  constants, dynamic initialisers) is recorded as such, not given an invented owner.
- Aggregate data percentages do not prove that `.data` and `.bss` are correct. The compiler and linker choose
  layout; a field read through a separately declared global gets its own storage, so a link of the source alone
  can behave differently even when every function matches.

## Tests and verification

- Matching work runs no test suites: comparing against the target is the verification, and the gate runs before
  commit or merge.
- Tooling changes run the touched tool's own CTest label (`ctest --preset tools -L <tool>` in `tools/c`, or
  `tools/build_c.cmd --test`).
- Do not add tests that re-check a function's bytes against the target; the build already does that.
- Claim "matched" or "banked" only from the tool's own printed result (see "The byte gate"), never from
  memory or a ledger.

## Repository hygiene

- Project tools are written in C (`tools/c`, built with `tools/build_c.cmd`); no Python tool is added. The game ID
  the tools use comes from the CMake cache variable `SHSM_GAME_ID` (default `GORMITI`) and the hash from
  `config/<id>/build.sha1`. The one-time importer that generated `symbols.txt` and `splits.txt` (`tools/setup/`,
  awk and shell) is interim, until it is ported to C.
- Tool inputs go in `config/`, generated output in an ignored `build/`, history in version control. Docs describe
  current usage and contracts only: no diaries, score snapshots or campaign logs.
- Never commit: `orig/` game files (only `orig/INVENTORY.md` and `.gitkeep` placeholders), the source archive and
  any disc image, `tools/compilers/`, `tools/bin/`, `tools/src/`, `build/`, or binary blobs.
- The public remote is `origin` (`github.com/lemiur/gormiti-decomp`, branch `main` only). Ask the user before
  pushing, and push nothing else (lane branches stay local); nothing about this project goes to SHSM's public
  repository. Commits use the GitHub noreply address set in this checkout's `user.email`.
- Source comments explain the code (`decomp-code-rules` R21):
  - markers;
  - ABI or codegen constraints;
  - explanations of unsafe seams;
  - `RULE-EXCEPTION`s;
  - function header banners and section banners in the project's style (R32, R33);
  - why a block exists;
  - the original's quirks (R36).

  No history, scores, dates or campaign notes.
- **Never run `git worktree remove` on a nested worktree whose directories are NTFS junctions into a parent
  checkout.** The removal follows the junctions and deletes their targets. Remove each junction first with
  `cmd /c rmdir <junction>`, which deletes only the link, then remove the worktree. `build/tools/slot.exe remove
  <slot>` performs that procedure (lane worktrees default to `<checkout>-wt/slotN` beside the checkout; `SHSM_WT_BASE` overrides the base).
- Preserve concurrent changes: stage only your own unit of work, and never commit build state. Commit messages
  name the change (`match: reconstruct CThing::Method`, `tools: verify relocation targets`) and end with
  `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
