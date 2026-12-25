# WIN31-docs

Automated, function-level documentation for the **Windows 3.1 source tree** in
this repository (WIN31, SONIC, DOS, WINHELP — C, C++ and x86 assembly).

The documentation is not written by hand. A Python pipeline reads the tree,
indexes every function and assembly entry point, resolves the references
between them, derives descriptions from the code, and emits a Docusaurus site
with **one page per function**.

```bash
cd tools/docgen
python3 -m pip install -r requirements.txt
python3 -m docgen --config docgen.yaml          # generate + validate + reports
cd ../../docs-site
npm install && npm run build                    # build the site
```

## What is in this repository

| Path | Contents |
| --- | --- |
| `tools/docgen/` | The pipeline: parsers, cross-referencer, description store, page renderer, validator, unit tests, configuration |
| `docs-site/` | Docusaurus 3.10 site (TypeScript config, local search, Prism for C/C++/NASM, dark mode) |
| `docs-site/docs/` | Generated pages — never edit by hand |
| `.github/workflows/docs.yml` | CI: regenerate, test, validate, build, deploy to GitHub Pages |
| `INVENTORY.md` | Phase 1 inventory, regenerated on every run |
| `COVERAGE.md` | Coverage and validation numbers for the current page set |
| `ASSUMPTIONS.md` | Every value the pipeline had to infer, and why |
| `REPORT.md` | Final report: what was measured, what failed, what is limited |

## The generated reference

* **One page per function** — C functions, static and inline functions, methods,
  constructors, destructors, operators, templates and assembly procedures.
* **File, module and type pages** — every source file, every directory, and every
  struct, union, enum and class.
* **Indexes** — A–Z functions, modules, files, types, macros, external
  declarations.
* **Cross references** — every use site with a verified snippet, classified
  *confirmed* or *possible* (indirect dispatch).
* **Provenance** — text from a source comment, from a curated entry, or derived
  by analysis and labelled **Inferred**.

## Honest scope

The full tree contains **23,004 functions and assembly entry points**. This
workspace caps committed artifacts at roughly 10,000 files, so the pages that are
committed cover the core platform (`WIN31/CORE` + `SONIC`); `docgen.yaml` still
describes the whole tree and `REPORT.md` records the measured full-tree run. See
`ASSUMPTIONS.md` for the reasoning, and `COVERAGE.md` for the exact numbers of the
pages in the repository.

## License and provenance of the source

The C/assembly sources under `WIN31/`, `SONIC/`, `DOS/` and `WINHELP/` are
pre-existing files in this repository and are not modified by the pipeline. All
code shown in the generated pages is extracted from them verbatim.
