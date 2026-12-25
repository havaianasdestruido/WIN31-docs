---
title: "CalCommand function reference · WIN31-docs"
description: "CalCommand - process menu command. Defined in WIN31/APPS/CALENDAR/CALCMD.C lines 26 to 407 in the calendar module of WIN31-docs."
keywords: ["CalCommand", "CalCommand", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/calcommand"
sidebar_label: "CalCommand"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalCommand function reference \u00b7 WIN31-docs", "name": "CalCommand", "description": "CalCommand - process menu command. Defined in WIN31/APPS/CALENDAR/CALCMD.C lines 26 to 407 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calcommand", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalCommand", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calcommand"}]}, {"@type": "SoftwareSourceCode", "name": "CalCommand", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L26-L407"}]}`}</script>
</Head>

# `CalCommand`

CalCommand - process menu command.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L26-L407) |
| Line range | 26–407 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `a26b2ac85a9d3286…` |
| Symbol ID | `CalCommand-bd74879e` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L292-L293), lines 292–293

## Signature

```c
VOID PASCAL CalCommand (hwnd, idcm, lParam) HWND hwnd; int idcm; LONG lParam;
```

## Full definition

```c
VOID PASCAL CalCommand (hwnd, idcm, lParam)
     HWND hwnd;
     int  idcm;
     LONG lParam;
     {
     RECT          rect;
     register HDC  hDC;
     register DT   dt;
     HWND          hwndFocus;
     long          lSel;
     int           tmStart12;
     int           MarkedBits;
     int           itdd;
     DD            *pdd;
     BOOL          fTemp;
     WORD          wlParamHi =  HIWORD (lParam);
     DWORD         dwTemp;
     short         nx;

     /* Make the target date the same as the selected date.  Several
        commands depend on this.
     */
     vd3To = vd3Sel;

     switch (idcm)
	  {
          case IDCM_ABOUT:
               ShellAbout(hwnd, vrgsz[IDS_CALENDAR], "", 
                          LoadIcon(GetWindowWord(hwnd, GWW_HINSTANCE), MAKEINTRESOURCE(1)));
               break;

          case IDCM_EXIT:
               PostMessage(hwnd, WM_CLOSE, 0, 0L);
               break;

	  case IDCM_NEW:
               if (FCheckSave (FALSE))
                   {
                   vfOpenFileReadOnly = FALSE;  /* in case earlier file was readonly */
                   CleanSlate (TRUE);
                   }
               break;

          case IDCM_OPEN:
               if (FCheckSave (FALSE))
                   {
                   vfOpenFileReadOnly = FALSE;  /* in case earlier file was readonly */
                   OpenCal ();
                   }
	       break;

	  case IDCM_SAVE:
	       if (vfOpenFileReadOnly)
		  {
		  AlertBox (vszFileReadOnly, (char *)NULL,MB_APPLMODAL|MB_OK|
							  MB_ICONEXCLAMATION);
		  break;
                   }
               else
                   if (vfOriginalFile)
                       {
                       hwndFocus = GetFocus();
                       FSaveFile (vszFileSpec, TRUE);
                       SetFocus(hwndFocus);
                       break;
                       }

               /* There is no original file, which means we are still
                  untitled, so we can't do a Save without getting a file
                  name from the user.  Fall into the Save As to do so.
               */


	  case IDCM_SAVEAS:
	       CallSaveAsDialog();
               break;

          case IDCM_PAGESETUP:
               FDoDialog (IDD_PAGESETUP);
	       break;

          case IDCM_PRINT:
	       if (FDoDialog (IDD_PRINT))
                    Print ();
               break;

	  case IDCM_PRINTERSETUP:

               fTemp = FALSE;
	       vPD.Flags = PD_PRINTSETUP;  /* invoke only the Setup dialog */

TryPrintSetupAgain:
               LockData(0);
	       bPrinterSetupDone |= PrintDlg(&vPD);
               UnlockData(0);


	       if(dwTemp = CommDlgExtendedError()) /* Re-init everything. */
               {
	       	   if(vPD.hDevMode)
		   	GlobalFree(vPD.hDevMode);
		   if(vPD.hDevNames)
		   	GlobalFree(vPD.hDevNames);

		   vPD.hDevMode 	= vPD.hDevNames = NULL;
		   vPD.lStructSize = sizeof(PRINTDLG);
		   vPD.hwndOwner 	= hwnd;
		   vPD.nCopies	= 1;
	       	   if (dwTemp == PDERR_LOADDRVFAILURE)
                     {
	       	       if (!fTemp)
                         {
                           fTemp = TRUE;
                           goto TryPrintSetupAgain;
                         }
                       else
                         {
	       	           AlertBox (vszLoadDrvFailed, (char *) NULL,
                                                       MB_OK | MB_ICONHAND);
                         }
                     }
	       }

               break;

          case IDCM_REMOVE:
               if (FDoDialog (IDD_REMOVE))
                    Remove ();
               break;

          /* Guy hit delete key - either shifted or unshifted. */
          case IDCM_DEL:

               /* If window with focus is not edit ctl, nop. */
               if ((hwndFocus = GetFocus()) == vhwnd2B)
                    break;

               /* Do something only if there is a non-null selection. */
               lSel = SendMessage (hwndFocus, EM_GETSEL, 0, 0L);
               if (LOWORD(lSel) != HIWORD(lSel))
                    {
                    /* If shifted delete, do a cut (which is a menu function.) */
                    if ((GetKeyState(VK_SHIFT) < 0) || (GetKeyState(VK_DELETE) >= 0))
                        {
                        HiliteMenuItem(vhwnd0, GetMenu(vhwnd0), IDCM_CUT, MF_HILITE | MF_BYCOMMAND);
                        SendMessage(hwndFocus, WM_CUT, (WORD)0, 0L);
                        HiliteMenuItem(vhwnd0, GetMenu(vhwnd0), IDCM_CUT, MF_BYCOMMAND);

                    /* Otherwise, do a clear (which is not a menu function.) */
                        }
                    else
                        SendMessage(hwndFocus, WM_CLEAR, (WORD)0, 0L);

                   }
               break;

          /* Note - Cut, Copy, and Paste are only enabled when
             one of the edit controls has the focus, so we know
             it's OK to just send the command to the edit control.
          */
          case IDCM_CUT:
               SendMessage (GetFocus (), WM_CUT, (WORD)0, 0L);
               break;

          case IDCM_COPY:
               SendMessage (GetFocus (), WM_COPY, (WORD)0, 0L);
               break;

          case IDCM_PASTE:
               SendMessage (GetFocus (), WM_PASTE, (WORD)0, 0L);
               break;

          case IDCM_DAY:
               DayMode (&vd3Sel);
               break;

	  case IDCM_MONTH:

	       vmScrollPos = 0;
	       hmScrollPos = 0;
	       MonthMode();
               break;

          case IDCM_TODAY:
               if (vfDayMode)
                    SwitchToDate (&vd3Cur);
               else
                   {
                   /* added setfocus to fix bug where if in another month,
                    * and focus in notes area, today's notes would get
                    * overwritten with the current notes. why? who knows!
                    */
                   CalSetFocus(vhwnd2B);
                   JumpDate (&vd3Cur);
                   }
               break;

          case IDCM_PREVIOUS:
               if (vfDayMode)
                    {
                    if ((dt = DtFromPd3 (&vd3Sel)) != DTFIRST)
                         {
                         GetD3FromDt (--dt, &vd3To);
                         SwitchToDate (&vd3To);
                         }
                    }
               else
                    {
		    /* Show the previous month . */
		    /* This  causes the new month window to be displayed
		       from week 1 */
		    vmScrollPos = 0;
		    SetScrollPos (vhwnd2B, SB_VERT, vmScrollPos,TRUE);
                    ShowMonthPrevNext (FALSE);
                    }
               break;

          case IDCM_NEXT:
               if (vfDayMode)
                    {
                    if ((dt = DtFromPd3 (&vd3Sel)) != DTLAST)
                         {
                         GetD3FromDt (++dt, &vd3To);
                         SwitchToDate (&vd3To);
                         }
                    }
               else
                    {
		    /* Show the next month. */
		    vmScrollPos = 0;
		    SetScrollPos (vhwnd2B, SB_VERT, vmScrollPos, TRUE);
                    ShowMonthPrevNext (TRUE);
                    }
               break;

          case IDCM_DATE:
               if (FDoDialog (IDD_DATE))
                    {
                    if (vfDayMode)
                         SwitchToDate (&vd3To);
                    else {
                         /* added setfocus to fix bug where if in another month,
                          * and focus in notes area, today's notes would get
                          * overwritten with the current notes. why? who knows!
                          */
                         CalSetFocus(vhwnd2B);
                         JumpDate (&vd3To);
                         }
                    }
               break;

          case IDCM_SET:
               AlarmToggle ();
               break;

          case IDCM_CONTROLS:
               if (FDoDialog (IDD_CONTROLS))
                    {
                    /* It's possible that the user just increased the
                       Early Ring period.  If so, it may be time for the
                       next alarm to go off.  Call AlarmCheck directly since
                       CalTimer won't do it until the minute changes, and
                       that might not be soon enough.
                       Note that shortening the Early Ring period does not
                       cause alarms that have previously gone off (due to
                       the older, longer Early Ring period) to go off again.
                       For example if the Early Ring period was 10, at 9:20
                       the 9:30 alarm went off.  If at 9:23 the user changes
                       the Early Ring period to 5 minutes, the 9:30 alarm
                       will not go off again at 9:25.  The user has already
                       seen the alarm.
                    */
                    AlarmCheck ();

                    /* Changing the alarm controls makes the file dirty.
                       Note that the user may not have actually changed
                       the settings, but he did push the OK button, and
                       that's close enough.  It would be a waste of code
                       to only set the dirty flag when the settings are
                       actually different.
		    */
                    vfDirty = TRUE;
                    }
               break;



	  case IDCM_MARK:
	       dt = DtFromPd3(&vd3Sel);    /* fetch selected day */
	       FSearchTdd (dt, &itdd);
	       pdd = TddLock() + itdd;
	       TddUnlock();

	       viMarkSymbol = pdd->fMarked;   /* set viMarkSymbol with active
					       marks on selected day */
	       /* show mark dialog */
	       fTemp =	DialogBox (vhInstance, MAKEINTRESOURCE (IDD_MARK),
				   vhwnd0, lpfnMark = MakeProcInstance
				   ( FnMarkDay, vhInstance));
               vhwndDialog = (HWND)NULL;

	       if (fTemp)
                  CmdMark ();

	       break;

          /* Go Do help.  Since menu items match numbers in help file,
           * no need to change them before calling help.
           */
          case IDCM_HELP:
               if(!WinHelp(hwnd, vszHelpFile, HELP_INDEX, 0L))
	       		AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
               break;

          case IDCM_USINGHELP:
               if(!WinHelp(hwnd, (LPSTR)NULL, HELP_HELPONHELP, 0L))
		       	AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
               break;

          case IDCM_SEARCH:
               if(!WinHelp(hwnd, vszHelpFile, HELP_PARTIALKEY, (DWORD)(LPSTR)""))
	       		AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
               break;


          case IDCM_SPECIALTIME:
               if (FDoDialog (IDD_SPECIALTIME))
                    {
		    if (vfInsert)
                         InsertSpecial ();
                    else
                         DeleteSpecial ();
                    }
               break;

          case IDCM_DAYSETTINGS:
               if (FDoDialog (IDD_DAYSETTINGS))
                    {
                    /* Changing the day settings makes the file dirty.
                       Note that the user may not have actually changed
                       the settings, but he did push the OK button, and
                       that's close enough.  It would be a waste of code
                       to only set the dirty flag when the settings are
                       actually different.
                    */
                    vfDirty = TRUE;

                    /* Redisplay the time since the clock format
                       may have been changed.
                    */
                    hDC = CalGetDC (vhwnd2A);
                    DispTime (hDC);
                    ReleaseDC (vhwnd2A, hDC);

                    if (vfDayMode)
                         {
                         /* Since the clock format, interval, and starting
                            hour all affect the day mode display, just
                            call DayMode to redisplay the whole works.
                         */
                         DayMode (&vd3Sel);
                         }
                    }
               break;

    /* Added new key functionality.  Ctrl+Home scrolls appointment
     * window to StartTime.  Ctrl+End scrolls to StartTime + 12 hours.
     * 26-Mar-1987.
     */
        case IDCM_START12:
                tmStart12 = vtmStart + 12 * 60; /* 12 hours later */
                if (tmStart12 > TMLAST-61)
                    tmStart12 = TMLAST-61;
                /* fall thru... */

        case IDCM_START:
            if (vfDayMode && (GetFocus() == vhwnd3))
                FScrollDay(SB_THUMBPOSITION,
                           ItmFromTm(idcm==IDCM_START ? vtmStart : tmStart12));
            break;
          }
     }
