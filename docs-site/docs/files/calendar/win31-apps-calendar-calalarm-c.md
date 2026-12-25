---
title: "CALALARM.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALALARM.C in the calendar module of WIN31-docs: 527 lines, C (tree-sitter), documenting 8 function definitions and prototypes"
keywords: ["CALALARM.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calalarm-c"
sidebar_label: "CALALARM.C"
---

# `WIN31/APPS/CALENDAR/CALALARM.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 527 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [FAlarm](/functions/calendar/falarm) | function | 28–44 |
| [AlarmToggle](/functions/calendar/alarmtoggle) | function | 53–174 |
| [ProcessAlarms](/functions/calendar/processalarms) | function | 181–262 |
| [FnAckAlarms](/functions/calendar/fnackalarms) | function | 269–319 |
| [GetNextAlarm](/functions/calendar/getnextalarm) | function | 324–459 |
| [IdrFree](/functions/calendar/idrfree) | function | 464–488 |
| [ReadTempDr](/functions/calendar/readtempdr) | function | 493–515 |
| [StartStopFlash](/functions/calendar/startstopflash) | function | 520–527 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `PASCAL` | 181 | `VOID PASCAL` |
| `FAR` | 269 | `BOOL FAR` |
| `PASCAL` | 324 | `VOID PASCAL` |
| `PASCAL` | 520 | `VOID PASCAL` |
| `ln` | 30 | `int ln;` |
| `hwnd` | 271 | `HWND hwnd;` |
| `message` | 272 | `unsigned message;` |
| `wParam` | 273 | `WORD wParam;` |
| `lParam` | 274 | `LONG lParam;` |
| `pftStart` | 326 | `FT *pftStart; /* Start looking at alarms \>= this. */` |
| `pftStop` | 327 | `FT *pftStop; /* Stop when find alarm \>= this. If an alarm \>=` |
| `fDisk` | 330 | `BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE,` |
| `hwnd` | 333 | `HWND hwnd; /* If not null, use this handle to send the triggered` |
| `idr` | 495 | `int idr;` |
| `dl` | 496 | `DL dl;` |
| `fStart` | 522 | `BOOL fStart; /* FALSE means stop flashing, TRUE means start flashing. */` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
