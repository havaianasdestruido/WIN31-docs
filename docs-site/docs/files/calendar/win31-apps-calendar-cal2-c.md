---
title: "CAL2.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CAL2.C in the calendar module of WIN31-docs: 529 lines, C (tree-sitter+regex-fallback (merged)), documenting 19 function"
keywords: ["CAL2.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-cal2-c"
sidebar_label: "CAL2.C"
---

# `WIN31/APPS/CALENDAR/CAL2.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. ***** cal2.c

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 529 |
| Parse method | tree-sitter+regex-fallback (merged) |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [CalPaint](/functions/calendar/calpaint) | function | 31–96 |
| [DrawArrow](/functions/calendar/drawarrow) | function | 105–112 |
| [DrawArrowBorder](/functions/calendar/drawarrowborder) | function | 119–123 |
| [DispTime](/functions/calendar/disptime) | function | 132–147 |
| [GetTimeSz](/functions/calendar/gettimesz) | function | 153–196 |
| [ByteTo2Digs](/functions/calendar/byteto2digs) | function | 202–210 |
| [CopySz](/functions/calendar/copysz) | function | 217–223 |
| [DispDate](/functions/calendar/dispdate) | function | 228–257 |
| [GetDateDisp](/functions/calendar/getdatedisp) | function | 266–278 |
| [FillBuf](/functions/calendar/fillbuf) | function | 285–294 |
| [WordToASCII](/functions/calendar/wordtoascii) | function | 302–329 |
| [GetDashDateSel](/functions/calendar/getdashdatesel) | function | 340–357 |
| [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) | function | 374–390 |
| [SkipSpace](/functions/calendar/skipspace) | function | 396–401 |
| [FGetWord](/functions/calendar/fgetword) | function | 409–432 |
| [ChUpperCase](/functions/calendar/chuppercase) | function | 441–445 |
| [FD3FromDateSz](/functions/calendar/fd3fromdatesz) | function | 457–473 |
| [GetD3FromDt](/functions/calendar/getd3fromdt) | function | 480–517 |
| [SetEcText](/functions/calendar/setectext) | function | 522–528 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `vhDCTemp` | 25 | `HDC vhDCTemp;` |
| `no` | 101 | `are no` |
| `DrawArrow` | 101 | `longer required ******************** /**** DrawArrow ****/ VOID PASCAL DrawArrow (hbm, xco) HBITMAP hbm;` |
| `xco` | 107 | `int xco;` |
| `szDst` | 217 | `char * PASCAL CopySz (szDst, szSrc) char *szDst;` |
| `szSrc` | 219 | `char *szSrc;` |
| `PASCAL` | 228 | `VOID PASCAL` |
| `cb` | 287 | `int cb;` |
| `b` | 288 | `BYTE b;` |
| `WordToASCII` | 302 | `char * PASCAL WordToASCII (w, pch, fLeadZero) WORD w;` |
| `pch` | 304 | `char *pch;` |
| `fLeadZero` | 305 | `BOOL fLeadZero;` |
| `hwnd` | 32 | `HWND hwnd;` |
| `hDC` | 33 | `HDC hDC;` |
| `fErase` | 34 | `BOOL fErase;` |
| `hbm` | 106 | `HBITMAP hbm;` |
| `xco` | 120 | `int xco;` |
| `hDC` | 133 | `HDC hDC;` |
| `tm` | 154 | `TM tm; /* The time to convert. */` |
| `sz` | 155 | `char *sz; /* pointer to the buffer to receive the string -` |
| `b` | 203 | `BYTE b; /* The byte to convert from binary to ASCII. */` |
| `szDst` | 218 | `char *szDst;` |
| `hDC` | 229 | `HDC hDC;` |
| `pd3` | 230 | `D3 *pd3;` |
| `pd3` | 267 | `D3 *pd3;` |
| `sz` | 268 | `char *sz;` |
| `pb` | 286 | `BYTE *pb;` |
| `w` | 303 | `WORD w; /* Word to convert. */` |
| `sz` | 341 | `char *sz;` |
| `sz` | 375 | `char *sz; /* INPUT - ASCII time string. */` |
| `ptm` | 376 | `TM *ptm; /* OUTPUT - converted time - unchanged if we` |
| `psz` | 397 | `char **psz;` |
| `ppch` | 410 | `char **ppch;` |
| `pw` | 411 | `WORD *pw;` |
| `ch` | 442 | `char ch;` |
| `sz` | 458 | `char *sz; /* INPUT - ASCII date string. */` |
| `pd3` | 459 | `D3 *pd3; /* OUTPUT - converted date. Unchanged if` |
| `dt` | 481 | `DT dt;` |
| `pd3` | 482 | `D3 *pd3;` |
| `hwnd` | 523 | `HWND hwnd;` |
| `sz` | 524 | `char * sz;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
