# Gormiti: The Lords of Nature! (Wii) decompilation

A matching decompilation of *Gormiti: The Lords of Nature!* for the Wii (Climax, 2010). The goal is C and C++
source that the original CodeWarrior compiler, with the original flags, turns into object code identical to the
shipped binary, function by function, and that a reader can understand.

Progress is measured, not estimated: [docs/progress.md](docs/progress.md) is regenerated from the build's objdiff
report at every merge and lists every function's status. Its headline is **matched under the rules**: functions whose
bytes match *and* whose source passes the project's honesty rules (no fake code, no assembly bodies, real types and
vtables). Exceptions are recorded in [docs/exceptions.md](docs/exceptions.md).

## What is in this repository

- `src/`, `include/`: reconstructed source, at the translation-unit paths the game's own debug information gives.
  The game (Climax engine) code, RenderWare Graphics 3.7, FMOD Ex and Event, Bullet Physics 2.74, zlib 1.2.3, and the
  RVL SDK, BTE, MSL, Metrowerks runtime and MetroTRK libraries it links.
- `config/GORMITI/`: decomp-toolkit configuration (`symbols.txt`, `splits.txt`, `config.yml`), the target hash and
  the score baseline.
- `configure.py`: the unit table (which units link from source), read by the project's own `configure.exe`.
- `tools/c/`: the project's tools, in C (build, match, gate, rule checker, ledger and more). `docs/tools.md` lists them.
- `docs/`: setup, toolchain profiles, progress and exceptions.

**Not included, and never committed:** any game file (ELF, DOL, link maps, disc image), the CodeWarrior compilers,
or other proprietary binaries. You need your own copies.

## Building

Windows, with CMake and Visual Studio 2022.

1. Put the game's `GormitiFinal.elf`, `GormitiRelease.elf` and `GormitiDebug.elf` in `orig/GORMITI/` and their link
   maps in `orig/GORMITI/MAP/` (expected sizes and hashes: [orig/INVENTORY.md](orig/INVENTORY.md)).
2. Put decomp-toolkit, ninja, objdiff-cli, sjiswrap and binutils in `tools/bin/`, and the CodeWarrior for Wii and
   GameCube compiler folders in `tools/compilers/` (tool versions and download links, compiler versions:
   [docs/toolchain.md](docs/toolchain.md)).
3. Derive the target: `tools/bin/dtk.exe elf2dol orig/GORMITI/GormitiFinal.elf orig/GORMITI/sys/main.dol`.
4. Build the tools and the game: `tools\build_c.cmd`, then `build/tools/configure.exe` and `tools/bin/ninja.exe`.
5. `build/tools/gate.exe` rebuilds from scratch and checks that the linked DOL hashes to
   `1ee4a081a067879913c917b865980a2500067eb8` ([docs/setup.md](docs/setup.md)).

Units marked `Matching` in `configure.py` are linked from source; every other unit links from decomp-toolkit's split
assembly, so the build always reproduces the original binary.

## Contributing

[AGENTS.md](AGENTS.md) is the working guide: the matching workflow, the byte gate, the code rules and the project's
rulings. A function counts as matched only when the whole binary, linked with it compiled from source, still hashes
to the target.

## Licence

The project's own work (reconstructed source, headers, configuration, tools and documentation) is released under
[CC0 1.0](LICENSE), except where a file states otherwise. Files that carry their own licence header keep it: the
Broadcom BTE stack (Apache 2.0), Bullet Physics and zlib (zlib licence), and the third-party code in
`tools/c/third_party/` (SQLite, Capstone, PCRE2, zlib-ng, each with its own licence file). Files reconstructed with
the help of another public project name it in a `// Reference:` comment.

This project is not affiliated with or endorsed by the game's publisher, developer or rights holders, or by
Nintendo. It contains no game data; *Gormiti* is a trademark of its owner.
