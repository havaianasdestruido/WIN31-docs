---
title: "FHorizScrollMonth function reference · WIN31-docs"
description: "BOOL PASCAL FHorizScrollMonth (code, posNew) purpose : calculates some horizontal scroll globals Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 228 to 288 in"
keywords: ["FHorizScrollMonth", "FHorizScrollMonth", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fhorizscrollmonth"
sidebar_label: "FHorizScrollMonth"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FHorizScrollMonth function reference \u00b7 WIN31-docs", "name": "FHorizScrollMonth", "description": "BOOL PASCAL FHorizScrollMonth (code, posNew) purpose : calculates some horizontal scroll globals Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 228 to 288 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fhorizscrollmonth", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FHorizScrollMonth", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fhorizscrollmonth"}]}, {"@type": "SoftwareSourceCode", "name": "FHorizScrollMonth", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L228-L288"}]}`}</script>
</Head>

# `FHorizScrollMonth`

BOOL PASCAL FHorizScrollMonth (code, posNew) purpose : calculates some horizontal scroll globals and scrolls the month display vertically.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L228-L288) |
| Line range | 228–288 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `af608731947ed35a…` |
| Symbol ID | `FHorizScrollMonth-ee25b08a` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L228), lines 228–228

## Signature

```c
BOOL PASCAL FHorizScrollMonth (code, posNew) int code; WORD posNew;
```

## Full definition

```c
BOOL PASCAL FHorizScrollMonth (code, posNew)
    int code;
    WORD posNew;
    {
    RECT rect;
    int dx;
    /* calculate the step size for the scroll. The step size
       is approximately the width of the month grid */

    if (vmScrollMax == 0)
	dx = (vcxWnd2B + vcxBorder+ vcxVScrollBar)/7;
    else
	dx = (vcxWnd2B + vcxBorder)/7;

    switch (code)
        {
	case SB_LINEUP:
	    hmScrollInc = -1;
            break;

	case SB_LINEDOWN:
	    hmScrollInc = 1;
            break;

	case SB_TOP :
	    hmScrollInc = -hmScrollPos;
            break;

	case SB_BOTTOM:
	    hmScrollInc = hmScrollMax -hmScrollPos;
            break;

	case SB_PAGEUP:
	case SB_PAGEDOWN:
            break;

	case SB_THUMBTRACK:
	    hmScrollInc = posNew - hmScrollPos;
            break;

	default:
	    hmScrollInc = 0;
        }

    if (hmScrollInc = max(-hmScrollPos,
			   min(hmScrollInc, hmScrollMax - hmScrollPos)))
	{
	GetClientRect (vhwnd2B, (LPRECT)&rect);
	rect.top = vcyWnd2BTop - vcyLineToLine;
	rect.bottom = vycoQdMax;
	hmScrollPos += hmScrollInc;
        ScrollWindow ( vhwnd2B , -dx*hmScrollInc, 0, &rect, &rect);
	SetScrollPos ( vhwnd2B, SB_HORZ, hmScrollPos, TRUE );

	/* refresh screen to get rid of caret droppings */
	rect.bottom += vcyHScrollBar;
	rect.top -= 2* vcyLineToLine;
	InvalidateRect(vhwnd2B, (LPRECT)&rect, TRUE);
	UpdateWindow ( vhwnd2B );
        }
    }
```

## Description

BOOL PASCAL FHorizScrollMonth (code, posNew) purpose : calculates some horizontal scroll globals and scrolls the month display vertically. **********************************************************************/

### Parameters

| Parameter | Notes |
| --- | --- |
| `code` | Declared as `code`. See the source comment above. |
| `posNew` | Declared as `posNew`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `code`, `posNew`, `code`, `posNew`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L349) | 349 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L228) | 228 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 349
                  {
		  if (fActed != vfDayMode)
		    FHorizScrollMonth (wParam, LOWORD(lParam));
		  }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 228
VOID PASCAL     MouseSelectDay (POINT, BOOL);
BOOL PASCAL     FScrollMonth (int, WORD);
BOOL PASCAL     FHorizScrollMonth (int, WORD); /* added 11/3/88 for hscroll */
BOOL PASCAL     FCalKey (HWND, WORD, LONG);
VOID PASCAL     MoveSelCurMonth (WORD);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FMonthPrev](/functions/calendar/fmonthprev) (`WIN31/APPS/CALENDAR/CALMON2.C:22`)
- [FMonthNext](/functions/calendar/fmonthnext) (`WIN31/APPS/CALENDAR/CALMON2.C:41`)
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) (`WIN31/APPS/CALENDAR/CALMON2.C:61`)
- [UpdateMonth](/functions/calendar/updatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:80`)
- [MouseSelectDay](/functions/calendar/mouseselectday) (`WIN31/APPS/CALENDAR/CALMON2.C:111`)
- [FScrollMonth](/functions/calendar/fscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:149`)
- [FCalKey](/functions/calendar/fcalkey) (`WIN31/APPS/CALENDAR/CALMON2.C:295`)
- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:373`)
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:400`)
- [JumpDate](/functions/calendar/jumpdate) (`WIN31/APPS/CALENDAR/CALMON2.C:420`)
- [InvalidateMonth](/functions/calendar/invalidatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:447`)
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
