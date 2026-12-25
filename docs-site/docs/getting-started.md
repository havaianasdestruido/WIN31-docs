---
title: "Getting started and build guide · WIN31-docs"
description: "How to explore this site and how the tree was built with Microsoft NMAKE and MS C 6.x, plus the Python pipeline that generated these pages."
keywords: ["build", "NMAKE", "MS C", "docgen", "getting started", "WIN31-docs"]
slug: "/getting-started"
sidebar_label: "Getting started"
sidebar_position: 2
---

# Getting started and build guide

## Exploring this site

Use the sidebar, the [A to Z index](/a-z-index), or local full-text search. Each function page links to its source file and line range on GitHub at the exact commit the documentation was generated from, lists every detected caller inside the documented modules, and shows a usage snippet from each call site.

## How the historic tree was built

There is no CMake here. Each component directory carries a Microsoft **NMAKE** `MAKEFILE` written for MS C 6.x in a DOS/Windows build environment. For example, the Calculator makefile compiles with flags recorded in `WIN31/APPS/CALC/MAKEFILE`:

```text
CFLAGS=cl -c -FPc -G2sw -W3 -AM -Oalps -Zp
```

That is 16-bit large-model MS C (`-AM`), with return-value optimization and packed structs — code modern clang/gcc cannot build, which is why this documentation was produced by parsing the sources directly rather than by compiling them. To build the original components you need the period DOS toolchain (MS C 6.x, MASM, NMAKE) and the directory layout described in `WIN31/SETENV.BAT` and `WIN31/BUILD.BAT`.

## Regenerating this documentation

The generator is a deterministic Python pipeline in `tools/docgen/` (standard library plus optional tree-sitter/libclang enrichment):

```bash
cd tools/docgen
python -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/python -m docgen --config docgen.yaml
.venv/bin/python -m docgen.validate --config docgen.yaml
.venv/bin/python -m unittest discover -s tests
```

Re-running on the same commit produces byte-identical output. Parsed-file counts, degraded-mode files (where modern libclang rejects 16-bit MS C), and known limitations are recorded in `COVERAGE.md` next to the pipeline.

## Building this site

```bash
cd docs-site
npm ci
npm run build
```

Broken internal links fail the build (`onBrokenLinks: 'throw'`). GitHub Actions regenerates, validates, tests, builds, and deploys the site to GitHub Pages on every push to `main`.
