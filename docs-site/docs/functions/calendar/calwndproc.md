---
title: "CalWndProc function reference · WIN31-docs"
description: "CalWndProc ****/ Defined in WIN31/APPS/CALENDAR/CAL.C lines 183 to 438 in the calendar module of WIN31-docs. Signature long FAR PASCAL CalWndProc (hwnd"
keywords: ["CalWndProc", "CalWndProc", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/calwndproc"
sidebar_label: "CalWndProc"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalWndProc function reference \u00b7 WIN31-docs", "name": "CalWndProc", "description": "CalWndProc ****/ Defined in WIN31/APPS/CALENDAR/CAL.C lines 183 to 438 in the calendar module of WIN31-docs. Signature long FAR PASCAL CalWndProc (hwnd", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calwndproc", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalWndProc", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calwndproc"}]}, {"@type": "SoftwareSourceCode", "name": "CalWndProc", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L183-L438"}]}`}</script>
</Head>

# `CalWndProc`

CalWndProc ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L183-L438) |
| Line range | 183–438 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `e982c84ecdc28fe7…` |
| Symbol ID | `CalWndProc-640d22d9` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L163), lines 163–163

## Signature

```c
long FAR PASCAL CalWndProc (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;
```

## Full definition

```c
long FAR PASCAL CalWndProc (hwnd, message, wParam, lParam)
     HWND       hwnd;
     unsigned   message;
     WORD       wParam;
     LONG       lParam;
     {
     PAINTSTRUCT    ps;
     register BOOL  fActed;         /* TRUE if we acted on the message. */
     HCURSOR        hcsr;
     register WORD  wlParamHi;
     int            lnT;

     fActed=TRUE;
     wlParamHi=HIWORD(lParam);

     switch(message)
	  {
	  case WM_CLOSE:
	       if (FCheckSave (FALSE))
		    DestroyWindow (vhwnd0);
	       break;

	  case WM_QUERYENDSESSION:
	       return (FCheckSave (TRUE));

	  case WM_DESTROY:
	       if (hwnd == vhwnd0)
		    {
		    /* Time to say goodbye - only field this message
		       for our main window.
                    */

                #ifdef DOTIMER
                    KillTimer (vhwnd0, 0);
                #endif /* #ifdef DOTIMER */

		    /* Get rid of the change file - ignore errors since
		       there is nothing to be done about it now and the
		       the user has either said to discard the changes
		       or they have already been saved.
		    */
		    DeleteChangeFile ();

                    WinHelp(hwnd, vszHelpFile, HELP_QUIT, 0L);

		    /* Free all global objects */
		    CalTerminate(2);

		    /* Terminate with exit code 0, meaning no errors. */
		    PostQuitMessage (0);
		    }
	       else
                    fActed = FALSE;

	       break;

	  case WM_ENDSESSION:
	       /* If wParam is TRUE, we are never coming back again. */
               if (wParam)
                    DeleteChangeFile ();
		    /* Get rid of the change file - ignore errors since
		       there is nothing to be done about it now and the
		       the user has either said to discard the changes
		       or they have already been saved.
		    */


	       break;

	  case WM_SIZE:
               fActed=FCalSize(hwnd, MAKEPOINT (lParam).x,
                                  MAKEPOINT (lParam).y, wParam);
	       break;

	  case WM_PAINT:
	       /* Hiding the caret of the appointment description edit
		  control before painting wnd2B in day mode is necessary
		  to prevent leaving cursor droppings around.  So hide
		  the caret here, and show it after painting.  Note that
		  this is OK even if we're not painting wnd2B, so no
		  extra code is used here to only do it for the wnd2B
		  case.
	       */
	       HideCaret (vhwnd3);

	       BeginPaint (hwnd, (LPPAINTSTRUCT)&ps);
	       SetDefaultColors (ps.hdc);
	       CalPaint (hwnd, ps.hdc, ps.fErase);
	       EndPaint (hwnd, (LPPAINTSTRUCT)&ps);

	       ShowCaret (vhwnd3);
	       break;

	  case WM_COMMAND:
	       /* HIWORD (lParam) == 0 means a command has been selected
		  via the menu.  1 means a command has been selected
		  via an accelerator.  Something other than 0 or 1 is
		  the window handle of a control sending a notification.
	       */
	       if (wlParamHi <= 1)
		    {
		    /* A menu item has been selected. */
		    CalCommand (hwnd, wParam,lParam);
		    }
	       else
		    {
		    /* Handle notifications from edit controls. */
		    EcNotification (wParam, wlParamHi);

		    /* Even if we handled the message, say we didn't
		       in case something else needs to be done with it.
		    */
		    fActed = FALSE;
		    }
	       break;

          case WM_SYSCOMMAND:

            #ifdef DISABLE
	       if (wParam == IDCM_ABOUT)
		    FDoDialog (IDD_ABOUT);
	       else
            #endif

		    fActed = FALSE;
	       break;

	  case WM_TIMER:
	       CalTimer (FALSE);
	       break;

	  case WM_TIMECHANGE:
	       CalTimer(TRUE);
	       break;

	  case WM_VSCROLL:
	       if (IsWindowEnabled(vhwnd0))
		   fActed = vfDayMode ? FScrollDay (wParam, LOWORD (lParam))
		    : FScrollMonth (wParam, LOWORD (lParam));
	       break;

	  case WM_HSCROLL:   /* added  11/3/88 for horiz. scroll in month view */

   /* We have replaced the bitmap arrows with a scrollbar control; So, the
    * following code handles the scroll messages from it
    * Fix for Bug #8560 -- SANKAR -- 01-28-90
    */
#ifndef BUG_8560
	       /* Check if this is the Horizontal Scroll bar control */
	       if(wlParamHi == vhScrollWnd)
	         {
		    switch(wParam)
		      {
		        case SB_LINEUP:
                          CalCommand (vhwnd0, IDCM_PREVIOUS, lParam);
                          break;
			case SB_LINEDOWN:
                          CalCommand (vhwnd0, IDCM_NEXT, lParam);
                          break;
                      }
		   break;
		 }
#endif
               if (IsWindowEnabled(vhwnd0))
                  {
		  if (fActed != vfDayMode)
		    FHorizScrollMonth (wParam, LOWORD(lParam));
		  }


	  case WM_MOUSEMOVE:
	       /* The mouse cursor is an arrow everywhere except when
		  in an appointment description or in the notes area, when
		  it must be the Ibeam.  There are two reasons we can't just
		  let the edit controls take care of this:
		  1) The appointment description edit control only covers
		     one appointment description, and we want the Ibeam
		     to appear on all the descriptions.
		  2) The notes edit control does not use up the entire
		     bottom box of the calendar, and we want the Ibeam in the
		     entire box.  Note that we make the Ibeam start if the
		     cursor is below the line we drew at vycoNotesBox.
	       */
	       hcsr = vhcsrArrow;
	       if (hwnd == vhwnd2B && vfDayMode
                   && LOWORD (lParam) >= vxcoQdFirst
                   || hwnd == vhwnd1 && HIWORD (lParam) > vycoNotesBox)

                   hcsr = vhcsrIbeam;

	       SetCursor (hcsr);
	       break;

	  case WM_LBUTTONDBLCLK:
	  case WM_LBUTTONDOWN:
	       if (hwnd == vhwnd1 && HIWORD (lParam) > vycoNotesBox)
		    {
		    /* Click in the bottom box (below the line at vycoNotesBox)
		       but not in the notes edit control.  Pass the click
		       to the notes edit control.
		       The mouse coordinates we were passed are
		       relative to the origin of wnd1.	Make
		       them relative to the origin of the notes
		       edit control.
		    */
		    ((POINT *)&lParam) -> x -= vxcoWnd2C;
		    ((POINT *)&lParam) -> y -= vycoWnd2C;
		    PostMessage (vhwnd2C, message, wParam, lParam);
		    break;
		    }

	       if (hwnd == vhwnd2A )
		    {
   /* We have replaced the bitmap arrows with a scrollbar control; So, the
    * following code is commented out.
    * Fix for Bug #8560 -- SANKAR -- 01-28-90
    */
#ifdef BUG_8560
**************************************************
		    /* Clickling on the left arrow is the same as using
		       the Show Previous command (i.e., switch to the
		       previous day).
		    */
                    if (LOWORD (lParam) >= vxcoLeftArrowFirst && LOWORD (lParam) < vxcoLeftArrowMax)
                        {
                        CalCommand (vhwnd0, IDCM_PREVIOUS, lParam);
                        break;
                        }

		    /* Clickling on the right arrow is the same as using
		       the Show Next command (i.e., switch to the
		       next day).
		    */
                    if (LOWORD (lParam) >= vxcoRightArrowFirst && LOWORD (lParam) < vxcoRightArrowMax)
                        {
                        CalCommand (vhwnd0, IDCM_NEXT, lParam);
                        break;
                        }
****************************************************
#endif

		    /* Double clicking in the date field is the same as
		       using the View Month command (i.e., switch to
		       month mode).
		    */
                    if (message == WM_LBUTTONDBLCLK && LOWORD (lParam) >= vxcoDate)
                        {
                        if (vfDayMode)
                            CalCommand (vhwnd0, IDCM_MONTH, lParam);
                        else
                            /* Switch back to today */
                            DayMode (&vd3Sel);
                        }

		    break;
		    }
```

