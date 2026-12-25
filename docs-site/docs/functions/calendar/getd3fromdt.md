---
title: "GetD3FromDt function reference · WIN31-docs"
description: "GetD3FromDt ****/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 480 to 517 in the calendar module of WIN31-docs. Signature VOID PASCAL GetD3FromDt (dt, pd3) DT"
keywords: ["GetD3FromDt", "GetD3FromDt", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/getd3fromdt"
sidebar_label: "GetD3FromDt"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetD3FromDt function reference \u00b7 WIN31-docs", "name": "GetD3FromDt", "description": "GetD3FromDt ****/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 480 to 517 in the calendar module of WIN31-docs. Signature VOID PASCAL GetD3FromDt (dt, pd3) DT", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getd3fromdt", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetD3FromDt", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getd3fromdt"}]}, {"@type": "SoftwareSourceCode", "name": "GetD3FromDt", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L480-L517"}]}`}</script>
</Head>

# `GetD3FromDt`

GetD3FromDt ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L480-L517) |
| Line range | 480–517 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `e252e9fab665b04f…` |
| Symbol ID | `GetD3FromDt-924a7a6b` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L190), lines 190–190

## Signature

```c
VOID PASCAL GetD3FromDt (dt, pd3) DT dt; D3 *pd3;
```

## Full definition

```c
VOID PASCAL GetD3FromDt (dt, pd3)
     DT   dt;
     D3   *pd3;
     {
     register int  cDaysYear;
     register int  i;
     int  cDaysMonth;

     /* See how many 4 year periods are in it (366 for leap year, 3 * 365
        for the next 3 years.
     */
     pd3 -> wYear = 4 * (dt / 1461);
     dt = dt % 1461;

     /* Account for the individual years.  Again, the first year is
       a leap year, the next two are normal (only two since we already
       divided by groups of 4 years).
     */
     cDaysYear = 366;
     while (dt >= cDaysYear)
          {
          dt -= cDaysYear;
          pd3 -> wYear++;
          cDaysYear = 365;
          }

     /* Subtract out days of each month.  Note that we add one
        to the count of days in the month for February in a leap year.
     */
     for (i = MONTHJAN; dt >= (cDaysMonth = vrgcDaysMonth [i] +
      (cDaysYear == 366 && i == MONTHFEB ? 1 : 0)); i++)
          dt -= cDaysMonth;

     pd3 -> wMonth = i;

     /* Whatever's left is the offset into the month. */
     pd3 -> wDay = dt;
     }
```

## Description

GetD3FromDt ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `dt` | Declared as `dt`. See the source comment above. |
| `pd3` | Declared as `pd3`. See the source comment above. |

### Returns

Returns a value of the declared type `VOID`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `pd3`, `pd3`, `pd3`, `dt`, `pd3`.
- Calls detected in the body (see Calls section): `cdaysmonth`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L228) | 228 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L248) | 248 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1154) | 1154 | call | confirmed |
| PrintHeading | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L572) | 572 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L190) | 190 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 228
                    if ((dt = DtFromPd3 (&vd3Sel)) != DTFIRST)
                         {
                         GetD3FromDt (--dt, &vd3To);
                         SwitchToDate (&vd3To);
                         }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 248
                    if ((dt = DtFromPd3 (&vd3Sel)) != DTLAST)
                         {
                         GetD3FromDt (++dt, &vd3To);
                         SwitchToDate (&vd3To);
                         }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1154
            }

        GetD3FromDt(pdd->dt, &d3First);
        TddUnlock();
        }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 572
	  vclnPrinted++;
	  /* Convert the date into an ASCII string. */
	  GetD3FromDt (dt, &d3);

	  FillBuf (vpchPrintBuf, viLeftMarginLen, ' '); /* pad margin space
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 190
BOOL PASCAL     FDigit (char);
BOOL PASCAL     FD3FromDateSz (char *, D3 *);
VOID PASCAL     GetD3FromDt (DT, D3 *);
VOID PASCAL     SetEcText(HWND, char *);

```

## Calls

- [CDaysMonth](/functions/calendar/cdaysmonth) — `int PASCAL CDaysMonth (pd3) D3 *pd3;`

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
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
