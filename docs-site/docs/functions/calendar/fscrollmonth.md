---
title: "FScrollMonth function reference · WIN31-docs"
description: "FScrollMonth */ BOOL PASCAL FScrollMonth (code, posNew) purpose : calculates sone vertical scroll Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 149 to 215 in"
keywords: ["FScrollMonth", "FScrollMonth", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fscrollmonth"
sidebar_label: "FScrollMonth"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FScrollMonth function reference \u00b7 WIN31-docs", "name": "FScrollMonth", "description": "FScrollMonth */ BOOL PASCAL FScrollMonth (code, posNew) purpose : calculates sone vertical scroll Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 149 to 215 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fscrollmonth", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FScrollMonth", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fscrollmonth"}]}, {"@type": "SoftwareSourceCode", "name": "FScrollMonth", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L149-L215"}]}`}</script>
</Head>

# `FScrollMonth`

FScrollMonth */ BOOL PASCAL FScrollMonth (code, posNew) purpose : calculates sone vertical scroll globals and scrolls the month display vertically.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L149-L215) |
| Line range | 149–215 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `d71f665a1ac59c58…` |
| Symbol ID | `FScrollMonth-de009427` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L227), lines 227–227

## Signature

```c
BOOL PASCAL FScrollMonth (code, posNew) int code; WORD posNew;
```

## Full definition

```c
BOOL PASCAL FScrollMonth (code, posNew)
     int  code;
     WORD posNew;
     {
     int dy;
     RECT rect;

     /* calculate the step size for the scroll. The step size is
        approximately the height of the month grid  */

     if (hmScrollMax == 0)
         dy = (vcyWnd2BBot - vcyBorder +vcyHScrollBar)/ vcWeeksMonth;
     else
         dy = (vcyWnd2BBot - vcyBorder)/ vcWeeksMonth;


     switch (code)
         {
         case SB_LINEUP :
             vmScrollInc = -1;
             break;

         case SB_LINEDOWN:
             vmScrollInc = 1;
             break;

         case SB_TOP:
             vmScrollInc = -vmScrollPos;
             break;

         case SB_BOTTOM :
             vmScrollInc = vmScrollMax - vmScrollPos;
             break;

         case SB_PAGEUP :
         case SB_PAGEDOWN :
             break;

         case SB_THUMBTRACK :
             vmScrollInc = posNew -vmScrollPos;
             break;

         default:
              vmScrollInc = 0;
         }

     if (vmScrollInc = max(-vmScrollPos,
                            min (vmScrollInc, vmScrollMax - vmScrollPos)))
         {
         GetClientRect (vhwnd2B, (LPRECT)&rect);
         rect.top = vcyWnd2BTop;
         rect.bottom = vcyWnd2BBot + 2*dy;

         if (vmScrollMax ==1)
             rect.bottom += dy;

         vmScrollPos +=vmScrollInc;
         ScrollWindow (vhwnd2B, 0, -dy * vmScrollInc, &rect, &rect);
         SetScrollPos (vhwnd2B, SB_VERT, vmScrollPos, TRUE);

         /* refresh screen to get rid of caret droppings */
         rect.bottom = vcyWnd2BBot;
         rect.top -= 3*vcyLineToLine;
         InvalidateRect(vhwnd2B, (LPRECT)&rect, TRUE);
         UpdateWindow (vhwnd2B);
         }
    }
```

## Description

FScrollMonth */ BOOL PASCAL FScrollMonth (code, posNew) purpose : calculates sone vertical scroll globals and scrolls the month display vertically. **********************************************************************/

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
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L321) | 321 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L227) | 227 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 321
	       if (IsWindowEnabled(vhwnd0))
		   fActed = vfDayMode ? FScrollDay (wParam, LOWORD (lParam))
		    : FScrollMonth (wParam, LOWORD (lParam));
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 227
VOID PASCAL     far UpdateMonth (VOID);
VOID PASCAL     MouseSelectDay (POINT, BOOL);
BOOL PASCAL     FScrollMonth (int, WORD);
BOOL PASCAL     FHorizScrollMonth (int, WORD); /* added 11/3/88 for hscroll */
BOOL PASCAL     FCalKey (HWND, WORD, LONG);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FMonthPrev](/functions/calendar/fmonthprev) (`WIN31/APPS/CALENDAR/CALMON2.C:22`)
- [FMonthNext](/functions/calendar/fmonthnext) (`WIN31/APPS/CALENDAR/CALMON2.C:41`)
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) (`WIN31/APPS/CALENDAR/CALMON2.C:61`)
- [UpdateMonth](/functions/calendar/updatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:80`)
- [MouseSelectDay](/functions/calendar/mouseselectday) (`WIN31/APPS/CALENDAR/CALMON2.C:111`)
- [FHorizScrollMonth](/functions/calendar/fhorizscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:228`)
- [FCalKey](/functions/calendar/fcalkey) (`WIN31/APPS/CALENDAR/CALMON2.C:295`)
- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:373`)
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:400`)
- [JumpDate](/functions/calendar/jumpdate) (`WIN31/APPS/CALENDAR/CALMON2.C:420`)
- [InvalidateMonth](/functions/calendar/invalidatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:447`)
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
