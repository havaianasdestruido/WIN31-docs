---
title: "CALMONTH.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALMONTH.C in the calendar module of WIN31-docs: 625 lines, C (tree-sitter), documenting 15 function definitions and prototypes"
keywords: ["CALMONTH.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calmonth-c"
sidebar_label: "CALMONTH.C"
---

# `WIN31/APPS/CALENDAR/CALMONTH.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. ***** calmonth.c

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 625 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [GetWeekday](/functions/calendar/getweekday) | function | 22–27 |
| [CDaysMonth](/functions/calendar/cdaysmonth) | function | 36–49 |
| [SetUpMonth](/functions/calendar/setupmonth) | function | 61–99 |
| [BuildMonthGrid](/functions/calendar/buildmonthgrid) | function | 105–154 |
| [PaintMonthGrid](/functions/calendar/paintmonthgrid) | function | 161–180 |
| [PaintMonth](/functions/calendar/paintmonth) | function | 186–306 |
| [DrawMark](/functions/calendar/drawmark) | function | 333–389 |
| [ShowToday](/functions/calendar/showtoday) | function | 394–402 |
| [InvertDay](/functions/calendar/invertday) | function | 408–418 |
| [PositionCaret](/functions/calendar/positioncaret) | function | 425–439 |
| [MapDayToRect](/functions/calendar/mapdaytorect) | function | 445–467 |
| [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) | function | 474–498 |
| [DtFromPd3](/functions/calendar/dtfrompd3) | function | 505–532 |
| [GetMarkedDays](/functions/calendar/getmarkeddays) | function | 540–573 |
| [MonthMode](/functions/calendar/monthmode) | function | 580–625 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `PASCAL` | 505 | `DT PASCAL` |
| `pd3` | 23 | `D3 *pd3;` |
| `pd3` | 37 | `D3 *pd3;` |
| `hDC` | 162 | `HDC hDC;` |
| `hDC` | 187 | `HDC hDC;` |
| `hDC` | 334 | `HDC hDC;` |
| `xcoBox` | 335 | `int xcoBox;` |
| `ycoText` | 336 | `int ycoText;` |
| `dx` | 337 | `int dx;` |
| `MarkedBits` | 338 | `int MarkedBits;` |
| `hDC` | 395 | `HDC hDC;` |
| `xcoBox` | 396 | `int xcoBox;` |
| `ycoText` | 397 | `int ycoText;` |
| `dx` | 398 | `int dx;` |
| `hDC` | 409 | `HDC hDC;` |
| `wDay` | 410 | `WORD wDay;` |
| `wDay` | 446 | `WORD wDay;` |
| `prect` | 447 | `RECT *prect;` |
| `co` | 475 | `int co; /* INPUT - the coordinate to map. */` |
| `pco` | 476 | `int *pco; /* INPUT - Coordinates of the grid. */` |
| `cco` | 477 | `int cco; /* INPUT - Count of coordinates in the grid. */` |
| `pico` | 478 | `int *pico; /* OUTPUT - the index of the grid coordinate. */` |
| `pd3` | 506 | `D3 *pd3;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
