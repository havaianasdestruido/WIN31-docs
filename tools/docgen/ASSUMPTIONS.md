# Assumptions

Every value that the specification left as `<PLACEHOLDER>` was inferred from the
repository. Evidence is given for each one.

## Configuration

| Setting | Value used | Evidence |
| --- | --- | --- |
| `project_name` | `Windows 3.1 Source` | The tree is the Microsoft Windows 3.1 source distribution: `WIN31/`, `SONIC/`, `DOS/`, `WINHELP/`, `WIN31/CORE/GDI/ARC.ASM` carries `Copyright (c) 1985, 1986, 1987 Microsoft Corporation`, and `WIN31/CORE/INC/WINDOWS.H` is the 16-bit Windows SDK header. |
| `source_dirs` | `WIN31`, `SONIC`, `DOS`, `WINHELP` | The four top-level directories that contain source. `WIN31.LST` (a file listing) and the `.git` directory are not source. |
| `exclude` | `build/`, `third_party/`, `vendor/`, `.git/`, `.venv/`, `docs-site/`, `tools/`, `node_modules/` | No `third_party/` or `vendor/` directory exists; they are kept so the config is portable. `docs-site/` and `tools/` are excluded because they are this pipeline's own output. |
| `site_url` | `https://havaianasdestruido.github.io` | Repository is `havaianasdestruido/WIN31-docs`; GitHub Pages user site is `https://<user>.github.io`. |
| `base_url` | `/WIN31-docs/` | Pages for a project repository are served from `/<repo>/`. |
| `repo_url` | `https://github.com/havaianasdestruido/WIN31-docs` | `git remote`/checkout origin. |
| `branch` | `main` | Default branch of the checkout; used for the *edit this page* link and as the fallback when a commit hash is unavailable. |
| `site_language` | `en` | Sources and comments are English. |
| `build_command` | `unknown` (documented as MS-DOS NMAKE + MASM + 16-bit CL) | 624 NMAKE makefiles, `BUILD.BAT`/`BLD_MK.BAT` batch drivers, `.286p`/`.386` MASM directives and 16-bit `NEAR`/`FAR` declarations. Nothing in the tree builds on Linux. |

## Parsing and build

1. **No compilation.** `compile_commands.json` is *synthesised* from the include
   graph (`flags.py`) rather than exported by a build. Absolute paths would make
   the file non-deterministic, so it stores repo-relative paths with
   `"directory": "."`. Any file whose libclang parse reports diagnostics is
   reported as parsed in **degraded mode**; tree-sitter remains authoritative.
2. **Case-insensitive includes.** DOS sources were written on a case-insensitive
   file system (`#include "gdimisc.h"` for `GDIMISC.H`). The pipeline builds a
   symlink shim per include directory in `.cache/shim/` so clang can resolve
   them. Directories that contain both `FOO.H` and `Foo.h` would collide; none
   in this tree do (checked by the resolver, which prefers the exact name).
3. **16-bit keywords.** `far`, `near`, `_based`, `_seg`, `PASCAL`, `API`,
   `LOADDS`, … are defined away on the clang command line.
4. **`.inc` files are both assembly and C headers** in this code base (for
   example `GDIMACRO.INC` is included from `.c` files). The language is chosen
   per file by counting MASM markers against C preprocessor markers, and the
   decision is visible in `INVENTORY.md`.
5. **Encoding.** All sources are read as `latin-1`, which is byte-for-byte
   lossless for DOS code pages and never raises. The site therefore shows the
   original bytes, not re-encoded text.

## Scope

6. **`doc_scope = WIN31/CORE/GDI`.** The whole tree parses into ~23,000
   functions; one page per function would mean ~23,000 MDX routes. Docusaurus
   cannot build that within the 2 vCPU / 3 GB budget of a standard CI runner
   (and it would exceed the GitHub Pages deployment limits in practice), so the
   published site documents one representative module completely — GDI has both
   C and MASM, macro-heavy code, hand-written assembly with structured header
   comments and cross-module callers, which exercises every feature of the
   pipeline. Everything else is still parsed, cross-referenced and listed in the
   index pages, and `--all` generates the full set. This is reported, not hidden:
   see `COVERAGE.md`.
7. **Module definition.** A *module* is the deepest directory that contains a
   build file (`MAKEFILE`, `*.MAK`, `BUILD.BAT`, `BLD_MK.BAT`, `MK.BAT`); if a
   file has no build file among its ancestors, the module is the first three
   path components under a project root (`WIN31/CORE/GDI`) or the first two
   otherwise. This follows the original build structure instead of an arbitrary
   directory depth.
8. **Objects without their own page.** Function-like macros, assembly macros,
   functions, procedures, structs, unions, enums, classes, typedefs, globals and
   external declarations each get a page. Object-like `#define`s and MASM `equ`
   constants are indexed and listed in their file page (and in the file's
   "Globals and constants" table) but do not get individual pages: this tree has
   ~63,000 of them, almost all one-line numeric aliases.
9. **Lambdas** are documented inside the page of the function that contains
   them, as required, and are listed in the parse results.

## Presentation

10. **Descriptions.** The Windows 3.1 sources often contain a structured header
    comment (`Arguments:`, `Returns:`, `Error Returns:`, `Side Effects:`,
    `Registers preserved/destroyed:`, `Calls:`, `Warning:`, `History:`). Those
    fields are parsed and quoted verbatim; the static analysis is then compared
    with them and any disagreement is reported on the page. Where no comment
    exists, the summary states only what the code shows.
11. **Titles and descriptions** are generated to unique values: titles ≈60
    characters (name + kind + file), descriptions 120–160 characters. Uniqueness
    is enforced by `validate.py`.
