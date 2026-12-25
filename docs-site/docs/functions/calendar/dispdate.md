---
title: "DispDate function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CAL2.C, lines 228–257. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 228 to 257 in the calendar module of WIN31-docs."
keywords: ["DispDate", "DispDate", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/dispdate"
sidebar_label: "DispDate"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DispDate function reference \u00b7 WIN31-docs", "name": "DispDate", "description": "Function defined in WIN31/APPS/CALENDAR/CAL2.C, lines 228\u2013257. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 228 to 257 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/dispdate", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DispDate", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/dispdate"}]}, {"@type": "SoftwareSourceCode", "name": "DispDate", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L228-L257"}]}`}</script>
</Head>

# `DispDate`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CAL2.C, lines 228–257.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L228-L257) |
| Line range | 228–257 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `4be9f79c69026906…` |
| Symbol ID | `DispDate-bb5f327c` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L179), lines 179–179

## Signature

```c
VOID PASCAL far DispDate (hDC, pd3) HDC hDC; D3 *pd3;
```

## Full definition

```c
VOID PASCAL far DispDate (hDC, pd3)
     HDC  hDC;
     D3   *pd3;
     {
     RECT   rc;
     HBRUSH hbr;

     char sz [CCHDATEDISP];

     /* Convert the current date into an ASCII string. */
     GetDateDisp (pd3, sz);

     /* Erase the background */
     GetClientRect(vhwnd2A, (LPRECT)&rc);
     rc.left = vxcoDate;
     if (hbr = CreateSolidBrush(GetSysColor(COLOR_WINDOW)))
         {
         FillRect(hDC, (LPRECT)&rc, hbr);
         DeleteObject(hbr);
         }
     else
         FillRect(hDC, (LPRECT)&rc, GetStockObject(WHITE_BRUSH));

     SetBkMode(hDC,TRANSPARENT);
     /*	Output the date. Use transparent mode so we don't erase the background
      * color.
      */
     TextOut (hDC, vxcoDate+2, vcyExtLead, (LPSTR)sz, lstrlen ((LPSTR)sz));
     SetBkMode(hDC,OPAQUE);
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hDC` | Declared in the signature as `hDC`. No further role is stated in the source comments. |
| `pd3` | Declared in the signature as `pd3`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `VOID PASCAL far`.

### Side effects

Not stated in the source comments; see the calls and globals referenced in the body (above).

### Memory ownership

Not stated in the source comments.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hDC`, `hDC`, `sz`, `hDC`, `pd3`, `pd3`, `sz`, `sz`, `sz`, `sz`, `pd3`, `pd3`, `sz`.
- Calls detected in the body (see Calls section): `getdatedisp`, `lstrlen`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L80) | 80 | call | confirmed |
| CalTimer | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L235) | 235 | call | confirmed |
| UpdateMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L100) | 100 | call | confirmed |
| MoveSelCurMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L388) | 388 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L179) | 179 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 80
	  pd3 = &vd3Sel;

          DispDate (hDC, pd3);
          return;
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 235
                     {
                     /* Display the new date. */
                     DispDate (hDC, &vd3Cur);

                     /* If the old or new date is in the
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 100

          hDC=CalGetDC(vhwnd2A);  /* Bug #7478: call CalGetDC, not GetDC */
          DispDate (hDC, &vd3To);
          ReleaseDC(vhwnd2A, hDC);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 388

          hDC=CalGetDC(vhwnd2A);  /* Bug #7478: call CalGetDC, not GetDC */
          DispDate (hDC, &vd3Sel);
          ReleaseDC(vhwnd2A, hDC);

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 179
VOID PASCAL     ByteTo2Digs (BYTE, char *);
char * PASCAL   CopySz (char *, char *);
VOID PASCAL far DispDate (HDC, D3 *);
VOID PASCAL     GetDateDisp (D3 *, char *);
BYTE * PASCAL   FillBuf (BYTE *, int, BYTE);
```

## Calls

- [GetDateDisp](/functions/calendar/getdatedisp) — `VOID PASCAL GetDateDisp (pd3, sz) D3 *pd3; char *sz;`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

- [CalPaint](/functions/calendar/calpaint) (`WIN31/APPS/CALENDAR/CAL2.C:31`)
- [DrawArrow](/functions/calendar/drawarrow) (`WIN31/APPS/CALENDAR/CAL2.C:105`)
- [DrawArrowBorder](/functions/calendar/drawarrowborder) (`WIN31/APPS/CALENDAR/CAL2.C:119`)
- [DispTime](/functions/calendar/disptime) (`WIN31/APPS/CALENDAR/CAL2.C:132`)
- [GetTimeSz](/functions/calendar/gettimesz) (`WIN31/APPS/CALENDAR/CAL2.C:153`)
- [ByteTo2Digs](/functions/calendar/byteto2digs) (`WIN31/APPS/CALENDAR/CAL2.C:202`)
- [CopySz](/functions/calendar/copysz) (`WIN31/APPS/CALENDAR/CAL2.C:217`)
- [GetDateDisp](/functions/calendar/getdatedisp) (`WIN31/APPS/CALENDAR/CAL2.C:266`)
- [FillBuf](/functions/calendar/fillbuf) (`WIN31/APPS/CALENDAR/CAL2.C:285`)
- [WordToASCII](/functions/calendar/wordtoascii) (`WIN31/APPS/CALENDAR/CAL2.C:302`)
- [GetDashDateSel](/functions/calendar/getdashdatesel) (`WIN31/APPS/CALENDAR/CAL2.C:340`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
