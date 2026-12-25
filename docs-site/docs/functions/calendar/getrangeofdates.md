---
title: "GetRangeOfDates function reference · WIN31-docs"
description: "GetRangeOfDates */ Defined in WIN31/APPS/CALENDAR/CALREM.C lines 74 to 112 in the calendar module of WIN31-docs. Signature VOID PASCAL GetRangeOfDates (hwnd)"
keywords: ["GetRangeOfDates", "GetRangeOfDates", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/getrangeofdates"
sidebar_label: "GetRangeOfDates"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetRangeOfDates function reference \u00b7 WIN31-docs", "name": "GetRangeOfDates", "description": "GetRangeOfDates */ Defined in WIN31/APPS/CALENDAR/CALREM.C lines 74 to 112 in the calendar module of WIN31-docs. Signature VOID PASCAL GetRangeOfDates (hwnd)", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getrangeofdates", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetRangeOfDates", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getrangeofdates"}]}, {"@type": "SoftwareSourceCode", "name": "GetRangeOfDates", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L74-L112"}]}`}</script>
</Head>

# `GetRangeOfDates`

GetRangeOfDates */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L74-L112) |
| Line range | 74–112 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `1225eb3dd8655013…` |
| Symbol ID | `GetRangeOfDates-cbfb4bf2` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L299), lines 299–299

## Signature

```c
VOID PASCAL GetRangeOfDates (hwnd) HWND hwnd;
```

## Full definition

```c
VOID PASCAL GetRangeOfDates (hwnd)

HWND hwnd;

     {

     char szDateFrom [CCHDASHDATE];
     char szDateTo [CCHDASHDATE];
     D3   d3From;

     GetDlgItemText (hwnd, IDCN_FROMDATE, (LPSTR)szDateFrom, CCHDASHDATE);
     if (GetDlgItemText (hwnd, IDCN_TODATE, (LPSTR)szDateTo, CCHDASHDATE) == 0)
          CopySz (szDateTo, szDateFrom);

     if (FD3FromDateSz (szDateFrom, &d3From) == 0
      && FD3FromDateSz (szDateTo, &vd3To) == 0
      && (vdtFrom = DtFromPd3 (&d3From)) <= (vdtTo = DtFromPd3 (&vd3To)))
          {
          /* Get the index of the first date in the range.  Note that if the
             date doesn't exist in the tdd, the index of the first date
             higher than it is returned.
          */
          FSearchTdd (vdtFrom, &vitddFirst);

          /* Get the index of the last date in the range + 1.  If an exact
             match is found, increment to get the one beyond the range.
           */
          if (FSearchTdd (vdtTo, &vitddMax))
               vitddMax++;

          EndDialog (hwnd, TRUE);
          }
     else
          {
          /* Error in date - put up message box. */
          AlertBox (vszBadDateRange,
           (char *)NULL, MB_APPLMODAL | MB_OK | MB_ICONASTERISK);
          }
     }
```

## Description

GetRangeOfDates */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `hwnd`, `message`, `hwnd`.
- Calls detected in the body (see Calls section): `copysz`, `fd3fromdatesz`, `dtfrompd3`, `fsearchtdd`, `alertbox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FnPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L121) | 121 | call | confirmed |
| FnRemove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L53) | 53 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L299) | 299 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 121
		    {
		    case IDOK:
			 GetRangeOfDates (hwnd);
			 /* line added to fix keyboard hanging when Calendar
			    is run under ver3.0 rel 1.11 */
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 53
                    {
                    case IDOK:
			 GetRangeOfDates (hwnd);
			 /* line added to fix keyboard hanging problem when
			    Calendar is run under ver 3.0 rel 1.11 */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 299
/* From calcmd2.c : */
BOOL FAR PASCAL FnSaveAs (HWND, unsigned, WORD, LONG);
VOID PASCAL     GetRangeOfDates (HWND);
BOOL FAR PASCAL FnDate (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnControls (HWND, unsigned, WORD, LONG);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [CopySz](/functions/calendar/copysz) — `char * PASCAL CopySz (szDst, szSrc) char *szDst; char *szSrc;`
- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) — `BOOL PASCAL FD3FromDateSz (sz, pd3) char *sz; /* INPUT - ASCII date string. */ D3 *pd3; /* OUTPUT - converted date. Unchanged if we return FALSE. */`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`

## Related

- [FnRemove](/functions/calendar/fnremove) (`WIN31/APPS/CALENDAR/CALREM.C:27`)
- [Remove](/functions/calendar/remove) (`WIN31/APPS/CALENDAR/CALREM.C:120`)
- [HourGlassOn](/functions/calendar/hourglasson) (`WIN31/APPS/CALENDAR/CALREM.C:220`)
- [HourGlassOff](/functions/calendar/hourglassoff) (`WIN31/APPS/CALENDAR/CALREM.C:237`)
