---
title: "CALTDD.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALTDD.C in the calendar module of WIN31-docs: 287 lines, C (tree-sitter+regex-fallback (merged)), documenting 8 function"
keywords: ["CALTDD.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-caltdd-c"
sidebar_label: "CALTDD.C"
---

# `WIN31/APPS/CALENDAR/CALTDD.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 287 |
| Parse method | tree-sitter+regex-fallback (merged) |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [InitTdd](/functions/calendar/inittdd) | function | 34–39 |
| [FSearchTdd](/functions/calendar/fsearchtdd) | function | 48–115 |
| [FGrowTdd](/functions/calendar/fgrowtdd) | function | 122–167 |
| [ShrinkTdd](/functions/calendar/shrinktdd) | function | 172–202 |
| [BltByte](/functions/calendar/bltbyte) | function | 207–245 |
| [DeleteEmptyDd](/functions/calendar/deleteemptydd) | function | 255–269 |
| [TddLock](/functions/calendar/tddlock) | function | 274–278 |
| [TddUnlock](/functions/calendar/tddunlock) | function | 283–287 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `pbDst` | 210 | `BYTE *pbDst;` |
| `cb` | 211 | `WORD cb;` |
| `dt` | 50 | `DT dt; /* Input - Date to search for. */` |
| `pitdd` | 51 | `int *pitdd; /* Output - index of match or insertion point if no` |
| `itdd` | 124 | `int itdd; /* INPUT - Where the insertion occurs. */` |
| `cdd` | 125 | `int cdd; /* INPUT - How many DD to insert. */` |
| `itdd` | 174 | `int itdd; /* The index of the first DD to be deleted. */` |
| `cdd` | 175 | `int cdd; /* The number of DD to be deleted. */` |
| `pbSrc` | 209 | `BYTE *pbSrc;` |
| `itdd` | 257 | `int itdd;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `CDDMAX` | 24 | `512 /* Max number of DD in the tdd. */` |
| `CDDEXTRA` | 25 | `8 /* When grabbing more memory for the tdd,` |
