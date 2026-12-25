# docgen — C/C++/Assembly → Docusaurus pipeline

Automated documentation pipeline for this repository's historic 16-bit MS C
and MASM sources. It inventories the whole tree, parses the configured
modules, indexes cross-references (C ↔ ASM included), merges per-symbol
descriptions, and generates a complete Docusaurus site with one page per
function.

## Commands

```bash
cd tools/docgen
python -m venv .venv && .venv/bin/pip install -r requirements.txt

# Generate (deterministic: same commit ⇒ byte-identical output)
.venv/bin/python -m docgen --config docgen.yaml

# Validate (exit 1 on any failure)
.venv/bin/python -m docgen.validate --config docgen.yaml

# Unit tests (C, C++ and ASM fixtures)
.venv/bin/python -m unittest discover -s tests -v
```

From the repository root, pass the config path instead:
`python -m docgen --config tools/docgen/docgen.yaml` with `PYTHONPATH=tools/docgen`.

## Layout

| Path | Purpose |
| --- | --- |
| `docgen.yaml` | Configuration: project, scope, URLs, exclusions, limitations |
| `docgen/__main__.py` | CLI orchestration (phases 1–6) |
| `docgen/inventory.py` | Whole-tree file/line counts → `INVENTORY.md` |
| `docgen/cparser.py` | C/C++ parsing: tree-sitter primary, regex/brace fallback, merged second pass |
| `docgen/asmparser.py` | MASM (`cProc`, `PROC`, `PUBLIC`, `EXTRN`) and GAS entry points; local labels separated |
| `docgen/clangpass.py` | Optional libclang enrichment (USRs); degraded files reported, never hidden |
| `docgen/indexer.py` | Call/reference indexing with confirmed/possible confidence |
| `docgen/describer.py` | `descriptions/*.json` merge (hash-keyed; stale entries regenerated) |
| `docgen/generator.py` | Function/file/module/A–Z/architecture/coverage page generation |
| `docgen/validate.py` | Independent re-counts, snippet/source match, front-matter, link and staleness checks |
| `descriptions/*.json` | Per-symbol descriptions keyed by symbol ID + source hash (hand edits preserved while the hash matches) |
| `index.json`, `compile_commands.json` | Machine-readable index and synthesized compile commands |
| `tests/` | Parser/indexer unit tests with C/C++/ASM fixtures |

## How parsing works on this codebase

- Extensions are matched **case-insensitively** (the tree uses `.C`, `.ASM`, `.INC`).
- Sources are read as latin-1 so line numbers stay exact (they are not valid UTF-8).
- Tree-sitter handles K&R definitions, `FAR PASCAL`, and inactive `#ifdef`
  branches textually. Where tree-sitter loses synchronisation on macro-heavy
  files, the brace-matching fallback pass merges in the definitions it can
  still see and the file is flagged degraded.
- libclang is run with synthesized flags when installed. Modern clang
  rejects most of this 16-bit MS C (the repo's own `WINDOWS.H`, `__based`
  pointers), so those files are reported as degraded in `COVERAGE.md` rather
  than silently skipped; tree-sitter results remain authoritative.
- The historic build (`NMAKE` + MS C 6.x per-directory `MAKEFILE`s) cannot
  run on modern Linux, so `compile_commands.json` is synthesized.

## Scope

`generate_dirs` in `docgen.yaml` selects the modules rendered into the
committed site (currently `WIN31/APPS/CALC` and `WIN31/APPS/CALENDAR`).
The inventory always covers the whole tree. Point `generate_dirs` at other
directories and re-run to document more of the tree — see `ASSUMPTIONS.md`
for why the full 6,058-file tree is not rendered into the committed site.

## Hard rules honoured

- Existing source files are never modified; generation writes only to
  `tools/docgen/`, `docs-site/docs/` (generated subtrees), and the CI workflow.
- Code on pages is extracted from disk by the script, never retyped.
- Uncertain descriptions are labelled **Inferred**; fields the source does
  not state say so explicitly.
- Credential-shaped assignments found in prose are redacted in page text and
  reported as a count in `COVERAGE.md` (values are never printed).
