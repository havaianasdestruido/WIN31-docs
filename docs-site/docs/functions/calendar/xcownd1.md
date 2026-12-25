---
title: "XcoWnd1 function reference · WIN31-docs"
description: "XcoWnd1 - return the xco of where to put Wnd1 */ Defined in WIN31/APPS/CALENDAR/CAL.C lines 628 to 645 in the calendar module of WIN31-docs."
keywords: ["XcoWnd1", "XcoWnd1", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/xcownd1"
sidebar_label: "XcoWnd1"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "XcoWnd1 function reference \u00b7 WIN31-docs", "name": "XcoWnd1", "description": "XcoWnd1 - return the xco of where to put Wnd1 */ Defined in WIN31/APPS/CALENDAR/CAL.C lines 628 to 645 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/xcownd1", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "XcoWnd1", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/xcownd1"}]}, {"@type": "SoftwareSourceCode", "name": "XcoWnd1", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L628-L645"}]}`}</script>
</Head>

# `XcoWnd1`

XcoWnd1 - return the xco of where to put Wnd1 */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L628-L645) |
| Line range | 628–645 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `caa1dc072f071f00…` |
| Symbol ID | `XcoWnd1-68af2464` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L164), lines 164–164

## Signature

```c
int PASCAL XcoWnd1 ()
```

## Full definition

```c
int PASCAL XcoWnd1 ()
     {
     RECT  rect;
     short cxDesired, cxAvailable, xcoLeft;

     GetClientRect (vhwnd0, (LPRECT)&rect);
     cxDesired = vcxWnd1;
     cxAvailable = rect.right - rect.left;
     xcoLeft = 0;
     if (cxAvailable > cxDesired)
          xcoLeft = (cxAvailable - cxDesired) / 2;

#ifdef DISABLE
     return (max (xcoLeft, vcxFont));
#endif

     return (xcoLeft);
     }
```

## Description

XcoWnd1 - return the xco of where to put Wnd1 */

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `int PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FCalSize | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L46) | 46 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L429) | 429 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L164) | 164 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 46
	       case SIZEFULLSCREEN:
	       case SIZENORMAL:
                    MoveWindow(vhwnd1, xleft=XcoWnd1(),
                                ytop=YcoWnd1(), vcxWnd1,
                                vcyWnd1, FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 429
                                  (LPSTR) NULL,
                                  WS_VISIBLE | WS_CHILD | WS_BORDER,
                                  XcoWnd1 (), YcoWnd1 (), vcxWnd1, vcyWnd1,
                                  vhwnd0, NULL, hInstance, NULL)))
	{
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 164
BOOL PASCAL     FCalSize (HWND, int, int, int);
long FAR PASCAL CalWndProc (HWND, unsigned, WORD, LONG);
int  PASCAL     XcoWnd1 (VOID);
int  PASCAL     YcoWnd1 (VOID);
VOID PASCAL     far CalSetFocus (HWND);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FCalSize](/functions/calendar/fcalsize) (`WIN31/APPS/CALENDAR/CAL.C:24`)
- [FileDragOpen](/functions/calendar/filedragopen) (`WIN31/APPS/CALENDAR/CAL.C:147`)
- [doDrop](/functions/calendar/dodrop) (`WIN31/APPS/CALENDAR/CAL.C:163`)
- [CalWndProc](/functions/calendar/calwndproc) (`WIN31/APPS/CALENDAR/CAL.C:183`)
- [YcoWnd1](/functions/calendar/ycownd1) (`WIN31/APPS/CALENDAR/CAL.C:652`)
- [CalSetFocus](/functions/calendar/calsetfocus) (`WIN31/APPS/CALENDAR/CAL.C:677`)
- [InitMenuItems](/functions/calendar/initmenuitems) (`WIN31/APPS/CALENDAR/CAL.C:687`)
- [CalWinIniChange](/functions/calendar/calwininichange) (`WIN31/APPS/CALENDAR/CAL.C:771`)
