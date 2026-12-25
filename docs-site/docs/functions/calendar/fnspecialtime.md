---
title: "FnSpecialTime function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 356–510. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 356 to 510 in the calendar module of"
keywords: ["FnSpecialTime", "FnSpecialTime", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fnspecialtime"
sidebar_label: "FnSpecialTime"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnSpecialTime function reference \u00b7 WIN31-docs", "name": "FnSpecialTime", "description": "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 356\u2013510. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 356 to 510 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnspecialtime", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnSpecialTime", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnspecialtime"}]}, {"@type": "SoftwareSourceCode", "name": "FnSpecialTime", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L356-L510"}]}`}</script>
</Head>

# `FnSpecialTime`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 356–510.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L356-L510) |
| Line range | 356–510 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `595e630301af74b4…` |
| Symbol ID | `FnSpecialTime-bc46c2ba` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L302), lines 302–302

## Signature

```c
BOOL FAR PASCAL FnSpecialTime (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;
```

## Full definition

```c
BOOL FAR PASCAL FnSpecialTime (hwnd, message, wParam, lParam)
     HWND hwnd;
     unsigned message;
     WORD wParam;
     LONG lParam;
     {
     static int idcheck;
#ifdef DBCS
     char szTime [CCHTIMESZ + 6];   /* room for DBCS suffix */
#else
     char szTime [CCHTIMESZ];
#endif
     register char *szError;
     register TM tm;
     int	iErr;

     switch (message)
	  {
	  case WM_INITDIALOG:
	       /* Remember the window handle of the dialog for AlertBox. */
	       vhwndDialog = hwnd;

	       /* If the currently selected appointment is not for a regular
		  time, put the time into the edit control as the default.
		  This makes it easy for the user to delete the special time.
	       */
	       if ((tm = vtld [vlnCur].tm) % vcMinInterval != 0)
		    {
		    GetTimeSz (tm, szTime);
		    SetDlgItemText (hwnd, IDCN_EDIT, (LPSTR)szTime);
		    }

	       /* Enable or disable the Insert and Delete buttons. */
	       CheckButtonEnable (hwnd, IDCN_INSERT, EN_CHANGE);
	       CheckButtonEnable (hwnd, IDCN_DELETE, EN_CHANGE);

	       /* Check if the display is in 24Hr format; If so, disable the
	        * AM/PM radio buttons;
		* Fix for Bug #5447 --SANKAR-- 10-19-89;
		*/
	       if(vfHour24)
	         {
		   EnableWindow(GetDlgItem(hwnd, IDCN_AM), FALSE);
		   EnableWindow(GetDlgItem(hwnd, IDCN_PM), FALSE);
		 }
	       else
	           CheckRadioButton (hwnd, IDCN_AM, IDCN_PM, viAMorPM);
	       return (TRUE);

	  case WM_COMMAND:

	       switch (wParam)
		    {
		    case IDCN_EDIT:
			 CheckButtonEnable (hwnd, IDCN_INSERT,
			  HIWORD (lParam));
			 CheckButtonEnable (hwnd, IDCN_DELETE,
			  HIWORD (lParam));
			 break;

		    case IDCANCEL:
			 EndDialog (hwnd, FALSE);
			 break;

		    case IDCN_AM:
		    case IDCN_PM:
			 viAMorPM = wParam;
			 CheckRadioButton (hwnd, IDCN_AM, IDCN_PM, wParam);
			 break;

		    case IDOK:
		    case IDCN_INSERT:
			 vfInsert = TRUE;
			 szError = vszTimeAlreadyInUse;
			 goto InsDel;

		    case IDCN_DELETE:
			 vfInsert = FALSE;
			 szError = vszNoSuchTime;
InsDel:

			 GetDlgItemText (hwnd, IDCN_EDIT,
			  (LPSTR)szTime, CCHTIMESZ);
			 if ((iErr = FGetTmFromTimeSz (szTime, &vtmSpecial)) < 0)
			      {
			      /* Error in time - put up message box. */
			      DateTimeAlert(FALSE, iErr);
			      /* Don't end the dialog - they will have to
				 enter a proper time or cancel.
			      */
			      CalSetFocus (GetDlgItem (hwnd, IDCN_EDIT));

			      break;
			      }

			 /* If we are in 24Hr format, then we should not allow
			  * the AM/PM radiobuttons to override;
			  * Fix for Bug #5447 --SANKAR-- 10-19-89
			  */
			 if(!vfHour24)
			   {
			     /* AM or PM value on radiobutton overrides
			        text text in edit window */

                             if (vtmSpecial < TWELVEHOURS)
                               {
                                 if (viAMorPM == IDCN_PM)
                                     vtmSpecial += TWELVEHOURS;
                               }
                             else if (vtmSpecial > TWELVEHOURS)
                               {
                                 if (viAMorPM == IDCN_AM)
                                     vtmSpecial -= TWELVEHOURS;
                               }
			   }

			 /* Don't allow a regular time to be inserted or
			    deleted.  Note
			    that it's possible for the special time bit for
			    a regular time to be set, but it still can't
			    be deleted.  For example, while the interval
			    in 60, insert a special time of 8:30.  Then
			    switch the interval to 30.	While the interval
			    is 30 (or 15), the 8:30 time cannot be deleted.
			 */
			 if (vtmSpecial % vcMinInterval == 0)
			      {
			      /* Not a special time. */
			      AlertBox (vszNotSpecialTime,
			       (char *)NULL, MB_APPLMODAL | MB_OK
			       | MB_ICONASTERISK);
			      break;
			      }

			 /* Don't allow insert if time already in tqr.
			    Don't allow delete if time not in tqr.
			    OK to use bitwise xor since TRUE == 1 and
			    FALSE == 0.
			 */
			 if (!(FSearchTqr (vtmSpecial) ^ vfInsert))
			      {
			      AlertBox (szError, (char *)NULL,
			       MB_APPLMODAL | MB_OK| MB_ICONASTERISK);
			      break;
			      }

			 EndDialog (hwnd, TRUE);
			 break;
		    }
	       return (TRUE);
	  }

     /* Tell Windows we did not process the message. */
     return (FALSE);
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared in the signature as `hwnd`. No further role is stated in the source comments. |
| `message` | Declared in the signature as `message`. No further role is stated in the source comments. |
| `wParam` | Declared in the signature as `wParam`. No further role is stated in the source comments. |
| `lParam` | Declared in the signature as `lParam`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `BOOL FAR PASCAL`.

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

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `PASCAL`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `iErr`.
- Calls detected in the body (see Calls section): `gettimesz`, `checkbuttonenable`, `fgettmfromtimesz`, `datetimealert`, `calsetfocus`, `alertbox`, `fsearchtqr`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L302) | 302 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 302
BOOL FAR PASCAL FnDate (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnControls (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnSpecialTime (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnPageSetup (HWND, unsigned, WORD, LONG);
BOOL PASCAL     ProcessDlgText(BOOL);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) — `VOID PASCAL CheckButtonEnable (hwnd, idButton, message) HWND hwnd; int idButton; unsigned message;`
- [DateTimeAlert](/functions/calendar/datetimealert) — `VOID PASCAL DateTimeAlert(fDate, iErr) BOOL fDate; int iErr;`
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) — `int PASCAL FGetTmFromTimeSz (sz, ptm) char *sz; /* INPUT - ASCII time string. */ TM *ptm; /* OUTPUT - converted time - unchanged if we return FALSE. */`
- [FSearchTqr](/functions/calendar/fsearchtqr) — `BOOL PASCAL FSearchTqr (tm) TM tm;`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
- [FnControls](/functions/calendar/fncontrols) (`WIN31/APPS/CALENDAR/CALCMD2.C:280`)
- [FnDaySettings](/functions/calendar/fndaysettings) (`WIN31/APPS/CALENDAR/CALCMD2.C:517`)
- [FnMarkDay](/functions/calendar/fnmarkday) (`WIN31/APPS/CALENDAR/CALCMD2.C:641`)
- [AlertBox](/functions/calendar/alertbox) (`WIN31/APPS/CALENDAR/CALCMD2.C:715`)
- [MergeStrings](/functions/calendar/mergestrings) (`WIN31/APPS/CALENDAR/CALCMD2.C:743`)
- [AddDefExt](/functions/calendar/adddefext) (`WIN31/APPS/CALENDAR/CALCMD2.C:795`)
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) (`WIN31/APPS/CALENDAR/CALCMD2.C:815`)
- [FCheckSave](/functions/calendar/fchecksave) (`WIN31/APPS/CALENDAR/CALCMD2.C:833`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
