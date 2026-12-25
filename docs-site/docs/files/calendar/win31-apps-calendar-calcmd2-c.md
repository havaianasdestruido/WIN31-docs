---
title: "CALCMD2.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALCMD2.C in the calendar module of WIN31-docs: 937 lines, C (tree-sitter), documenting 15 function definitions and prototypes"
keywords: ["CALCMD2.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calcmd2-c"
sidebar_label: "CALCMD2.C"
---

# `WIN31/APPS/CALENDAR/CALCMD2.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. ***** calcmd2.c

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 937 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [CallSaveAsDialog](/functions/calendar/callsaveasdialog) | function | 28–77 |
| [FnPageSetup](/functions/calendar/fnpagesetup) | function | 91–150 |
| [CheckMarginNums](/functions/calendar/checkmarginnums) | function | 162–222 |
| [FnDate](/functions/calendar/fndate) | function | 225–274 |
| [FnControls](/functions/calendar/fncontrols) | function | 280–349 |
| [FnSpecialTime](/functions/calendar/fnspecialtime) | function | 356–510 |
| [FnDaySettings](/functions/calendar/fndaysettings) | function | 517–629 |
| [FnMarkDay](/functions/calendar/fnmarkday) | function | 641–709 |
| [AlertBox](/functions/calendar/alertbox) | function | 715–736 |
| [MergeStrings](/functions/calendar/mergestrings) | function | 743–789 |
| [AddDefExt](/functions/calendar/adddefext) | function | 795–808 |
| [CheckButtonEnable](/functions/calendar/checkbuttonenable) | function | 815–826 |
| [FCheckSave](/functions/calendar/fchecksave) | function | 833–875 |
| [RecordEdits](/functions/calendar/recordedits) | function | 885–893 |
| [DateTimeAlert](/functions/calendar/datetimealert) | function | 898–937 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `rgch` | 25 | `char rgch[256];` |
| `szFullPathName` | 26 | `char szFullPathName[120];` |
| `FAR` | 91 | `BOOL FAR` |
| `FAR` | 225 | `BOOL FAR` |
| `FAR` | 280 | `BOOL FAR` |
| `FAR` | 356 | `BOOL FAR` |
| `FAR` | 517 | `BOOL FAR` |
| `FAR` | 641 | `BOOL FAR` |
| `PASCAL` | 743 | `BOOL PASCAL` |
| `hwnd` | 92 | `HWND hwnd;` |
| `message` | 93 | `unsigned message;` |
| `wParam` | 94 | `WORD wParam;` |
| `lParam` | 95 | `LONG lParam;` |
| `hwnd` | 226 | `HWND hwnd;` |
| `message` | 227 | `unsigned message;` |
| `wParam` | 228 | `WORD wParam;` |
| `lParam` | 229 | `LONG lParam;` |
| `hwnd` | 281 | `HWND hwnd;` |
| `message` | 282 | `unsigned message;` |
| `wParam` | 283 | `WORD wParam;` |
| `lParam` | 284 | `LONG lParam;` |
| `hwnd` | 357 | `HWND hwnd;` |
| `message` | 358 | `unsigned message;` |
| `wParam` | 359 | `WORD wParam;` |
| `lParam` | 360 | `LONG lParam;` |
| `hwnd` | 518 | `HWND hwnd;` |
| `message` | 519 | `unsigned message;` |
| `wParam` | 520 | `WORD wParam;` |
| `lParam` | 521 | `LONG lParam;` |
| `hwnd` | 642 | `HWND hwnd;` |
| `message` | 643 | `unsigned message;` |
| `wParam` | 644 | `WORD wParam;` |
| `lParam` | 645 | `LONG lParam;` |
| `szText1` | 716 | `char *szText1;` |
| `szText2` | 717 | `char *szText2;` |
| `wStyle` | 718 | `WORD wStyle;` |
| `szSrc` | 744 | `char *szSrc;` |
| `szMerge` | 745 | `char *szMerge;` |
| `szDst` | 746 | `char *szDst;` |
| `sz` | 796 | `LPSTR sz;` |
| `hwnd` | 816 | `HWND hwnd;` |
| `idButton` | 817 | `int idButton;` |
| `message` | 818 | `unsigned message;` |
| `fSysModal` | 834 | `BOOL fSysModal;` |
| `fDate` | 899 | `BOOL fDate;` |
| `iErr` | 900 | `int iErr;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `ATTRDIR` | 20 | `0xC010 /* added for the revised SaveAs dialog */` |