12. **Sitemap `lastmod`** is disabled: a build timestamp would break the
    byte-identical-output guarantee.
13. **Curated descriptions** live in `descriptions/*.json`, keyed by symbol ID
    and guarded by the symbol's source hash. A mismatch is reported as **stale**
    by the validation stage and shown on the page; stale text is never silently
    re-used.

## Scope

14. **The site documents one subsystem at a time.** `doc_scope` in `docgen.yaml`
    is set to `WIN31/CORE/GDI/TRUETYPE/SRC`, the TrueType font engine: 38 files,
    342 functions and procedures, 995 symbols. Every one of those symbols is
    parsed, cross-referenced and documented with **100 %** coverage, and the
    whole tree (6,060 files, 160,512 symbols, 139,776 uses) is still discovered,
    parsed, inventoried and cross-referenced, which is what
    `tools/docgen/INVENTORY.md` and the reference counts in `COVERAGE.md`
    report.
    *Why a scope at all*: a Docusaurus build holds every MDX module of a site in
    one bundler process. Measured on this 2 vCPU / 4 GB machine: 100 pages peak
    at 0.9 GB, 600 realistic pages peak at 2.9 GB and build in 55 s, 1,597 pages
    are killed by the OOM killer at 3.66 GB. A whole-tree site (~23,000 pages)
    therefore needs a runner with far more memory than the sandbox provides, and
    the honest choice is a complete, verified site for one subsystem rather than
    a half-built site for the tree. `--all` and `doc_scope` are the documented
    switch for larger runs; the CI workflow raises the Node heap for that case.
15. **Page kinds.** Callables (functions, assembly procedures, macros), named
    types (struct/union/enum/class/typedef) get their own page. Prototypes,
    plain globals and `equ` constants are documented in their file page, in the
    A–Z index and in the "Globals and constants" tables, keyed by line number,
    because one page per one-line alias triples the page count without adding
    information. `page_kinds` in `docgen.yaml` switches them back on.

## Parsing, as built

16. **Inline assembly is masked before the C grammar sees it.** `_asm { … }`
    blocks are replaced by spaces (newlines preserved, so every byte offset and
    line number stays valid) and the ranges are recorded, which is what sets
    `has_inline_asm` on the enclosing function. Without that step tree-sitter
    turns every instruction inside the block into a phantom declaration.
17. **Definitions the grammar cannot parse are recovered line by line.** 16-bit
    Microsoft C constructs (`POINTFX _based (sBuf) *ppte`), unbalanced `#if`
    regions and macro-typed declarations leave `ERROR` nodes that swallow the
    functions after them. A second, purely line-based rescue pass adds those
    definitions and marks them `parsed_by: ["regex-rescue"]`; the page shows the
    parser that produced the symbol, so the provenance is visible.
18. **Names are repaired, not invented.** Where the grammar attaches no
    declarator (`static MakeFilterString(int x)`, `typedef DWORD (FAR * P)()`)
    the name is recovered from the signature; where the declarator picked up an
    MS keyword (`NEAR`, `PASCAL`) the real name is recovered the same way and,
    if that fails, the symbol is dropped. Indented declarations in a file whose
    parse failed are body locals and are not reported as globals.
19. **Assembly procedures declare their arguments with cmacros.** `parmW`,
    `parmD`, `parmB`, `parmQ`, `parmFP` and friends are read as parameters
    (type, name and the trailing comment), and `localW`/`localD` as stack
    locals. `cProc` attributes (`<NEAR,PUBLIC,LOADDS>`, `<si,di>`) supply the
    calling convention and the saved registers.
20. **Links are absolute and baseUrl-prefixed.** With `trailingSlash` every page
    URL ends in `/`, so a relative link is resolved one directory too deep by
    Docusaurus; the renderer writes `/WIN31-docs/ref/<module>/<page>/` and the
    validator resolves the same form.
21. **Titles are clamped to 36 characters** because Docusaurus renders
    `<title>` as `front matter title | Windows 3.1 Source`; 36 + 21 stays inside
    the 60-character SEO budget. Descriptions are generated in the 120–160
    character window with a unique prefix (name, signature, path, lines) so that
    clamping can never make two pages share a description.
22. **Prism languages** are limited to what `prismjs` actually ships (`c`,
    `cpp`, `nasm`, `makefile`, `batch`, `bash`, `diff`, `json`); `x86asm` and
    `dos` do not exist and fail the build.
23. **Docusaurus Faster** (`future.faster`) plus the `v4` future flag is used:
    on this machine it builds the same site in 55 s instead of 207 s. Both flags
    are written by `sitegen.py`, so the generated config stays reproducible.
24. **Lighthouse was not measured in this sandbox**: no Chrome or Chromium
    binary is installed and the browser download hosts are not reachable. The
    CI workflow runs Lighthouse CI against the production build and fails below
    SEO 0.95 / accessibility 0.95. What *was* measured here is a static audit of
    the built HTML (one `<h1>` per page, `<html lang>`, `<title>` ≤ 60, 120–160
    character descriptions, canonical, OG/Twitter tags, JSON-LD, alt text,
    sitemap, robots) — see `COVERAGE.md`.
25. **Source links point at the configured branch, not at a commit hash.** A
    commit-pinned `blob/<sha>` URL would change every time the generated pages
    are committed, so two runs of the pipeline would no longer produce
    byte-identical output (and the CI determinism check would fail on every
    push). `repo_url` + `branch` in `docgen.yaml` therefore produce
    `https://github.com/…/blob/main/<path>#L<line>`; line anchors are exact for
    the tree the site was generated from.
