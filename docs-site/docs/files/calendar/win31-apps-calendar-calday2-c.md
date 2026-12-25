---
title: "CALDAY2.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALDAY2.C in the calendar module of WIN31-docs: 270 lines, C (tree-sitter), documenting 9 function definitions and prototypes"
keywords: ["CALDAY2.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calday2-c"
sidebar_label: "CALDAY2.C"
---

# `WIN31/APPS/CALENDAR/CALDAY2.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 270 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [SetDayScrollRange](/functions/calendar/setdayscrollrange) | function | 26–46 |
| [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) | function | 53–65 |
| [SetDayScrollPos](/functions/calendar/setdayscrollpos) | function | 70–84 |
| [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) | function | 91–102 |
| [ItmFromTm](/functions/calendar/itmfromtm) | function | 116–128 |
| [TmFromItm](/functions/calendar/tmfromitm) | function | 133–144 |
| [MapTmAndItm](/functions/calendar/maptmanditm) | function | 153–211 |
| [TmFromQr](/functions/calendar/tmfromqr) | function | 222–246 |
| [TmNextRegular](/functions/calendar/tmnextregular) | function | 253–270 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `ctm` | 55 | `int ctm; /* Can be negative or positive. */` |
| `itm` | 72 | `register int itm;` |
| `tmToMap` | 118 | `TM tmToMap;` |
| `itm` | 135 | `int itm;` |
| `ptmMap` | 155 | `TM *ptmMap;` |
| `pitmMap` | 156 | `int *pitmMap;` |
| `ppqrCur` | 224 | `QR **ppqrCur; /* Input - pqrCur points to the current QR.` |
| `pqrMax` | 228 | `QR *pqrMax;` |
| `tm` | 255 | `register TM tm;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
