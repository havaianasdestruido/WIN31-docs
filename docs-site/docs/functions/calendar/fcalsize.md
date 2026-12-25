---
title: "FCalSize function reference · WIN31-docs"
description: "FCalSize ****/ Defined in WIN31/APPS/CALENDAR/CAL.C lines 24 to 139 in the calendar module of WIN31-docs. Signature BOOL PASCAL FCalSize (hwnd, x, y, code)"
keywords: ["FCalSize", "FCalSize", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fcalsize"
sidebar_label: "FCalSize"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FCalSize function reference \u00b7 WIN31-docs", "name": "FCalSize", "description": "FCalSize ****/ Defined in WIN31/APPS/CALENDAR/CAL.C lines 24 to 139 in the calendar module of WIN31-docs. Signature BOOL PASCAL FCalSize (hwnd, x, y, code)", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fcalsize", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FCalSize", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fcalsize"}]}, {"@type": "SoftwareSourceCode", "name": "FCalSize", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L24-L139"}]}`}</script>
</Head>

# `FCalSize`

FCalSize ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L24-L139) |
| Line range | 24–139 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `4bd419452ebda0de…` |
| Symbol ID | `FCalSize-aacd1cd3` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L162), lines 162–162

## Signature

```c
BOOL PASCAL FCalSize (hwnd, x, y, code) HWND hwnd; int x, y, code;
```

## Full definition

```c
BOOL PASCAL FCalSize (hwnd, x, y, code)
     HWND hwnd;
     int x, y, code;
     {
     short   cy, ytop, cx, xleft,
             cyUseable, vclnOld, dln,
             tmp, dx, dy;


     if (hwnd==vhwnd0)
	  {
	  /* Store appointment currently being edited so it gets repainted
           *  by DayPaint.
           */

	  if (GetFocus () == vhwnd3)
	       StoreQd ();

	  switch (code)
	       {
	       case SIZEFULLSCREEN:
	       case SIZENORMAL:
                    MoveWindow(vhwnd1, xleft=XcoWnd1(),
                                ytop=YcoWnd1(), vcxWnd1,
                                vcyWnd1, FALSE);

                    cy = vcyWnd2B;

                    if (cy > y-ytop-vcyWnd2A)
                        cy=y-ytop-vcyWnd2A;

                    cx = vcxWnd1 - vcxBorder;

                    if (cx > x-xleft)
                        cx=x-xleft;

                    MoveWindow(vhwnd2B, 0, vcyWnd2A, cx, cy, FALSE);

		    /* Reset global variables according to new window size. */
                    cyUseable = cy - 2 * vcyBorder - vcyExtLead ;
		    vclnOld = vcln;
		    vcln = cyUseable/vcyLineToLine;

		    /* Always display at least one line.  In addition to
		       avoiding div by 0 errors, this shows user that there
		       is something that is "trying" to be displayed even if
		       there is not enough space. */
		    if (!vcln)
			vcln++;
		    vlnLast = vcln-1;

		    /* If we're in day mode, reset the scroll range so user
		       can scroll 11:00 pm to bottom of window.  (If in month
		       mode, smallest unit of scrolling is one month.) */

		    /* foll. lines set up vertical scroll globals  for month view
		       Set vmScrollMax so that if less than a certain fraction of
		       the bottom line is visible, scrolling should be possible.
                       This has been determined by trial and error
                     */

		    dy = (vcyWnd2BBot - vcyBorder)/ vcWeeksMonth;
                    tmp = y/dy;

		    if ((y%dy) < (5*dy/6))
                       tmp--;

		    vmScrollMax =max ( 0, vcWeeksMonth + 1 - tmp);
		    vmScrollPos = 0;

		    /* foll lines set up horizontal scroll globals for month view
		       Set hmScrollMax so that if less than a certain fraction of
		       the rightmost column is visible, scrolling should be possible.
		       This has been determined by trial and error */
		    dx = (vcxWnd2B + vcxBorder)/7;
                    tmp = x/dx;

		    if ((x%dx) < (5*dx/6))
                       tmp-- ;

		    hmScrollMax = max (0, 6 - tmp);
		    hmScrollPos = 0;

                    if (vfDayMode)
                        {
			SetDayScrollRange();

			/* If our resizing made window bigger, pick up extra
			   ld records that need to be put in tld.  */
                        if ((dln = vcln - vclnOld) > 0)
                            {
                            while (dln && FGetNextLd(vtld[vlnLast-dln].tm, &vtld[vlnLast-dln+1]))
				dln--;

			    /* If there is going to be extra space at bottom
			       of window, scroll to fill that space. */
			    ScrollDownDay(dln, TRUE, TRUE);

                            }

                        }
                    else
                       {
		       /* set up horiz. and vertical scroll bars in monthmode */

		       SetScrollPos (vhwnd2B, SB_VERT, vmScrollPos, TRUE);
		       SetScrollRange (vhwnd2B, SB_VERT, 0, vmScrollMax,TRUE);

		       SetScrollPos (vhwnd2B, SB_HORZ, hmScrollPos, TRUE);
		       SetScrollRange (vhwnd2B, SB_HORZ, 0, hmScrollMax, TRUE);
                        }
               return (TRUE);
	       }
	  }
     return (FALSE);
     }
```

