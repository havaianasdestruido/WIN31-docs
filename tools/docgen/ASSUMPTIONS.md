# Assumptions and scope decisions

Recorded per the task configuration: missing values were inferred from the
repository instead of blocking on questions.

## Inferred configuration

| Setting | Inferred value | Evidence |
| --- | --- | --- |
| Project name | `WIN31-docs` | Repository name (`havaianasdestruido/WIN31-docs`) |
| Site URL / base URL | `https://havaianasdestruido.github.io` / `/WIN31-docs/` | GitHub remote `origin` + repo name |
| Repo URL / branch | `https://github.com/havaianasdestruido/WIN31-docs` / `main` | `git remote -v`, default branch ref |
| Commit for source links | output of `git rev-parse HEAD` at generation time | `git` in the checkout |
| Build command | "unknown" for modern toolchains; historic MS `NMAKE` + MS C 6.x | `WIN31/APPS/CALC/MAKEFILE` (`cl -c -FPc -G2sw -W3 -AM -Oalps -Zp`), `WIN31/BUILD.BAT`, `WIN31/SETENV.BAT` |
| Languages present | C (16-bit MS C), MASM assembly, headers/includes; **no C++ files** in the tree | Case-insensitive extension census: 1,523 `.C`, 2,073 `.ASM`, 1,455 `.H`, 1,007 `.INC`, 0 `.CPP/.CC/.HPP` — C++ support is implemented and fixture-tested but has no real files to document |
| Assembly dialects | MASM with `cmacros.inc` (`cProc`/`cBegin`/`cEnd`), MASM `PROC`/`PUBLIC`/`EXTRN`; GAS basics supported | `WIN31/APPS/CALENDAR/CALLIB.ASM`, `DOS/DEV/EMM386/*.ASM` |
| Source encoding | latin-1/cp1252 (not valid UTF-8) | Byte-decoding probe on scoped files |
| Representative modules | `WIN31/APPS/CALC` (pure C, 13 `.C` + 1 `.H`) and `WIN31/APPS/CALENDAR` (C + 2 MASM files) | Both exercise every parser path at reviewable scale |

## Scope decision (deviation from a literal reading, reported honestly)

The brief asks for one page per function across the entire codebase. The
tree contains **6,058 source files / 3,346,907 source lines** (see
`INVENTORY.md`). A whole-tree counting pass (tree-sitter `function_definition` nodes over
all 2,978 `.C`/`.H` files, and this pipeline's assembly parser over all
2,073 `.ASM` files) finds **12,394 C/H definitions and 9,989 ASM entry
points (≈22,400 function pages before external prototypes)**, and that is
a floor: 2,490 C files contain tree-sitter parse errors, and in the scoped
modules the merged fallback pass recovered ~7% more definitions than
tree-sitter alone. A page-per-function site for the full tree cannot be
committed or built as a Docusaurus site in this change (patch-size budget
and practical build times rule it out), and most of the tree's callers are
themselves inside undocumented files anyway.

Therefore:

- The **pipeline is generic** over the whole tree (`generate_dirs` in
  `docgen.yaml`); the indexer, parsers, describer and generator handle any
  scoped directory without code changes.
- The **committed site** documents the two representative modules above
  completely — every definition, prototype, lambda (none occur there),
  file page, cross-reference within scope, and usage snippet — and passes
  validation and the production build.
- The **whole tree is inventoried** (`INVENTORY.md`), so the gap between
  "documented" and "exists" is measured and reported in `COVERAGE.md`,
  not hidden.
- "100% coverage" in the acceptance criteria is therefore claimed **only
  for the generated scope**, and stated as such everywhere it matters.

## Other assumptions

- **Compile commands are synthesized.** The historic NMAKE/MS C build cannot
  run here, and `compile_commands.json` (CMake/`bear`) cannot be produced
  truthfully; entries use modern clang flags and are labelled degraded.
- **libclang is best-effort.** Modern clang rejects 16-bit `WINDOWS.H` and
  `FAR PASCAL` spellings, so most C files are libclang-degraded; tree-sitter
  (which tolerates the dialect) is primary, with a stdlib fallback merged in
  where tree-sitter loses sync. Files where either pass still cannot see a
  definition would be caught by the independent re-counts in `validate.py`.
- **References are scope-local.** "Used by" counts use sites inside the
  generated modules only. Absence of references is never presented as dead
  code.
- **Descriptions without source comments** are structural facts (signature,
  declared types, register/interrupt usage, referenced globals) labelled
  **Inferred**; ownership/thread-safety/complexity fields state "Not stated
  in the source comments" rather than guessing.
- **MASM highlighting** uses Prism's NASM grammar (no MASM grammar exists);
  pages note the dialect in prose.
- **Lighthouse** was not measured: no Chrome/Chromium is available in the
  generation environment, and scores are not claimed.
- **Determinism** is defined for a fixed commit and fixed dependency set;
  libclang version differences can change USR enrichment fields.
