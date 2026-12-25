---
title: "CAL.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CAL.C in the calendar module of WIN31-docs: 860 lines, C (tree-sitter+regex-fallback (merged)), documenting 9 function"
keywords: ["CAL.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-cal-c"
sidebar_label: "CAL.C"
---

# `WIN31/APPS/CALENDAR/CAL.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. cal.c

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 860 |
| Parse method | tree-sitter+regex-fallback (merged) |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| `IsDefaultPrinterStillValid` | prototype | 20–20 |
| [FCalSize](/functions/calendar/fcalsize) | function | 24–139 |
| [FileDragOpen](/functions/calendar/filedragopen) | function | 147–159 |
| [doDrop](/functions/calendar/dodrop) | function | 163–178 |
| [CalWndProc](/functions/calendar/calwndproc) | function | 183–438 |
| [XcoWnd1](/functions/calendar/xcownd1) | function | 628–645 |
| [YcoWnd1](/functions/calendar/ycownd1) | function | 652–667 |
| [CalSetFocus](/functions/calendar/calsetfocus) | function | 677–682 |
| [InitMenuItems](/functions/calendar/initmenuitems) | function | 687–769 |
| [CalWinIniChange](/functions/calendar/calwininichange) | function | 771–860 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `szComma` | 18 | `extern char szComma[];` |
| `FAR` | 20 | `BOOL FAR` |
| `PASCAL` | 677 | `VOID PASCAL` |
| `hwnd` | 25 | `HWND hwnd;` |
| `hwnd` | 184 | `HWND hwnd;` |
| `message` | 185 | `unsigned message;` |
| `wParam` | 186 | `WORD wParam;` |
| `lParam` | 187 | `LONG lParam;` |
| `hwnd` | 678 | `HWND hwnd;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
