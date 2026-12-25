---
title: "FnDate function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 225–274. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 225 to 274 in the calendar module of"
keywords: ["FnDate", "FnDate", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fndate"
sidebar_label: "FnDate"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnDate function reference \u00b7 WIN31-docs", "name": "FnDate", "description": "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 225\u2013274. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 225 to 274 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fndate", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnDate", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fndate"}]}, {"@type": "SoftwareSourceCode", "name": "FnDate", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L225-L274"}]}`}</script>
</Head>

# `FnDate`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 225–274.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L225-L274) |
| Line range | 225–274 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2059503a4e3598c7…` |
| Symbol ID | `FnDate-c6f0fed9` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L300), lines 300–300

## Signature

```c
BOOL FAR PASCAL FnDate (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;
```

## Full definition

```c
BOOL FAR PASCAL FnDate (hwnd, message, wParam, lParam)
     HWND hwnd;
     unsigned message;
     WORD wParam;
     LONG lParam;
     {
     char szDate [CCHDASHDATE];
     int    iErr;

     switch (message)
	  {
	  case WM_INITDIALOG:
	       /* Remember the window handle of the dialog for AlertBox. */
	       vhwndDialog = hwnd;

	       SetDlgItemText (hwnd, IDCN_TODATE, (LPSTR)"");
	       return (TRUE);

	  case WM_COMMAND:
	       switch (wParam)
		    {
		    case IDOK:
                         GetDlgItemText (hwnd, IDCN_TODATE, (LPSTR)szDate, CCHDASHDATE);

			 if ((iErr = FD3FromDateSz (szDate, &vd3To)) == 0)
			      EndDialog (hwnd, TRUE);
			 else
			      {
			      /* Error in date - put up message box. */
			      DateTimeAlert(TRUE, iErr);
			      /* line added to fix keyboard hang problem
				 when running under 1.11 */
			      CalSetFocus (GetDlgItem(hwnd, IDCN_TODATE));
                              /* Select entire contents of edit control. */
                              /*  16 July 1989  Clark Cyr                */
                              SendDlgItemMessage(hwnd, IDCN_TODATE, EM_SETSEL,
                                                         0, MAKELONG(0, 32767));
			      }
			 break;

		    case IDCANCEL:
			 EndDialog (hwnd, FALSE);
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
- Calls detected in the body (see Calls section): `fd3fromdatesz`, `datetimealert`, `calsetfocus`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L300) | 300 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 300
BOOL FAR PASCAL FnSaveAs (HWND, unsigned, WORD, LONG);
VOID PASCAL     GetRangeOfDates (HWND);
BOOL FAR PASCAL FnDate (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnControls (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnSpecialTime (HWND, unsigned, WORD, LONG);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [DateTimeAlert](/functions/calendar/datetimealert) — `VOID PASCAL DateTimeAlert(fDate, iErr) BOOL fDate; int iErr;`
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) — `BOOL PASCAL FD3FromDateSz (sz, pd3) char *sz; /* INPUT - ASCII date string. */ D3 *pd3; /* OUTPUT - converted date. Unchanged if we return FALSE. */`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnControls](/functions/calendar/fncontrols) (`WIN31/APPS/CALENDAR/CALCMD2.C:280`)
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
