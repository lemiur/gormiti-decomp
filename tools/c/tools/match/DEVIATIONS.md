# match.exe: allowed differences from `python tools/match.py`

Proven equal to the retired Python `tools/match.py` by the differential harness, removed at retirement, commit 66ee84d3.

`build/tools/match.exe` (tools/c/tools/match) gives the Python's stdout, exit codes, stderr lines, `--json` documents,
state files (`build/tmp/match/state/*.json`, same keys, order, number formatting and CRLF line ends) and cache
entries (same keys: the two tools share the compile and listing cache). The shared library's own deviations are in
`tools/c/DEVIATIONS.md`.

## Deviations

- **D-M1 timings.** Every figure measured with a clock differs: the `compile/compare/total` seconds of the summary
  line and of `--json`, `COMPILE FAILED (N s)`, the `N s with -j N` of a multi-unit run, the top-level `seconds`
  of a multi-unit `--json` document, and the `time` field of a state file. The harness normalises them.
- **D-M2 cached flag.** Whether a compile came from the cache depends on which tool ran first (they share the
  cache): ` (cached)` in the summary line and `"cached"` in `--json` can differ between two otherwise identical
  runs. The harness normalises them.
- **D-M3 work directory names.** `--keep` keeps `build/tmp/match/work/<unit>-<random>`; the random part differs (as
  it does between two Python runs).
- **D-M4 threads for processes.** A multi-unit run analyses units on a thread pool of `min(-j, units)` threads
  (the Python used a process pool of that size); each unit's analysis runs on its own arena, freed once its result
  is copied. Results, their order and the output are the same.
- **D-M5 no tracebacks.** `--debug` prints no traceback (there is none); the error line and exit code are the
  Python's (shared-library deviation).

## Not ported

- The `hooks` / `workdir` test seams of `analyse_unit`.

## Post-retirement changes (after the Python tools were retired)

## D-match-asm-1. Assembly source units are left out
- Behaviour: a unit whose source is `src/<unit>.s` (`shsm_unit_is_asm`) is left out of the units the tool selects by status, library or change; named directly it fails with `unit <name> is an assembly source unit (...): assembled by binutils as, not compiled` (lib `D-shsm_units-1`).
- Reason: the user's ruling of 2026-11-14 allows `.s` source units (assembled by configure's binutils `as` rule); MWCC never compiles such a unit, so there is nothing to compile and compare.

## D-match-binding-1. Symbol binding is compared
- Behaviour: a function whose instructions and relocation targets match but whose symbol binding differs from retail's (the compiled object's ELF `STB_LOCAL`/`STB_GLOBAL`/`STB_WEAK`, against the `.fn name, <bind>` of the unit's split asm listing) has status `BINDING`, not `EXACT`; the record carries `"binding": "source global, target weak"` (also set on a `DIFF` whose binding differs), the function line ends with `(source global, target weak)`, the summary counts `N binding`, the unit is not matched and the exit status is 1.
- Reason: an inline virtual that retail has weak, defined out of line in source, compiled byte-exact and was reported `EXACT`, and the gate's link then failed with a multiply-defined vtable; a lost `static` (or a stray one) changes the link the same way.

## D-match-reloc-1. Relocation targets decide exactness on their own
- Behaviour: a function whose normalised rows all match (no edit, no positional difference, no branch mismatch) but which has a relocation target mismatch or an undecided (`unresolved`) target has status `RELOC`, not `DIFF` (a mismatch) or `EXACT` (an undecided target, which the Python counted exact); the record carries `"reloc": "source <compiled symbol>[+off], target <retail symbol>[+off][; N more]"`, the function line ends with that text in parentheses, the summary counts `N reloc`, the unit is not matched and the exit status is 1. `--diff` prints codecmp's reason under an undecided row (`unresolved: ...`).
- Reason: ordered relocation targets are part of an exact match (AGENTS.md); a call to a symbol the game does not have was reported `EXACT` with one unresolved target.
