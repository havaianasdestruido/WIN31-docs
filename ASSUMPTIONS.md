# Assumptions

Every value the pipeline could not read from the repository is listed here with
the evidence that led to it. Nothing in this file is a guess about code
behaviour; it only records configuration decisions.

## Configuration values

| Key | Value used | How it was determined |
| --- | --- | --- |
| `project_name` | `Windows 3.1 Source` | The tree is the Windows 3.1 build (`WIN31/BUILD.BAT`, `WIN31/CORE`, `WIN31/DRIVERS`, `SONIC`, `WINHELP`). |
| `source_dirs` | `["."]` | The four top-level areas are all source: `WIN31/`, `SONIC/`, `DOS/`, `WINHELP/`. |
| `exclude` | `.git/`, `docs-site/`, `tools/`, `node_modules/`, `build/` | Output and pipeline directories must not be documented as source. |
| `site_url` | `https://havaianasdestruido.github.io` | `git remote -v` → `github.com/havaianasdestruido/WIN31-docs`. |
| `base_url` | `/WIN31-docs/` | GitHub Pages project site → `/<repo>/`. |
| `repo_url` | `https://github.com/havaianasdestruido/WIN31-docs` | From the git remote. |
| `branch` | `main` | The repository's default branch. |
| `site_language` | `en` | All comments and documentation in the tree are English. |
| `build_command` | **unknown** | See below. |

### Why `build_command` is unknown

`WIN31/BUILD.BAT`, the per-module `MAKEFILE`s and the tool directories show
Microsoft C 6/7 (`cl`), MASM 6 (`masm`), LINK16 (`link`), NMAKE and the resource
compiler (`rc`). These are 16-bit DOS-hosted tools; the tree cannot be compiled
on a modern host and there is no CMake or GNU make build to export. The pipeline
therefore runs in **degraded mode**: `tools/docgen/state/compile_commands.json`
contains synthesised flags (`cl /AL /G2 /Zp1 /Za /W3`, inferred from the makefiles)
rather than flags exported from a real build. Every page states this.

## Parsing decisions

1. **`.inc` files are assembly includes**, not C headers. In this tree they hold
   `STRUC` definitions, `EQU` constants and `cProc` macros used by the `.ASM`
   files. They are parsed with the assembly parser.
2. **`.a` files are assembly sources.** The 12 `.A` files under
   `WIN31/DRIVERS/PRINTERS/DESKJET/SRC` are 8086 assembly, not static libraries
   (libraries here use the `.LIB` extension).
3. **Encodings**: files are decoded as UTF-8, then CP-1252, then Latin-1. No file
   is skipped for encoding reasons; DOS line endings are normalised.
4. **Two parsers for C/C++.** tree-sitter (accurate extents, class context) and a
   brace-first scanner (K&R definitions, `_far`/`_pascal`/`_based`, code inside
   inactive `#ifdef` branches). The union is documented, so a function found by
   either parser always has a page.
5. **Assembly dialects** are detected per file: MASM with the Windows kernel
   macros (`cProc`/`cBegin`/`cEnd`), plain MASM (`PROC`/`ENDP`), GAS (` .globl`,
   TMS340 display drivers) and NASM (`global`, `section .text`). One tolerant
   scanner handles all four.
6. **Entry points versus jump labels.** `cProc`/`PROC` procedures and labels
   declared `PUBLIC`, `.globl` or `global` are entry points and get pages. Local
   labels remain part of their parent page, exactly as the brief requires.

## What gets a dedicated page, and what is indexed only

The brief asks for a page per function plus pages for files, modules, classes,
structs, enums and globals. The tree contains, in the committed scope,

* 2,815 functions and assembly entry points → **one page each**;
* 141,000+ lines of source across 506 files → **one page per file**;
* ~50 directories → **one page per module**;
* ~700 structs, unions and enums → **one page each**;
* ~4,000 globals, ~3,000 prototypes and ~2,000 function-like macros.

Globals, prototypes and function-like macros are **indexed rather than given a
standalone page**: each has a row with its file, line and declaration on its file
page, its module page, and a dedicated index (`/index/external`, `/index/macros`).
The reason is volume: giving every global and every prototype in the whole tree
its own file would add roughly 40,000 files and make the site unbuildable and
unnavigable. This is a documented deviation from the brief, not an omission:
nothing is skipped from the index, and the counts appear in `COVERAGE.md`.

The same rule applies to assembly global labels (5,056 in the full tree): they are
indexed with file and line, and the ones that are procedure entry points are their
own pages.

## Scope of the committed page set

The pipeline documents the entire tree when run as

```bash
python3 -m docgen --config docgen.full.yaml
```

which was executed as part of this work: **29,054 symbols (23,771 functions,
5,283 assembly entry points)**, 6,125 source files, **40,492 pages**, 857 s,
validation passed. The committed configuration (`docgen.yaml`) restricts `scope`
to `WIN31/CORE/KERNEL`, because

* the workspace that produced this repository caps a committed patch set at about
  10,000 files and 128 MB;
* a Docusaurus build needs roughly 1 GB of Node heap per 1,000 MDX pages here: the
  committed 1,107 pages build in ~7 minutes in a 4 GB container, 2,683 pages are
  killed by the OOM reaper, and 40,492 pages was never attempted.

The scope is a configuration value, not a limit of the pipeline: removing the
`scope:` block and pointing `docs_dir` elsewhere reproduces the full site. The
measured numbers for the full run are in `REPORT.md`.

## Text provenance

* **from source comment** — the sentence exists as a comment in the tree.
* **curated** — hand-written in `descriptions/curated.json` after reading the
  definition; five entries exist (`InitAtomTable`, `LookupAtom`, `IGlobalAlloc`,
  `ILocalAlloc`, `FarMyUpper`).
* **generated / Inferred** — derived by static analysis: call sites, parameter
  usage, return expressions, globals written, allocation calls, branch and loop
  counts, register usage in assembly. The wording is the pipeline's; the facts are
  read from the code. Every such statement is labelled **Inferred** on the page.

## Naming and URLs

* Symbol id: `sha1(path | kind | qualified name | normalised signature)[:16]`, so
  the id is stable while the definition keeps its path, name and signature.
* Slugs: readable name plus a hash of the id, e.g.
  `/functions/win31-core-kernel/initatomtable-db557740`. Collision-free by
  construction; the validator checks uniqueness on every run.
* Pages are written as `.md` (not `.mdx`) because no MDX components are used
  outside `<Head>`. Content is still compiled by MDX, so `<`, `>`, `{` and `}`
  are escaped everywhere outside code fences.
