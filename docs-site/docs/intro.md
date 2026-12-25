---
title: "WIN31-docs · Windows 3.1 API reference"
description: "Complete API reference for the historic Windows 3.1 and DOS source tree: every documented function with signature, full source, callers and callees."
keywords: ["WIN31-docs", "Windows 3.1", "DOS", "API reference", "MASM", "MS C"]
slug: "/"
sidebar_label: "Introduction"
sidebar_position: 1
---

# WIN31-docs API reference

This site is generated documentation for the historic **Windows 3.1 / DOS source tree** preserved in this repository: 16-bit Microsoft C and MASM sources for Windows 3.1 applications, the kernel and drivers, DOS device drivers, the SONIC multimedia stack, and WinHelp.

Every documented function gets its own page with its signature, full definition extracted verbatim from the source, parameters, return value, a *Used by* table, usage examples taken from the actual call sites, a *Calls* list, and related functions. File pages, module pages, an architecture overview, an A to Z index and a coverage report complete the site.

## Documented modules

The committed site documents two representative modules end to end (see the [coverage report](/coverage) for exactly what is and is not included):

- [CALC module](/modules/calc) — the Windows 3.1 Calculator (`WIN31/APPS/CALC`), pure 16-bit MS C.
- [CALENDAR module](/modules/calendar) — Windows Calendar (`WIN31/APPS/CALENDAR`), including its MASM library routines.

Start from the [A to Z index](/a-z-index), browse by [architecture](/architecture), or read [Getting started](/getting-started) for how the tree was built historically and how this documentation is regenerated.

## Reading a function page

- **Confirmed** references are direct calls found in the generated scope; **possible** references are indirect (address-taken, function-pointer registration, tail jumps, macro-mediated calls). The two are never mixed.
- Summaries marked **Inferred** are read from the signature and file header only — no descriptive comment precedes that definition in the source. Nothing on these pages invents behaviour that is not in the code, its comments, its callers, or its tests.
- "No references found" never means dead code: callers outside the documented scope and in compiled binaries are not counted.

## Repository scale

The full tree contains 6,058 C/H/ASM/INC source files totalling about 3.35 million lines (see the generated inventory in the repository). The parsers and generators in `tools/docgen/` are generic over the whole tree; the page-per-function output committed here covers the two modules above so the site stays buildable and reviewable.
