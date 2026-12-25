---
title: "FD3FromDateSz function reference · WIN31-docs"
description: "FD3FromDateSz Format supported: mm-dd-yyyy (Slashes (/) may be used instead of dashes.) If the year Defined in WIN31/APPS/CALENDAR/CAL2.C lines 457 to 473 in"
keywords: ["FD3FromDateSz", "FD3FromDateSz", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fd3fromdatesz"
sidebar_label: "FD3FromDateSz"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FD3FromDateSz function reference \u00b7 WIN31-docs", "name": "FD3FromDateSz", "description": "FD3FromDateSz Format supported: mm-dd-yyyy (Slashes (/) may be used instead of dashes.) If the year Defined in WIN31/APPS/CALENDAR/CAL2.C lines 457 to 473 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fd3fromdatesz", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FD3FromDateSz", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fd3fromdatesz"}]}, {"@type": "SoftwareSourceCode", "name": "FD3FromDateSz", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L457-L473"}]}`}</script>
</Head>

# `FD3FromDateSz`

FD3FromDateSz Format supported: mm-dd-yyyy (Slashes (/) may be used instead of dashes.) If the year is in the range 0 through 99, it is assumed that the low order digits of 19yy have been specified.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L457-L473) |
| Line range | 457–473 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `9d7414ab59117970…` |
| Symbol ID | `FD3FromDateSz-f77bee2f` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L189), lines 189–189

## Signature

```c
BOOL PASCAL FD3FromDateSz (sz, pd3) char *sz; /* INPUT - ASCII date string. */ D3 *pd3; /* OUTPUT - converted date. Unchanged if we return FALSE. */
```

## Full definition

```c
BOOL PASCAL FD3FromDateSz (sz, pd3)
    char *sz;           /* INPUT - ASCII date string. */
    D3   *pd3;          /* OUTPUT - converted date.  Unchanged if
                           we return FALSE.
                         */
    {
    DOSDATE dd;
    int     iErr;

    if ((iErr = ParseDateString(&dd, sz)) == 0)
        {
        pd3->wMonth = dd.month - 1;
        pd3->wDay = dd.day - 1;
        pd3->wYear = dd.year - 1980;
        }
    return(iErr);
    }
```

## Description

FD3FromDateSz Format supported: mm-dd-yyyy (Slashes (/) may be used instead of dashes.) If the year is in the range 0 through 99, it is assumed that the low order digits of 19yy have been specified. ***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `sz` | Declared as `sz`. See the source comment above. |
| `pd3` | Declared as `pd3`. See the source comment above. |

### Returns

Returns a value of the declared type `BOOL`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `sz`, `pd3`, `pd3`, `sz`, `sz`, `sz`, `sz`, `pd3`, `pd3`, `sz`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FnDate | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L249) | 249 | call | confirmed |
| GetRangeOfDates | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L88) | 88 | call | confirmed |
| GetRangeOfDates | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L89) | 89 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L189) | 189 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 249
                         GetDlgItemText (hwnd, IDCN_TODATE, (LPSTR)szDate, CCHDASHDATE);

			 if ((iErr = FD3FromDateSz (szDate, &vd3To)) == 0)
			      EndDialog (hwnd, TRUE);
			 else
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 88
          CopySz (szDateTo, szDateFrom);

     if (FD3FromDateSz (szDateFrom, &d3From) == 0
      && FD3FromDateSz (szDateTo, &vd3To) == 0
      && (vdtFrom = DtFromPd3 (&d3From)) <= (vdtTo = DtFromPd3 (&vd3To)))
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 89

     if (FD3FromDateSz (szDateFrom, &d3From) == 0
      && FD3FromDateSz (szDateTo, &vd3To) == 0
      && (vdtFrom = DtFromPd3 (&d3From)) <= (vdtTo = DtFromPd3 (&vd3To)))
          {
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 189
char PASCAL     ChUpperCase (char);
BOOL PASCAL     FDigit (char);
BOOL PASCAL     FD3FromDateSz (char *, D3 *);
VOID PASCAL     GetD3FromDt (DT, D3 *);
VOID PASCAL     SetEcText(HWND, char *);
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
- [CopySz](/functions/calendar/copysz) (`WIN31/APPS/CALENDAR/CAL2.C:217`)
- [DispDate](/functions/calendar/dispdate) (`WIN31/APPS/CALENDAR/CAL2.C:228`)
- [GetDateDisp](/functions/calendar/getdatedisp) (`WIN31/APPS/CALENDAR/CAL2.C:266`)
- [FillBuf](/functions/calendar/fillbuf) (`WIN31/APPS/CALENDAR/CAL2.C:285`)
- [WordToASCII](/functions/calendar/wordtoascii) (`WIN31/APPS/CALENDAR/CAL2.C:302`)
- [GetDashDateSel](/functions/calendar/getdashdatesel) (`WIN31/APPS/CALENDAR/CAL2.C:340`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
