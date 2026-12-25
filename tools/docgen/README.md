# docgen — C / C++ / Assembly → Docusaurus

`docgen` reads the Windows 3.1 source tree in this repository and generates a
complete, SEO-optimised Docusaurus site that documents it, one page per
function. It never modifies the sources: it only writes `tools/docgen/`,
`docs-site/` and the CI workflow.

## One command

```bash
python -m venv .venv && . .venv/bin/activate
pip install -r tools/docgen/requirements.txt

cd tools/docgen
python -m docgen --config docgen.yaml          # index → describe → render → site → validate → report
```

Then build the site:

```bash
cd ../../docs-site
npm ci
NODE_OPTIONS=--max-old-space-size=3072 npm run build   # static output in docs-site/build
npm run serve                                          # preview at http://localhost:3000
```

`NODE_OPTIONS` is not optional on a small machine: the build holds every page
in one process. The CI workflow raises it to 6 GB.

Useful flags:

| Flag | Effect |
| --- | --- |
| `--stage index` | discovery + parsing only (writes `.cache/index.json`, `INVENTORY.md`, `compile_commands.json`) |
| `--stage render` | rebuild pages from the cached index |
| `--all` | document every parsed file instead of the configured `doc_scope` (~23,000 pages) |
| `--scope WIN31/CORE/KERNEL` | document a different scope |
| `--jobs N` | parser worker processes |
| `--no-cache` | ignore the per-file parse cache |
| `--require-descriptions` | fail validation unless every function has a curated description |

## Stages

| Module | Phase | What it does |
| --- | --- | --- |
| `inventory.py` | 1 | file/line/language counts, dialects, `#ifdef` configurations, build systems → `INVENTORY.md` |
| `flags.py` | 1 | synthesises compiler flags, case-insensitive include shims, `compile_commands.json` |
| `lang/tsparse.py` | 2 | tree-sitter pass — authoritative structure, including code behind inactive `#ifdef`s |
| `lang/cparse.py` | 2 | libclang pass — USRs, real parameter types, macro-expanded call sites, inline asm |
| `lang/asmparse.py` | 2 | dialect-aware assembly parser (cmacros, `PROC/ENDP`, MASM macros, `PUBLIC`/`EXTRN`) |
| `index.py` | 2 | stable symbol IDs, prototype folding, module assignment, parse cache |
| `xref.py` | 3 | cross-references; every use is `confirmed` or `possible`, never mixed |
| `describe.py` | 4 | curated + evidence-derived prose, hash-guarded against the source |
| `render.py` | 5 | MDX pages: symbols, files, modules, indexes, guides |
| `sitegen.py` | 6 | Docusaurus config, sidebars, assets, SEO metadata |
| `validate.py` | 7 | independent function count, snippet re-verification, front matter, links, descriptions |
| `report.py` | 7 | `COVERAGE.md` |

## Guarantees

* **Deterministic** — sorted iteration everywhere, no timestamps, no absolute
  paths in output, page identity keyed on content hashes. Two runs on the same
  commit produce byte-identical pages.
* **Code is never retyped** — every snippet is read from disk at generation
  time, and `validate.py` re-reads the file and compares the snippet text with
  the cited line before the build is allowed to pass.
* **No invented behaviour** — prose either quotes an existing comment or states
  a parseable fact (a call, a return, a register write). Anything that is a
  judgement is labelled **Inferred**.
* **Nothing is skipped silently** — objects that are deliberately not given
  their own page (object-like `#define`s, `equ` constants) are listed in their
  file page, and `COVERAGE.md` states the scope and the counts.

## Configuration

`docgen.yaml` in this directory. Values that the specification leaves open were
inferred from the repository and are recorded in `ASSUMPTIONS.md`.

```yaml
source_dirs: ["WIN31", "SONIC", "DOS", "WINHELP"]
doc_scope:  ["WIN31/CORE/GDI/TRUETYPE/SRC"]     # per-symbol pages; everything else is
scope_label: "TrueType font engine (…/TRUETYPE/SRC)"  # parsed, indexed and cross-referenced
site_url:   "https://havaianasdestruido.github.io"
base_url:   "/WIN31-docs/"
```

The scope is a memory decision, not a parsing one: the pipeline always reads all
6,060 source files of the tree, so references into other subsystems are real
cross-references. Only the *pages* are scoped, because one Docusaurus build
keeps every MDX module of the site in one bundler process — measured here, 600
pages build in 55 s at 2.9 GB peak, 1,600 pages are killed at 3.66 GB. See
`ASSUMPTIONS.md` §14 and `COVERAGE.md`.

## Tests

```bash
python -m pytest docgen/tests -q      # parser unit tests against small C, C++ and ASM fixtures
python -m docgen --config docgen.yaml --stage validate
```

## Output layout

```
tools/docgen/
  docgen.yaml            configuration
  compile_commands.json  synthesised compilation database
  descriptions/*.json    curated descriptions (hash-guarded)
  INVENTORY.md           phase-1 inventory
  COVERAGE.md            measured coverage + known limitations
  .cache/                parse cache, symbol index, progress file (git-ignored)
docs-site/
  docs/                  generated MDX
  docusaurus.config.ts   generated (SEO, sitemap, search, Prism, Mermaid)
  sidebars.ts            generated
  package.json           pinned Docusaurus 3.10.2
```