## Description

CalWndProc ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |
| `message` | Declared as `message`. See the source comment above. |
| `wParam` | Declared as `wParam`. See the source comment above. |
| `lParam` | Declared as `lParam`. See the source comment above. |

### Returns

Returns a value of the declared type `long FAR`.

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `PASCAL`, `hwnd`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`.
- Calls detected in the body (see Calls section): `fchecksave`, `deletechangefile`, `calterminate`, `fcalsize`, `setdefaultcolors`, `calpaint`, `calcommand`, `ecnotification`, `fdodialog`, `caltimer`, `fscrollday`, `fscrollmonth`, `fhorizscrollmonth`, `daymode`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L193) | 193 | address | possible |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L163) | 163 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 193
          WndClass.style         = CS_VREDRAW | CS_HREDRAW |
                                   CS_DBLCLKS | CS_BYTEALIGNCLIENT;
          WndClass.lpfnWndProc   = CalWndProc;

	  /* Register CalWndMain. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 163
/* From cal.c : */
BOOL PASCAL     FCalSize (HWND, int, int, int);
long FAR PASCAL CalWndProc (HWND, unsigned, WORD, LONG);
int  PASCAL     XcoWnd1 (VOID);
int  PASCAL     YcoWnd1 (VOID);
```

## Calls

