---
title: "FnDaySettings function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 517–629. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 517 to 629 in the calendar module of"
keywords: ["FnDaySettings", "FnDaySettings", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fndaysettings"
sidebar_label: "FnDaySettings"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnDaySettings function reference \u00b7 WIN31-docs", "name": "FnDaySettings", "description": "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 517\u2013629. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 517 to 629 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fndaysettings", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnDaySettings", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fndaysettings"}]}, {"@type": "SoftwareSourceCode", "name": "FnDaySettings", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L517-L629"}]}`}</script>
</Head>

# `FnDaySettings`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 517–629.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L517-L629) |
| Line range | 517–629 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `bc6471d69c43d291…` |
| Symbol ID | `FnDaySettings-01d2b312` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L306), lines 306–306

## Signature

```c
BOOL FAR PASCAL FnDaySettings (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;
```

## Full definition

```c
BOOL FAR PASCAL FnDaySettings (hwnd, message, wParam, lParam)
     HWND hwnd;
     unsigned message;
     WORD wParam;
     LONG lParam;
     {
     static int idcnInterval;
     static int idcnHourFormat;
     int    vfHour24New;
     int    iErr;
#ifdef DBCS
     char szTime [CCHTIMESZ + 6];   /* room for DBCS suffix */
#else
     char szTime [CCHTIMESZ];
#endif

     switch (message)
	  {
	  case WM_INITDIALOG:
	       /* Remember the window handle of the dialog for AlertBox. */
	       vhwndDialog = hwnd;

	       CheckRadioButton (hwnd, IDCN_HOUR12, IDCN_HOUR24,
		idcnHourFormat = IDCN_HOUR12 + vfHour24);
	       GetTimeSz (vtmStart, szTime);
	       SetDlgItemText (hwnd, IDCN_STARTINGTIME, (LPSTR)szTime);

	       /* We want the current setting of interval to be checked,
		  and we want the interval group of radio buttons to have
		  the focus.  It doesn't work to call CheckRadioButton
		  here and then let Windows set the focus to the first
		  TABGRP in the dialog box, since when it sets the focus,
		  it also sends us a message to check the first button in
		  the group (so we would always get 15 checked instead
		  of the current setting).  So we do our own SetFocus
		  to the interval button we want to check.  We then return
		  FALSE to tell Windows that we have done our own SetFocus.
	       */
	       CalSetFocus (GetDlgItem (hwnd, idcnInterval = IDCN_MIN15 +
		vmdInterval));
	       return (FALSE);

	  case WM_COMMAND:
	       switch (wParam)
		    {
		    case IDOK:
			 GetDlgItemText (hwnd, IDCN_STARTINGTIME,
                                         (LPSTR)szTime, CCHTIMESZ);
			 /* Note - FGetTmFromTimeSz does not affect
			    vtmStart if it returns FALSE (i.e., if it detects
			    an error in the time string).
			 */
			 if ((iErr = FGetTmFromTimeSz (szTime, &vtmStart)) < 0)
			      {
			      /* Error in time - put up message box. */
			      DateTimeAlert(FALSE, iErr);

			      /* Don't end the dialog - they will have to
				 enter a proper time or cancel.
			      */
			      /* line added to fix keyboard hang problem
				 while running under 3.0 ver 1.11 */
			      CalSetFocus (GetDlgItem (hwnd, IDCN_STARTINGTIME));
			      break;
			      }

			 vfHour24New = idcnHourFormat - IDCN_HOUR12;
                         if (vfHour24 != vfHour24New)
                            {
			    vfHour24 = vfHour24New;
			    InitTimeDate(vhInstance, vfHour24 ? GTS_24HOUR : GTS_12HOUR);
                             }

			 switch (vmdInterval = idcnInterval - IDCN_MIN15)
			      {
			      case MDINTERVAL15:
				   vcMinInterval = 15;
				   break;

			      case MDINTERVAL30:
				   vcMinInterval = 30;
				   break;

			      case MDINTERVAL60:
				   vcMinInterval = 60;
				   break;
			      }
			 EndDialog (hwnd, TRUE);
			 break;

		    case IDCANCEL:
			 EndDialog (hwnd, FALSE);
			 break;

		    case IDCN_MIN15:
		    case IDCN_MIN30:
		    case IDCN_MIN60:
			 CheckRadioButton (hwnd, IDCN_MIN15, IDCN_MIN60,
                                           idcnInterval = wParam);
			 break;

		    case IDCN_HOUR12:
		    case IDCN_HOUR24:
			 CheckRadioButton (hwnd, IDCN_HOUR12, IDCN_HOUR24,
			  idcnHourFormat = wParam);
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
- Calls detected in the body (see Calls section): `gettimesz`, `calsetfocus`, `fgettmfromtimesz`, `datetimealert`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L306) | 306 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 306
BOOL PASCAL     ProcessDlgText(BOOL);
int  PASCAL     ChangeToPM ( TM *);
BOOL FAR PASCAL FnDaySettings (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnMarkDay ( HWND, unsigned, WORD, LONG); /* added 11/8/88 */
BOOL PASCAL     cIsChLegal (int);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [DateTimeAlert](/functions/calendar/datetimealert) — `VOID PASCAL DateTimeAlert(fDate, iErr) BOOL fDate; int iErr;`
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) — `int PASCAL FGetTmFromTimeSz (sz, ptm) char *sz; /* INPUT - ASCII time string. */ TM *ptm; /* OUTPUT - converted time - unchanged if we return FALSE. */`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
- [FnControls](/functions/calendar/fncontrols) (`WIN31/APPS/CALENDAR/CALCMD2.C:280`)
- [FnSpecialTime](/functions/calendar/fnspecialtime) (`WIN31/APPS/CALENDAR/CALCMD2.C:356`)
- [FnMarkDay](/functions/calendar/fnmarkday) (`WIN31/APPS/CALENDAR/CALCMD2.C:641`)
- [AlertBox](/functions/calendar/alertbox) (`WIN31/APPS/CALENDAR/CALCMD2.C:715`)
- [MergeStrings](/functions/calendar/mergestrings) (`WIN31/APPS/CALENDAR/CALCMD2.C:743`)
- [AddDefExt](/functions/calendar/adddefext) (`WIN31/APPS/CALENDAR/CALCMD2.C:795`)
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) (`WIN31/APPS/CALENDAR/CALCMD2.C:815`)
- [FCheckSave](/functions/calendar/fchecksave) (`WIN31/APPS/CALENDAR/CALCMD2.C:833`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
