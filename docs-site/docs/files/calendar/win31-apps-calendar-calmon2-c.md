---
title: "CALMON2.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALMON2.C in the calendar module of WIN31-docs: 467 lines, C (tree-sitter), documenting 13 function definitions and prototypes"
keywords: ["CALMON2.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calmon2-c"
sidebar_label: "CALMON2.C"
---

# `WIN31/APPS/CALENDAR/CALMON2.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. ***** calmon2.c

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 467 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [FMonthPrev](/functions/calendar/fmonthprev) | function | 22–36 |
| [FMonthNext](/functions/calendar/fmonthnext) | function | 41–55 |
| [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) | function | 61–69 |
| [UpdateMonth](/functions/calendar/updatemonth) | function | 80–103 |
| [MouseSelectDay](/functions/calendar/mouseselectday) | function | 111–136 |
| [FScrollMonth](/functions/calendar/fscrollmonth) | function | 149–215 |
| [FHorizScrollMonth](/functions/calendar/fhorizscrollmonth) | function | 228–288 |
| [FCalKey](/functions/calendar/fcalkey) | function | 295–367 |
| [MoveSelCurMonth](/functions/calendar/moveselcurmonth) | function | 373–395 |
| [MoveSelNewMonth](/functions/calendar/moveselnewmonth) | function | 400–415 |
| [JumpDate](/functions/calendar/jumpdate) | function | 420–442 |
| [InvalidateMonth](/functions/calendar/invalidatemonth) | function | 447–450 |
| [FFetchTargetDate](/functions/calendar/ffetchtargetdate) | function | 455–467 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `PASCAL` | 80 | `VOID PASCAL` |
| `point` | 112 | `POINT point; /* Screen coordinates of mouse where click` |
| `fDblClk` | 115 | `BOOL fDblClk; /* TRUE for double click. */` |
| `code` | 150 | `int code;` |
| `posNew` | 151 | `WORD posNew;` |
| `code` | 229 | `int code;` |
| `posNew` | 230 | `WORD posNew;` |
| `hwnd` | 296 | `HWND hwnd;` |
| `kc` | 297 | `WORD kc; /* The virtual key code. */` |
| `lParam` | 298 | `LONG lParam;` |
| `wDaySel` | 374 | `WORD wDaySel; /* The new day to select. */` |
| `wDaySel` | 401 | `WORD wDaySel;` |
| `pd3` | 421 | `D3 *pd3;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