## Description

FCalSize ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |
| `x` | Declared as `x`. See the source comment above. |
| `y` | Declared as `y`. See the source comment above. |
| `code` | Declared as `code`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hwnd`, `hwnd`, `hwnd`.
- Calls detected in the body (see Calls section): `storeqd`, `xcownd1`, `ycownd1`, `setdayscrollrange`, `fgetnextld`, `scrolldownday`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L253) | 253 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L162) | 162 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 253

	  case WM_SIZE:
               fActed=FCalSize(hwnd, MAKEPOINT (lParam).x,
                                  MAKEPOINT (lParam).y, wParam);
	       break;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 162

/* From cal.c : */
BOOL PASCAL     FCalSize (HWND, int, int, int);
long FAR PASCAL CalWndProc (HWND, unsigned, WORD, LONG);
int  PASCAL     XcoWnd1 (VOID);
```

## Calls

- [FGetNextLd](/functions/calendar/fgetnextld) — `BOOL PASCAL FGetNextLd (tm, pld) TM tm; LD *pld;`
- [ScrollDownDay](/functions/calendar/scrolldownday) — `VOID PASCAL far ScrollDownDay (ctmNew, fScrollBar, fSizing) int ctmNew; BOOL fScrollBar; BOOL fSizing;`
- [SetDayScrollRange](/functions/calendar/setdayscrollrange) — `VOID PASCAL SetDayScrollRange ()`
- [StoreQd](/functions/calendar/storeqd) — `VOID PASCAL StoreQd ()`
- [XcoWnd1](/functions/calendar/xcownd1) — `int PASCAL XcoWnd1 ()`
- [YcoWnd1](/functions/calendar/ycownd1) — `int PASCAL YcoWnd1 ()`

## Related

- [FileDragOpen](/functions/calendar/filedragopen) (`WIN31/APPS/CALENDAR/CAL.C:147`)
- [doDrop](/functions/calendar/dodrop) (`WIN31/APPS/CALENDAR/CAL.C:163`)
- [CalWndProc](/functions/calendar/calwndproc) (`WIN31/APPS/CALENDAR/CAL.C:183`)
- [XcoWnd1](/functions/calendar/xcownd1) (`WIN31/APPS/CALENDAR/CAL.C:628`)
- [YcoWnd1](/functions/calendar/ycownd1) (`WIN31/APPS/CALENDAR/CAL.C:652`)
- [CalSetFocus](/functions/calendar/calsetfocus) (`WIN31/APPS/CALENDAR/CAL.C:677`)
- [InitMenuItems](/functions/calendar/initmenuitems) (`WIN31/APPS/CALENDAR/CAL.C:687`)
- [CalWinIniChange](/functions/calendar/calwininichange) (`WIN31/APPS/CALENDAR/CAL.C:771`)
