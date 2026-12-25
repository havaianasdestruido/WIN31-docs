---
title: "FScrollDay function reference · WIN31-docs"
description: "FScrollDay */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 376 to 431 in the calendar module of WIN31-docs. Signature BOOL PASCAL FScrollDay (code, posNew)"
keywords: ["FScrollDay", "FScrollDay", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fscrollday"
sidebar_label: "FScrollDay"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FScrollDay function reference \u00b7 WIN31-docs", "name": "FScrollDay", "description": "FScrollDay */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 376 to 431 in the calendar module of WIN31-docs. Signature BOOL PASCAL FScrollDay (code, posNew)", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fscrollday", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FScrollDay", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fscrollday"}]}, {"@type": "SoftwareSourceCode", "name": "FScrollDay", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L376-L431"}]}`}</script>
</Head>

# `FScrollDay`

FScrollDay */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L376-L431) |
| Line range | 376–431 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `67c355b778b3a7e0…` |
| Symbol ID | `FScrollDay-84294a02` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L245), lines 245–245

## Signature

```c
BOOL PASCAL FScrollDay (code, posNew) int code; WORD posNew;
```

## Full definition

```c
BOOL PASCAL FScrollDay (code, posNew)

int  code;
WORD posNew;

     {

     RECT rect;

     wID=code;

     switch (code)
	  {
	  case SB_LINEUP:
	       ScrollDownDay (1, TRUE, FALSE);
	       break;

          case SB_LINEDOWN:
               ScrollUpDay (1, TRUE);
	       break;

	  case SB_PAGEUP:
	       ScrollDownDay (vlnLast, TRUE, FALSE);
	       break;

	  case SB_PAGEDOWN:
               ScrollUpDay (vlnLast, TRUE);
	       break;

	  case SB_THUMBPOSITION:
	       /* Record current edits (before changing the tld). */
	       if (vhwndFocus == vhwnd3)
		    CalSetFocus ((HWND)NULL);
	       FillTld (TmFromItm (posNew));

/* Move the call to SetQdEc() after the call to SetDayScrollPos(), and
   use GetScrollPos() to find out if the location passed was beyond the
   end of the scrollbar.  If not, 0 will be passed as before.  If true,
   the call to SetQdEc() will step down to the appropriate location on
   the display.  Tracked down to solve Bug #2502.
                          16 July 1989     Clark Cyr                   */

#if DISABLE
	       SetQdEc (0);
#endif
	       SetDayScrollPos (posNew);
               SetQdEc(posNew - GetScrollPos(vhwnd2B, SB_VERT));
	       InvalidateRect (vhwnd2B, (LPRECT)NULL, TRUE);
	       break;

	  default:
	       return (FALSE);
	  }

     return (TRUE);
     }
```

## Description

FScrollDay */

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
- Global(s) declared for this file referenced by name in the body: `wID`, `PASCAL`, `PASCAL`, `PASCAL`, `code`, `posNew`.
- Calls detected in the body (see Calls section): `scrolldownday`, `scrollupday`, `calsetfocus`, `filltld`, `tmfromitm`, `setqdec`, `setdayscrollpos`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L320) | 320 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L403) | 403 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L245) | 245 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 320
	  case WM_VSCROLL:
	       if (IsWindowEnabled(vhwnd0))
		   fActed = vfDayMode ? FScrollDay (wParam, LOWORD (lParam))
		    : FScrollMonth (wParam, LOWORD (lParam));
	       break;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 403
        case IDCM_START:
            if (vfDayMode && (GetFocus() == vhwnd3))
                FScrollDay(SB_THUMBPOSITION,
                           ItmFromTm(idcm==IDCM_START ? vtmStart : tmStart12));
            break;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 245
BOOL PASCAL     FGetNextLd (TM, LD *);
BOOL PASCAL     FGetPrevLd (TM, LD *);
BOOL PASCAL     FScrollDay (int, WORD);
VOID PASCAL far ScrollUpDay (int, BOOL);
VOID PASCAL far ScrollDownDay (int, BOOL, BOOL);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [FillTld](/functions/calendar/filltld) — `VOID PASCAL FillTld (tmFirst) TM tmFirst; /* The first appointment time to display. */`
- [ScrollDownDay](/functions/calendar/scrolldownday) — `VOID PASCAL far ScrollDownDay (ctmNew, fScrollBar, fSizing) int ctmNew; BOOL fScrollBar; BOOL fSizing;`
- [ScrollUpDay](/functions/calendar/scrollupday) — `VOID PASCAL far ScrollUpDay (ctmNew, fScrollBar) int ctmNew; BOOL fScrollBar;`
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) — `VOID PASCAL SetDayScrollPos (itm) register int itm;`
- [SetQdEc](/functions/calendar/setqdec) — `VOID PASCAL far SetQdEc (ln) int ln;`
- [TmFromItm](/functions/calendar/tmfromitm) — `TM PASCAL TmFromItm (itm) int itm;`

## Related

- [DayMode](/functions/calendar/daymode) (`WIN31/APPS/CALENDAR/CALDAY.C:31`)
- [SwitchToDate](/functions/calendar/switchtodate) (`WIN31/APPS/CALENDAR/CALDAY.C:93`)
- [DayPaint](/functions/calendar/daypaint) (`WIN31/APPS/CALENDAR/CALDAY.C:146`)
- [FillTld](/functions/calendar/filltld) (`WIN31/APPS/CALENDAR/CALDAY.C:235`)
- [ScrollDownTld](/functions/calendar/scrolldowntld) (`WIN31/APPS/CALENDAR/CALDAY.C:284`)
- [ScrollUpTld](/functions/calendar/scrolluptld) (`WIN31/APPS/CALENDAR/CALDAY.C:299`)
- [FGetNextLd](/functions/calendar/fgetnextld) (`WIN31/APPS/CALENDAR/CALDAY.C:311`)
- [FGetPrevLd](/functions/calendar/fgetprevld) (`WIN31/APPS/CALENDAR/CALDAY.C:341`)
- [ScrollDownDay](/functions/calendar/scrolldownday) (`WIN31/APPS/CALENDAR/CALDAY.C:438`)
- [ScrollUpDay](/functions/calendar/scrollupday) (`WIN31/APPS/CALENDAR/CALDAY.C:549`)
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:668`)
- [YcoFromLn](/functions/calendar/ycofromln) (`WIN31/APPS/CALENDAR/CALDAY.C:690`)
- [LnFromYco](/functions/calendar/lnfromyco) (`WIN31/APPS/CALENDAR/CALDAY.C:701`)
- [SetQdEc](/functions/calendar/setqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:714`)
