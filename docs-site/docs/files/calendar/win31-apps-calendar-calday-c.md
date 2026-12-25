---
title: "CALDAY.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALDAY.C in the calendar module of WIN31-docs: 766 lines, C (tree-sitter), documenting 15 function definitions and prototypes"
keywords: ["CALDAY.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calday-c"
sidebar_label: "CALDAY.C"
---

# `WIN31/APPS/CALENDAR/CALDAY.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 766 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [DayMode](/functions/calendar/daymode) | function | 31–86 |
| [SwitchToDate](/functions/calendar/switchtodate) | function | 93–141 |
| [DayPaint](/functions/calendar/daypaint) | function | 146–230 |
| [FillTld](/functions/calendar/filltld) | function | 235–276 |
| [ScrollDownTld](/functions/calendar/scrolldowntld) | function | 284–291 |
| [ScrollUpTld](/functions/calendar/scrolluptld) | function | 299–306 |
| [FGetNextLd](/functions/calendar/fgetnextld) | function | 311–336 |
| [FGetPrevLd](/functions/calendar/fgetprevld) | function | 341–371 |
| [FScrollDay](/functions/calendar/fscrollday) | function | 376–431 |
| [ScrollDownDay](/functions/calendar/scrolldownday) | function | 438–544 |
| [ScrollUpDay](/functions/calendar/scrollupday) | function | 549–663 |
| [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) | function | 668–685 |
| [YcoFromLn](/functions/calendar/ycofromln) | function | 690–696 |
| [LnFromYco](/functions/calendar/lnfromyco) | function | 701–707 |
| [SetQdEc](/functions/calendar/setqdec) | function | 714–766 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `wID` | 25 | `WORD wID;` |
| `vfUpdate` | 27 | `BOOL vfUpdate = TRUE;` |
| `PASCAL` | 438 | `VOID PASCAL` |
| `PASCAL` | 549 | `VOID PASCAL` |
| `PASCAL` | 714 | `VOID PASCAL` |
| `pd3` | 33 | `D3 *pd3;` |
| `pd3` | 95 | `D3 *pd3;` |
| `hDC` | 148 | `HDC hDC;` |
| `tmFirst` | 237 | `TM tmFirst; /* The first appointment time to display. */` |
| `cld` | 286 | `int cld;` |
| `cld` | 301 | `int cld;` |
| `tm` | 313 | `TM tm;` |
| `pld` | 314 | `LD *pld;` |
| `tm` | 343 | `TM tm;` |
| `pld` | 344 | `LD *pld;` |
| `code` | 378 | `int code;` |
| `posNew` | 379 | `WORD posNew;` |
| `ctmNew` | 440 | `int ctmNew;` |
| `fScrollBar` | 441 | `BOOL fScrollBar;` |
| `fSizing` | 442 | `BOOL fSizing;` |
| `ctmNew` | 551 | `int ctmNew;` |
| `fScrollBar` | 552 | `BOOL fScrollBar;` |
| `ln` | 670 | `int ln;` |
| `ln` | 692 | `int ln;` |
| `yco` | 703 | `int yco;` |
| `ln` | 716 | `int ln;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `FIXEDFONTWIDTH` | 23 | `0` |
