---
title: "SetEcText function reference · WIN31-docs"
description: "Set text of an edit ctl and then place selection at end. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 522 to 528 in the calendar module of WIN31-docs."
keywords: ["SetEcText", "SetEcText", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/setectext"
sidebar_label: "SetEcText"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetEcText function reference \u00b7 WIN31-docs", "name": "SetEcText", "description": "Set text of an edit ctl and then place selection at end. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 522 to 528 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setectext", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SetEcText", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setectext"}]}, {"@type": "SoftwareSourceCode", "name": "SetEcText", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L522-L528"}]}`}</script>
</Head>

# `SetEcText`

Set text of an edit ctl and then place selection at end.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L522-L528) |
| Line range | 522–528 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `56da324c037c79c3…` |
| Symbol ID | `SetEcText-2c50e1e0` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L191), lines 191–191

## Signature

```c
VOID PASCAL SetEcText(hwnd, sz) HWND hwnd; char * sz;
```

## Full definition

```c
VOID PASCAL SetEcText(hwnd, sz)
     HWND    hwnd;
     char *  sz;
     {
     SendMessage (hwnd, WM_SETTEXT, 0, (LONG)(LPSTR)sz);
     SendMessage(hwnd, EM_SETSEL, 0, MAKELONG(32767,32767));
     }
```

## Description

Set text of an edit ctl and then place selection at end. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |
| `sz` | Declared as `sz`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hwnd`, `sz`, `sz`, `sz`, `sz`, `sz`, `hwnd`, `sz`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| DayMode | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L66) | 66 | call | confirmed |
| SetQdEc | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L754) | 754 | call | confirmed |
| SetNotesEc | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L430) | 430 | call | confirmed |
| PruneEcText | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L652) | 652 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L191) | 191 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 66
	  ReleaseDC (vhwnd2B, hDC);
	  /* Make the appointment description edit control visible. */
	  SetEcText(vhwnd3, "");

	  SetScrollRange (vhwnd2B, SB_HORZ, 0, 0, TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 754
	  pchQd = (char *)(pbTqr + otqr + CBQRHEAD);
     /*SendMessage (vhwnd3, WM_SETREDRAW, FALSE, 0L);*/
     SetEcText(vhwnd3, pchQd);
     /*SendMessage (vhwnd3, WM_SETREDRAW, TRUE, 0L);
     ValidateRect (vhwnd3, (LPRECT)NULL);*/
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 430
     if ((pdr = PdrLockCur ()) -> cbNotes != 0)
          szNotes = (char *)((BYTE *)pdr + CBDRHEAD);
     SetEcText(vhwnd2C, szNotes);
     DrUnlockCur ();

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 652
        to the large buffer on the stack).
     */
     SetEcText(vhwndFocus, rgbEcTextBuf);

     /* Tell the user the bad news. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 191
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
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
