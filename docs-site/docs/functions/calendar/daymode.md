---
title: "DayMode function reference · WIN31-docs"
description: "flag to disable setqdec() update fix. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 31 to 86 in the calendar module of WIN31-docs."
keywords: ["DayMode", "DayMode", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/daymode"
sidebar_label: "DayMode"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DayMode function reference \u00b7 WIN31-docs", "name": "DayMode", "description": "flag to disable setqdec() update fix. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 31 to 86 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/daymode", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DayMode", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/daymode"}]}, {"@type": "SoftwareSourceCode", "name": "DayMode", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L31-L86"}]}`}</script>
</Head>

# `DayMode`

flag to disable setqdec() update fix.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L31-L86) |
| Line range | 31–86 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `1f0963e7267382c4…` |
| Symbol ID | `DayMode-ea11dd5e` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L238), lines 238–238

## Signature

```c
VOID PASCAL DayMode (pd3) D3 *pd3;
```

## Full definition

```c
VOID PASCAL DayMode (pd3)

D3   *pd3;

     {

     RECT rect;
     int  xcoQd;
     int  cxQd;
     int  ln;
     HWND hwnd;
     HDC  hDC;

     if (!vfDayMode)
	  {
	  /* Say we are in day mode. */
	  vfDayMode = TRUE;

	  /* Disable focus for now.  If in notes area, leave it there,
	     otherwise set up to give focus to appointment description.
	  */
	  CalSetFocus ((HWND)NULL);
	  if (vhwndFocus != vhwnd2C)
	       vhwndFocus = vhwnd3;

	  /* Clear the window so we don't get a blank region appearing
	     in the middle of the monthly calendar when we ShowWindow
	     the appointment description edit control.
	  */
	  GetClientRect (vhwnd2B, (LPRECT)&rect);
	  rect.bottom -= vcyBorder;
	  hDC = CalGetDC (vhwnd2B);
	  FillRect (hDC, (LPRECT)&rect, vhbrBackSub);
	  ReleaseDC (vhwnd2B, hDC);
	  /* Make the appointment description edit control visible. */
	  SetEcText(vhwnd3, "");

	  SetScrollRange (vhwnd2B, SB_HORZ, 0, 0, TRUE);
          SetScrollPos (vhwnd2B, SB_HORZ, 0,TRUE);

          /*InvalidateRect (vhwnd2B, (LPRECT)NULL, FALSE);*/
          UpdateWindow (vhwnd2B);
          ShowWindow (vhwnd3, SHOW_OPENWINDOW);



	  }

     /* Switch to the specified date.  Note that this gets done even if
	we were already in day mode.  This means that the View Day command
	can be used to get back to the starting time of the currently
	displayed day.	It also is necessary because there callers who
	want the day redisplayed even if already in day mode (like New).
     */
     SwitchToDate (pd3);
     }
```

## Description

flag to disable setqdec() update fix. 27-Oct-1987 */ DayMode - Switch to day mode. */

### Parameters

| Parameter | Notes |
| --- | --- |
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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `pd3`, `pd3`, `hDC`, `ln`, `ln`, `ln`.
- Calls detected in the body (see Calls section): `calsetfocus`, `calgetdc`, `setectext`, `switchtodate`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L434) | 434 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L199) | 199 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L386) | 386 | call | confirmed |
| CleanSlate | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L930) | 930 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1176) | 1176 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1178) | 1178 | call | confirmed |
| MouseSelectDay | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L133) | 133 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L358) | 358 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L238) | 238 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 434
                        else
                            /* Switch back to today */
                            DayMode (&vd3Sel);
                        }

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 199

          case IDCM_DAY:
               DayMode (&vd3Sel);
               break;

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 386
                            call DayMode to redisplay the whole works.
                         */
                         DayMode (&vd3Sel);
                         }
                    }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 930
          {
          vd3Sel.wMonth = MONTHDEC + 1;
	  DayMode (&vd3Cur);
          }
     /* The waiting is over. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1176
     vd3Sel.wMonth = MONTHDEC + 1;
     if (fLoadToday)
         DayMode (&vd3Cur);
     else
         DayMode (&d3First);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1178
         DayMode (&vd3Cur);
     else
         DayMode (&d3First);

     /* The waiting is over. */
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 133
          /* Switch to day mode for the day the user double clicked on. */
	  if (fDblClk)
               DayMode (&vd3Sel);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 358
               case VK_RETURN:
		    /* Switch to day mode for the selected day. */
                    DayMode (&vd3Sel);
                    break;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 238

/* From calday.c : */
VOID PASCAL     DayMode (D3 *);
VOID PASCAL     SwitchToDate (D3 *);
VOID PASCAL     DayPaint (HDC);
```

## Calls

- [CalGetDC](/functions/calendar/calgetdc) — `HDC PASCAL far CalGetDC (hwnd) HWND hwnd;`
- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [SetEcText](/functions/calendar/setectext) — `VOID PASCAL SetEcText(hwnd, sz) HWND hwnd; char * sz;`
- [SwitchToDate](/functions/calendar/switchtodate) — `VOID PASCAL SwitchToDate (pd3) D3 *pd3;`

## Related

- [SwitchToDate](/functions/calendar/switchtodate) (`WIN31/APPS/CALENDAR/CALDAY.C:93`)
- [DayPaint](/functions/calendar/daypaint) (`WIN31/APPS/CALENDAR/CALDAY.C:146`)
- [FillTld](/functions/calendar/filltld) (`WIN31/APPS/CALENDAR/CALDAY.C:235`)
- [ScrollDownTld](/functions/calendar/scrolldowntld) (`WIN31/APPS/CALENDAR/CALDAY.C:284`)
- [ScrollUpTld](/functions/calendar/scrolluptld) (`WIN31/APPS/CALENDAR/CALDAY.C:299`)
- [FGetNextLd](/functions/calendar/fgetnextld) (`WIN31/APPS/CALENDAR/CALDAY.C:311`)
- [FGetPrevLd](/functions/calendar/fgetprevld) (`WIN31/APPS/CALENDAR/CALDAY.C:341`)
- [FScrollDay](/functions/calendar/fscrollday) (`WIN31/APPS/CALENDAR/CALDAY.C:376`)
- [ScrollDownDay](/functions/calendar/scrolldownday) (`WIN31/APPS/CALENDAR/CALDAY.C:438`)
- [ScrollUpDay](/functions/calendar/scrollupday) (`WIN31/APPS/CALENDAR/CALDAY.C:549`)
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:668`)
- [YcoFromLn](/functions/calendar/ycofromln) (`WIN31/APPS/CALENDAR/CALDAY.C:690`)
- [LnFromYco](/functions/calendar/lnfromyco) (`WIN31/APPS/CALENDAR/CALDAY.C:701`)
- [SetQdEc](/functions/calendar/setqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:714`)
