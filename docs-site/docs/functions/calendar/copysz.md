---
title: "CopySz function reference · WIN31-docs"
description: "***/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 217 to 223 in the calendar module of WIN31-docs. Signature char * PASCAL CopySz (szDst, szSrc) char *szDst"
keywords: ["CopySz", "CopySz", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/copysz"
sidebar_label: "CopySz"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CopySz function reference \u00b7 WIN31-docs", "name": "CopySz", "description": "***/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 217 to 223 in the calendar module of WIN31-docs. Signature char * PASCAL CopySz (szDst, szSrc) char *szDst", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/copysz", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CopySz", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/copysz"}]}, {"@type": "SoftwareSourceCode", "name": "CopySz", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L217-L223"}]}`}</script>
</Head>

# `CopySz`

***/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L217-L223) |
| Line range | 217–223 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `50c6fadff19f2bf6…` |
| Symbol ID | `CopySz-1bda28ba` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L178), lines 178–178

## Signature

```c
char * PASCAL CopySz (szDst, szSrc) char *szDst; char *szSrc;
```

## Full definition

```c
char * PASCAL CopySz (szDst, szSrc)
     char *szDst;
     char *szSrc;
     {
     while ((*szDst++ = *szSrc++) != '\0');
     return (szDst - 1);
     }
```

## Description

***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `szDst` | Declared as `szDst`. See the source comment above. |
| `szSrc` | Declared as `szSrc`. See the source comment above. |

### Returns

Returns a value of the declared type `char * PASCAL`.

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

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Global(s) declared for this file referenced by name in the body: `szDst`, `szSrc`, `PASCAL`, `szDst`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetTimeSz | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L168) | 168 | call | confirmed |
| GetTimeSz | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L174) | 174 | call | confirmed |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L437) | 437 | call | confirmed |
| SetTitle | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L812) | 812 | call | confirmed |
| SetTitle | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L831) | 831 | call | confirmed |
| SetTitle | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L837) | 837 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L428) | 428 | call | confirmed |
| GetRangeOfDates | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L86) | 86 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L113) | 113 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L178) | 178 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 168

     /* Put in the boiler plate. */
     CopySz (sz + 2, ":    ");

     wHour = tm / 60;
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 174
     if (!vfHour24)
          {
          CopySz (sz + 5, "am");
          if (wHour > 11)
               {
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 437
                              cch = GetTimeSz(pqr -> tm, rgchAlarm);
                              rgchAlarm[cch] = ' ';
                              CopySz(&rgchAlarm[cch + 1], pqr -> qd);
                              if (SendDlgItemMessage (hwnd, IDCN_LISTBOX,
                               LB_ADDSTRING, (WORD)0, (LONG)(LPSTR)rgchAlarm)
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 812
#if 0
     /* This is either untitled or the name of the current calendar file. */
     CopySz (vszFileSpec, sz);
/*   #else */
     /* make vszFileSpec always hold an ANSI name.  this is the only
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 831

     else
        CopySz (vszFileSpec, sz);


```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 837
        and tell Windows about it.
     */
     CopySz (CopySz (szWindowText, vszCalendarDash), PFileInPath (vszFileSpec));
     SetWindowText (vhwnd0, (LPSTR)szWindowText);
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 428
	       *pchTemp = '\0';
	       if (pqr -> cb > CBQRHEAD)
		    CopySz (pchTemp, (char *)((BYTE *)pqr + CBQRHEAD));


```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 86
     GetDlgItemText (hwnd, IDCN_FROMDATE, (LPSTR)szDateFrom, CCHDASHDATE);
     if (GetDlgItemText (hwnd, IDCN_TODATE, (LPSTR)szDateTo, CCHDASHDATE) == 0)
          CopySz (szDateTo, szDateFrom);

     if (FD3FromDateSz (szDateFrom, &d3From) == 0
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 113
          {
          cchqdOld = ((QR *)(pb + otqr)) -> cb - CBQRHEAD - 1;
          CopySz (szqdOld, (char *)(pb + otqr + CBQRHEAD));
          }
     fSame = cchqdOld == cchqdNew
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 178
int  PASCAL     GetTimeSz (TM, char *);
VOID PASCAL     ByteTo2Digs (BYTE, char *);
char * PASCAL   CopySz (char *, char *);
VOID PASCAL far DispDate (HDC, D3 *);
VOID PASCAL     GetDateDisp (D3 *, char *);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CalPaint](/functions/calendar/calpaint) (`WIN31/APPS/CALENDAR/CAL2.C:31`)
- [DrawArrow](/functions/calendar/drawarrow) (`WIN31/APPS/CALENDAR/CAL2.C:105`)
- [DrawArrowBorder](/functions/calendar/drawarrowborder) (`WIN31/APPS/CALENDAR/CAL2.C:119`)
- [DispTime](/functions/calendar/disptime) (`WIN31/APPS/CALENDAR/CAL2.C:132`)
- [GetTimeSz](/functions/calendar/gettimesz) (`WIN31/APPS/CALENDAR/CAL2.C:153`)
- [ByteTo2Digs](/functions/calendar/byteto2digs) (`WIN31/APPS/CALENDAR/CAL2.C:202`)
- [DispDate](/functions/calendar/dispdate) (`WIN31/APPS/CALENDAR/CAL2.C:228`)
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
