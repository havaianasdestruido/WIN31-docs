---
title: "FnControls function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 280–349. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 280 to 349 in the calendar module of"
keywords: ["FnControls", "FnControls", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fncontrols"
sidebar_label: "FnControls"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnControls function reference \u00b7 WIN31-docs", "name": "FnControls", "description": "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 280\u2013349. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 280 to 349 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fncontrols", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnControls", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fncontrols"}]}, {"@type": "SoftwareSourceCode", "name": "FnControls", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L280-L349"}]}`}</script>
</Head>

# `FnControls`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 280–349.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L280-L349) |
| Line range | 280–349 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `6e716cad9dd83a22…` |
| Symbol ID | `FnControls-10fde89b` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L301), lines 301–301

## Signature

```c
BOOL FAR PASCAL FnControls (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;
```

## Full definition

```c
BOOL FAR PASCAL FnControls (hwnd, message, wParam, lParam)
     HWND hwnd;
     unsigned message;
     WORD wParam;
     LONG lParam;
     {
     static BOOL fSound;
     static WORD cMinEarlyRing;

     BOOL fOk;

     switch (message)
	  {
	  case WM_INITDIALOG:
	       /* Remember the window handle of the dialog for AlertBox. */
	       vhwndDialog = hwnd;

	       CheckDlgButton (hwnd, IDCN_SOUND, fSound = vfSound);
	       SetDlgItemInt (hwnd, IDCN_EARLYRING,
		cMinEarlyRing = vcMinEarlyRing, FALSE);
	       return (TRUE);

	  case WM_COMMAND:
	       switch (wParam)
		    {
		    case IDOK:
			 cMinEarlyRing = GetDlgItemInt (hwnd, IDCN_EARLYRING,
			  (BOOL FAR *)&fOk, FALSE);

			 if (!fOk || cMinEarlyRing > 10)
			      {
			      /* The value didn't parse or it's not within
				 range.  Put up an error message.
			      */
			      AlertBox (vszBadEarlyRing,
			       (char *)NULL,
			       MB_APPLMODAL | MB_OK | MB_ICONASTERISK);

			      /* Don't end the dialog - they will have to
				 enter a proper time or cancel.
			      */
			      /* line added to fix keyboard hanging problem
				 in ver 1.11 */
			      CalSetFocus (GetDlgItem( hwnd, IDCN_EARLYRING));
			      break;
			      }

			 /* Assign the new values. */
			 vfSound = fSound;
			 vcMinEarlyRing = cMinEarlyRing;

			 EndDialog (hwnd, TRUE);
			 break;

		    case IDCANCEL:
			 EndDialog (hwnd, FALSE);
			 break;

		    case IDCN_SOUND:
			 CheckDlgButton (hwnd, IDCN_SOUND,
			  !IsDlgButtonChecked (hwnd, IDCN_SOUND));
			 fSound = !fSound;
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
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `PASCAL`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`, `message`.
- Calls detected in the body (see Calls section): `alertbox`, `calsetfocus`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L301) | 301 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 301
VOID PASCAL     GetRangeOfDates (HWND);
BOOL FAR PASCAL FnDate (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnControls (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnSpecialTime (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnPageSetup (HWND, unsigned, WORD, LONG);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
- [FnSpecialTime](/functions/calendar/fnspecialtime) (`WIN31/APPS/CALENDAR/CALCMD2.C:356`)
- [FnDaySettings](/functions/calendar/fndaysettings) (`WIN31/APPS/CALENDAR/CALCMD2.C:517`)
- [FnMarkDay](/functions/calendar/fnmarkday) (`WIN31/APPS/CALENDAR/CALCMD2.C:641`)
- [AlertBox](/functions/calendar/alertbox) (`WIN31/APPS/CALENDAR/CALCMD2.C:715`)
- [MergeStrings](/functions/calendar/mergestrings) (`WIN31/APPS/CALENDAR/CALCMD2.C:743`)
- [AddDefExt](/functions/calendar/adddefext) (`WIN31/APPS/CALENDAR/CALCMD2.C:795`)
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) (`WIN31/APPS/CALENDAR/CALCMD2.C:815`)
- [FCheckSave](/functions/calendar/fchecksave) (`WIN31/APPS/CALENDAR/CALCMD2.C:833`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
