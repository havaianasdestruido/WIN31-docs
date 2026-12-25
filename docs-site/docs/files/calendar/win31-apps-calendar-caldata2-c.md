---
title: "CALDATA2.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALDATA2.C in the calendar module of WIN31-docs: 134 lines, C (tree-sitter), documenting 0 function definitions and prototypes"
keywords: ["CALDATA2.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-caldata2-c"
sidebar_label: "CALDATA2.C"
---

# `WIN31/APPS/CALENDAR/CALDATA2.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 134 |
| Parse method | tree-sitter |
| Degraded parse | no |
| Source | [WIN31/APPS/CALENDAR/CALDATA2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDATA2.C) |

## Functions and prototypes

No functions were detected in this file.

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `vrgsz` | 25 | `char *vrgsz [CSTRINGS+1];` |
| `vd3Sel` | 27 | `D3 vd3Sel;` |
| `vwDaySticky` | 28 | `WORD vwDaySticky;` |
| `vrgbMonth` | 30 | `int vrgbMonth [CBMONTHARRAY];` |
| `vcDaysMonth` | 32 | `int vcDaysMonth;` |
| `vcWeeksMonth` | 33 | `int vcWeeksMonth;` |
| `vwWeekdayFirst` | 34 | `WORD vwWeekdayFirst;` |
| `vrgxcoGrid` | 36 | `int vrgxcoGrid [8];` |
| `vrgycoGrid` | 37 | `int vrgycoGrid [7];` |
| `votqrPrev` | 39 | `WORD votqrPrev;` |
| `votqrCur` | 40 | `WORD votqrCur;` |
| `votqrNext` | 41 | `WORD votqrNext;` |
| `vidrCur` | 43 | `int vidrCur;` |
| `vrghlmDr` | 44 | `LOCALHANDLE vrghlmDr [CDR];` |
| `vhlmTdd` | 46 | `LOCALHANDLE vhlmTdd;` |
| `vcddAllocated` | 47 | `int vcddAllocated;` |
| `vcddUsed` | 48 | `int vcddUsed;` |
| `vdtFrom` | 51 | `DT vdtFrom;` |
| `vd3To` | 52 | `D3 vd3To;` |
| `vdtTo` | 53 | `DT vdtTo;` |
| `vitddFirst` | 54 | `int vitddFirst;` |
| `vitddMax` | 55 | `int vitddMax;` |
| `vhwndFocus` | 64 | `HWND vhwndFocus = (HWND)NULL;` |
| `hFile` | 68 | `int hFile[CFILE];` |
| `OFStruct` | 71 | `OFSTRUCT OFStruct [CFILE];` |
| `vfChangeFile` | 73 | `BOOL vfChangeFile = FALSE;` |
| `vobkEODChange` | 80 | `int vobkEODChange;` |
| `vszFileSpec` | 84 | `char vszFileSpec [CCHFILESPECMAX];` |
| `vszFilterSpec` | 85 | `char vszFilterSpec [CCHFILTERMAX];` |
| `vszCustFilterSpec` | 86 | `char vszCustFilterSpec [CCHFILTERMAX];` |
| `szLastDir` | 87 | `char szLastDir[120];` |
| `vfOriginalFile` | 90 | `BOOL vfOriginalFile;` |
| `vobkEODNew` | 93 | `int vobkEODNew;` |
| `vfDirty` | 97 | `BOOL vfDirty;` |
| `vrgbMagic` | 102 | `BYTE vrgbMagic [CBMAGIC] = \{ 'C' + 'r', 'A' + 'a', 'L' + 'd', 'E' + 'n', 'N' + 'e', 'D' + 'l', 'A' + 'a', 'R' + 'c' \};` |
| `vhDCMemory` | 114 | `HDC vhDCMemory = 0;` |
| `vhbmLeftArrow` | 115 | `HBITMAP vhbmLeftArrow = 0;` |
| `vhbmRightArrow` | 116 | `HBITMAP vhbmRightArrow = 0;` |
| `vhbmBell` | 117 | `HBITMAP vhbmBell = 0;` |
| `vxcoLeftArrowFirst` | 120 | `int vxcoLeftArrowFirst;` |
| `vxcoLeftArrowMax` | 121 | `int vxcoLeftArrowMax;` |
| `vxcoRightArrowFirst` | 122 | `int vxcoRightArrowFirst;` |
| `vxcoRightArrowMax` | 123 | `int vxcoRightArrowMax;` |
| `wMerge` | 127 | `unsigned wMerge;` |
| `vmScrollPos` | 129 | `int vmScrollPos=0;` |
| `vmScrollInc` | 130 | `int vmScrollInc=0;` |
| `vmScrollMax` | 131 | `int vmScrollMax=0;` |
| `hmScrollPos` | 132 | `int hmScrollPos=0;` |
| `hmScrollInc` | 133 | `int hmScrollInc=0;` |
| `hmScrollMax` | 134 | `int hmScrollMax=0;` |
| `wParam` | 58 | `activated via a WM_ACTIVATE with wParam == TRUE. When the` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
