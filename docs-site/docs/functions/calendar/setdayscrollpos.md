---
title: "SetDayScrollPos function reference · WIN31-docs"
description: "SetDayScrollPos - position the thumb. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 70 to 84 in the calendar module of WIN31-docs."
keywords: ["SetDayScrollPos", "SetDayScrollPos", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/setdayscrollpos"
sidebar_label: "SetDayScrollPos"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetDayScrollPos function reference \u00b7 WIN31-docs", "name": "SetDayScrollPos", "description": "SetDayScrollPos - position the thumb. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 70 to 84 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setdayscrollpos", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SetDayScrollPos", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setdayscrollpos"}]}, {"@type": "SoftwareSourceCode", "name": "SetDayScrollPos", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L70-L84"}]}`}</script>
</Head>

# `SetDayScrollPos`

SetDayScrollPos - position the thumb.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L70-L84) |
| Line range | 70–84 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `9b607398f56f2f21…` |
| Symbol ID | `SetDayScrollPos-43672ebf` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L257), lines 257–257

## Signature

```c
VOID PASCAL SetDayScrollPos (itm) register int itm;
```

## Full definition

```c
VOID PASCAL SetDayScrollPos (itm)

register int itm;

     {

     /* If called with itm == -1, position the thumb based on the TM
        at the top of the window.
     */
     if (itm == -1)
          itm = ItmFromTm (vtld [0].tm);

     SetScrollPos (vhwnd2B, SB_VERT, itm, TRUE);

     }
```

## Description

SetDayScrollPos - position the thumb. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `itm` | Declared as `itm`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `itm`, `itm`, `tm`.
- Calls detected in the body (see Calls section): `itmfromtm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| SwitchToDate | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L125) | 125 | call | confirmed |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L421) | 421 | call | confirmed |
| AdjustDayScrollPos | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L100) | 100 | call | confirmed |
| SpecialTimeFin | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L205) | 205 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L257) | 257 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 125
     */
     SetDayScrollRange ();
     SetDayScrollPos (-1);

    /* Repaint Wnd2A to display "Schedule for: ..." message. */
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 421
	       SetQdEc (0);
#endif
	       SetDayScrollPos (posNew);
               SetQdEc(posNew - GetScrollPos(vhwnd2B, SB_VERT));
	       InvalidateRect (vhwnd2B, (LPRECT)NULL, TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 100
     {

     SetDayScrollPos (GetScrollPos (vhwnd2B, SB_VERT) + ctm);

     }
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 205

     /* Set the thumb, and repaint the appointments. */
     SetDayScrollPos (-1);
     InvalidateRect (vhwnd2B, (LPRECT)NULL, TRUE);

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 257
VOID PASCAL     SetDayScrollRange (VOID);
VOID PASCAL     AdjustDayScrollRange (int);
VOID PASCAL     SetDayScrollPos (int);
VOID PASCAL     AdjustDayScrollPos (int);
int  PASCAL     ItmFromTm (TM);
```

## Calls

- [ItmFromTm](/functions/calendar/itmfromtm) — `int PASCAL ItmFromTm (tmToMap) TM tmToMap;`

## Related

- [SetDayScrollRange](/functions/calendar/setdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:26`)
- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:53`)
- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:91`)
- [ItmFromTm](/functions/calendar/itmfromtm) (`WIN31/APPS/CALENDAR/CALDAY2.C:116`)
- [TmFromItm](/functions/calendar/tmfromitm) (`WIN31/APPS/CALENDAR/CALDAY2.C:133`)
- [MapTmAndItm](/functions/calendar/maptmanditm) (`WIN31/APPS/CALENDAR/CALDAY2.C:153`)
- [TmFromQr](/functions/calendar/tmfromqr) (`WIN31/APPS/CALENDAR/CALDAY2.C:222`)
- [TmNextRegular](/functions/calendar/tmnextregular) (`WIN31/APPS/CALENDAR/CALDAY2.C:253`)
