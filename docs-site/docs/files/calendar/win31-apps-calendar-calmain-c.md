---
title: "CALMAIN.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALMAIN.C in the calendar module of WIN31-docs: 434 lines, C (tree-sitter), documenting 6 function definitions and prototypes"
keywords: ["CALMAIN.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calmain-c"
sidebar_label: "CALMAIN.C"
---

# `WIN31/APPS/CALENDAR/CALMAIN.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. **** calmain.c - small segment containing main loop and caltimer stuff

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 434 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [WinMain](/functions/calendar/winmain) | function | 20–67 |
| [FKeyFiltered](/functions/calendar/fkeyfiltered) | function | 74–182 |
| [CalTimer](/functions/calendar/caltimer) | function | 187–316 |
| [AlarmCheck](/functions/calendar/alarmcheck) | function | 321–378 |
| [AddMinsToFt](/functions/calendar/addminstoft) | function | 383–403 |
| [CompareFt](/functions/calendar/compareft) | function | 413–434 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `FAR` | 74 | `BOOL FAR` |
| `FAR` | 187 | `VOID FAR` |
| `FAR` | 321 | `VOID FAR` |
| `FAR` | 383 | `VOID FAR` |
| `FAR` | 413 | `int FAR` |
| `lpszCmdLine` | 22 | `LPSTR lpszCmdLine;` |
| `cmdShow` | 23 | `int cmdShow;` |
| `pmsg` | 75 | `MSG *pmsg;` |
| `fAdjust` | 188 | `BOOL fAdjust;` |
| `pft` | 384 | `FT *pft;` |
| `pft1` | 414 | `FT *pft1;` |
| `pft2` | 415 | `FT *pft2;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
