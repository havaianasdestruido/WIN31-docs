---
title: "FGetTmFromTimeSz function reference · WIN31-docs"
description: "FGetTmFromTimeSz The format for inputting the time is: [h]h[:mm][a|am|p|pm] In other words: - at Defined in WIN31/APPS/CALENDAR/CAL2.C lines 374 to 390 in the"
keywords: ["FGetTmFromTimeSz", "FGetTmFromTimeSz", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fgettmfromtimesz"
sidebar_label: "FGetTmFromTimeSz"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FGetTmFromTimeSz function reference \u00b7 WIN31-docs", "name": "FGetTmFromTimeSz", "description": "FGetTmFromTimeSz The format for inputting the time is: [h]h[:mm][a|am|p|pm] In other words: - at Defined in WIN31/APPS/CALENDAR/CAL2.C lines 374 to 390 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgettmfromtimesz", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FGetTmFromTimeSz", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgettmfromtimesz"}]}, {"@type": "SoftwareSourceCode", "name": "FGetTmFromTimeSz", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L374-L390"}]}`}</script>
</Head>

# `FGetTmFromTimeSz`

FGetTmFromTimeSz The format for inputting the time is: [h]h[:mm][a|am|p|pm] In other words: - at least one digit must be used to specify the hour (even if it's 0) - the minutes are optional but if…

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L374-L390) |
| Line range | 374–390 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `ded9a7e191eae7b3…` |
| Symbol ID | `FGetTmFromTimeSz-2019f4ba` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L184), lines 184–184

## Signature

```c
int PASCAL FGetTmFromTimeSz (sz, ptm) char *sz; /* INPUT - ASCII time string. */ TM *ptm; /* OUTPUT - converted time - unchanged if we return FALSE. */
```

## Full definition

```c
int  PASCAL FGetTmFromTimeSz (sz, ptm)
    char *sz;           /* INPUT - ASCII time string. */
    TM   *ptm;          /* OUTPUT - converted time - unchanged if we
                           return FALSE.
                         */
    {
    DOSTIME dt;
    int     iErr;

    if ((iErr = ParseTimeString(&dt, sz)) == 0)
        {
        *ptm = dt.hour * 60 + dt.minutes;
        return(TRUE);
        }

    return(iErr);
    }
```

## Description

FGetTmFromTimeSz The format for inputting the time is: [h]h[:mm][a|am|p|pm] In other words: - at least one digit must be used to specify the hour (even if it's 0) - the minutes are optional but if specified must be two digits preceded by a colon - the am/pm designation is optional and can be abbreviated by just a or p - The am/pm designation can use any combination of upper and lower case - If hours \> 12 then OK if pm specified, but error if am specified. - if hours == 0 then OK if am specified, but error if pm specified. - If 1 \<= hour \<= 12 then default to am if no am/pm specification. ***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `sz` | Declared as `sz`. See the source comment above. |
| `ptm` | Declared as `ptm`. See the source comment above. |

### Returns

Returns a value of the declared type `int`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `sz`, `sz`, `sz`, `sz`, `ptm`, `sz`, `dt`, `sz`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L439) | 439 | call | confirmed |
| FnDaySettings | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L569) | 569 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L184) | 184 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 439
			 GetDlgItemText (hwnd, IDCN_EDIT,
			  (LPSTR)szTime, CCHTIMESZ);
			 if ((iErr = FGetTmFromTimeSz (szTime, &vtmSpecial)) < 0)
			      {
			      /* Error in time - put up message box. */
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 569
			    an error in the time string).
			 */
			 if ((iErr = FGetTmFromTimeSz (szTime, &vtmStart)) < 0)
			      {
			      /* Error in time - put up message box. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 184
char * PASCAL   WordToASCII (WORD, char *, BOOL);
VOID PASCAL     GetDashDateSel (char *);
BOOL PASCAL     FGetTmFromTimeSz (char *, TM *);
VOID PASCAL     SkipSpace (char **);
BOOL PASCAL     FGetWord (char **, WORD *);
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
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