```

## Description

CalCommand - process menu command. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |
| `idcm` | Declared as `idcm`. See the source comment above. |
| `lParam` | Declared as `lParam`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `hwnd`, `idcm`, `lParam`.
- Calls detected in the body (see Calls section): `shellabout`, `fchecksave`, `cleanslate`, `opencal`, `alertbox`, `fsavefile`, `callsaveasdialog`, `fdodialog`, `print`, `remove`, `daymode`, `monthmode`, `switchtodate`, `calsetfocus`, `jumpdate`, `dtfrompd3`, `getd3fromdt`, `showmonthprevnext`, `alarmtoggle`, `alarmcheck`, `fsearchtdd`, `tddlock`, `tddunlock`, `cmdmark`, `insertspecial`, `deletespecial`, `calgetdc`, `disptime`, `fscrollday`, `itmfromtm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L285) | 285 | call | confirmed |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L337) | 337 | call | confirmed |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L340) | 340 | call | confirmed |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L408) | 408 | call | confirmed |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L418) | 418 | call | confirmed |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L431) | 431 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L293) | 293 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 285
		    {
		    /* A menu item has been selected. */
		    CalCommand (hwnd, wParam,lParam);
		    }
	       else
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 337
		      {
		        case SB_LINEUP:
                          CalCommand (vhwnd0, IDCM_PREVIOUS, lParam);
                          break;
			case SB_LINEDOWN:
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 340
                          break;
			case SB_LINEDOWN:
                          CalCommand (vhwnd0, IDCM_NEXT, lParam);
                          break;
                      }
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 408
                    if (LOWORD (lParam) >= vxcoLeftArrowFirst && LOWORD (lParam) < vxcoLeftArrowMax)
                        {
                        CalCommand (vhwnd0, IDCM_PREVIOUS, lParam);
                        break;
                        }
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 418
                    if (LOWORD (lParam) >= vxcoRightArrowFirst && LOWORD (lParam) < vxcoRightArrowMax)
                        {
                        CalCommand (vhwnd0, IDCM_NEXT, lParam);
                        break;
                        }
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 431
                        {
                        if (vfDayMode)
                            CalCommand (vhwnd0, IDCM_MONTH, lParam);
                        else
                            /* Switch back to today */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 293

/* From calcmd.c : */
VOID PASCAL     CalCommand (HWND, int, LONG);
BOOL PASCAL     FDoDialog (int);

```

## Calls

- [AlarmCheck](/functions/calendar/alarmcheck) — `VOID FAR PASCAL AlarmCheck ()`
- [AlarmToggle](/functions/calendar/alarmtoggle) — `VOID PASCAL AlarmToggle ()`
- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [CalGetDC](/functions/calendar/calgetdc) — `HDC PASCAL far CalGetDC (hwnd) HWND hwnd;`
- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) — `BOOL PASCAL CallSaveAsDialog ()`
- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [CleanSlate](/functions/calendar/cleanslate) — `VOID PASCAL CleanSlate (fShowDate) BOOL fShowDate;`
- [CmdMark](/functions/calendar/cmdmark) — `VOID PASCAL CmdMark ()`
- [DayMode](/functions/calendar/daymode) — `VOID PASCAL DayMode (pd3) D3 *pd3;`
- [DeleteSpecial](/functions/calendar/deletespecial) — `VOID PASCAL DeleteSpecial ()`
- [DispTime](/functions/calendar/disptime) — `VOID PASCAL far DispTime (hDC) HDC hDC;`
- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`
- [FCheckSave](/functions/calendar/fchecksave) — `BOOL PASCAL FCheckSave (fSysModal) BOOL fSysModal;`
- [FDoDialog](/functions/calendar/fdodialog) — `BOOL PASCAL FDoDialog (idd) int idd; /* Dialog id */`
- [FSaveFile](/functions/calendar/fsavefile) — `BOOL PASCAL FSaveFile (szFileSpec, fOverwrite) char *szFileSpec; /* Name of the file to save to. ANSI STRING. */ BOOL fOverwrite; /* TRUE means the old copy of the file with same name in the same directory as the new file should be overwritten by the new one if the Save is successful. */`
- [FScrollDay](/functions/calendar/fscrollday) — `BOOL PASCAL FScrollDay (code, posNew) int code; WORD posNew;`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [GetD3FromDt](/functions/calendar/getd3fromdt) — `VOID PASCAL GetD3FromDt (dt, pd3) DT dt; D3 *pd3;`
- [InsertSpecial](/functions/calendar/insertspecial) — `VOID PASCAL InsertSpecial ()`
- [ItmFromTm](/functions/calendar/itmfromtm) — `int PASCAL ItmFromTm (tmToMap) TM tmToMap;`
- [JumpDate](/functions/calendar/jumpdate) — `VOID PASCAL JumpDate (pd3) D3 *pd3;`
- [MonthMode](/functions/calendar/monthmode) — `VOID PASCAL MonthMode ()`
- [OpenCal](/functions/calendar/opencal) — `VOID PASCAL OpenCal ()`
- [Print](/functions/calendar/print) — `VOID FAR PASCAL Print ()`
- [Remove](/functions/calendar/remove) — `VOID PASCAL Remove ()`
- [ShellAbout](/functions/calendar/shellabout) — `PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon)`
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) — `VOID PASCAL ShowMonthPrevNext (BOOL fNext)`
- [SwitchToDate](/functions/calendar/switchtodate) — `VOID PASCAL SwitchToDate (pd3) D3 *pd3;`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [FDoDialog](/functions/calendar/fdodialog) (`WIN31/APPS/CALENDAR/CALCMD.C:414`)