- [CalCommand](/functions/calendar/calcommand) — `VOID PASCAL CalCommand (hwnd, idcm, lParam) HWND hwnd; int idcm; LONG lParam;`
- [CalPaint](/functions/calendar/calpaint) — `VOID PASCAL CalPaint (hwnd, hDC, fErase) HWND hwnd; HDC hDC; BOOL fErase;`
- [CalTerminate](/functions/calendar/calterminate) — `BOOL PASCAL CalTerminate(iLevel) int iLevel;`
- [CalTimer](/functions/calendar/caltimer) — `VOID FAR PASCAL CalTimer (fAdjust) BOOL fAdjust;`
- [DayMode](/functions/calendar/daymode) — `VOID PASCAL DayMode (pd3) D3 *pd3;`
- [DeleteChangeFile](/functions/calendar/deletechangefile) — `VOID PASCAL DeleteChangeFile ()`
- [EcNotification](/functions/calendar/ecnotification) — `VOID PASCAL EcNotification (idec, en) WORD idec; /* ID of the edit control. */ WORD en; /* The notification code. */`
- [FCalSize](/functions/calendar/fcalsize) — `BOOL PASCAL FCalSize (hwnd, x, y, code) HWND hwnd; int x, y, code;`
- [FCheckSave](/functions/calendar/fchecksave) — `BOOL PASCAL FCheckSave (fSysModal) BOOL fSysModal;`
- [FDoDialog](/functions/calendar/fdodialog) — `BOOL PASCAL FDoDialog (idd) int idd; /* Dialog id */`
- [FHorizScrollMonth](/functions/calendar/fhorizscrollmonth) — `BOOL PASCAL FHorizScrollMonth (code, posNew) int code; WORD posNew;`
- [FScrollDay](/functions/calendar/fscrollday) — `BOOL PASCAL FScrollDay (code, posNew) int code; WORD posNew;`
- [FScrollMonth](/functions/calendar/fscrollmonth) — `BOOL PASCAL FScrollMonth (code, posNew) int code; WORD posNew;`
- [SetDefaultColors](/functions/calendar/setdefaultcolors) — `VOID PASCAL SetDefaultColors (hDC) HDC hDC;`

## Related

- [FCalSize](/functions/calendar/fcalsize) (`WIN31/APPS/CALENDAR/CAL.C:24`)
- [FileDragOpen](/functions/calendar/filedragopen) (`WIN31/APPS/CALENDAR/CAL.C:147`)
- [doDrop](/functions/calendar/dodrop) (`WIN31/APPS/CALENDAR/CAL.C:163`)
- [XcoWnd1](/functions/calendar/xcownd1) (`WIN31/APPS/CALENDAR/CAL.C:628`)
- [YcoWnd1](/functions/calendar/ycownd1) (`WIN31/APPS/CALENDAR/CAL.C:652`)
- [CalSetFocus](/functions/calendar/calsetfocus) (`WIN31/APPS/CALENDAR/CAL.C:677`)
- [InitMenuItems](/functions/calendar/initmenuitems) (`WIN31/APPS/CALENDAR/CAL.C:687`)
- [CalWinIniChange](/functions/calendar/calwininichange) (`WIN31/APPS/CALENDAR/CAL.C:771`)
