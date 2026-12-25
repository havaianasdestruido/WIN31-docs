---
title: "FnMarkDay function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 641–709. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 641 to 709 in the calendar module of"
keywords: ["FnMarkDay", "FnMarkDay", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fnmarkday"
sidebar_label: "FnMarkDay"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnMarkDay function reference \u00b7 WIN31-docs", "name": "FnMarkDay", "description": "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 641\u2013709. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 641 to 709 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnmarkday", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnMarkDay", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnmarkday"}]}, {"@type": "SoftwareSourceCode", "name": "FnMarkDay", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L641-L709"}]}`}</script>
</Head>

# `FnMarkDay`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 641–709.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L641-L709) |
| Line range | 641–709 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `0cfdae624ce29936…` |
| Symbol ID | `FnMarkDay-36d40e06` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L307), lines 307–307

## Signature

```c
BOOL FAR PASCAL FnMarkDay ( hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;
```

## Full definition

```c
BOOL FAR PASCAL FnMarkDay ( hwnd, message, wParam, lParam)
    HWND hwnd;
    unsigned message;
    WORD wParam;
    LONG  lParam;
    {
    BOOL checkbutton = FALSE;

    switch (message)
	{
	case WM_INITDIALOG:

	    /* check buttons corresp. to active marks on selected day */

	    CheckDlgButton( hwnd, IDCN_MARKBOX,  (viMarkSymbol & MARK_BOX));
	    CheckDlgButton( hwnd, IDCN_MARKPARENTHESES, (viMarkSymbol & MARK_PARENTHESES));
	    CheckDlgButton( hwnd, IDCN_MARKCIRCLE, (viMarkSymbol & MARK_CIRCLE));
	    CheckDlgButton( hwnd, IDCN_MARKCROSS, (viMarkSymbol & MARK_CROSS));
	    CheckDlgButton( hwnd, IDCN_MARKUNDERSCORE, (viMarkSymbol & MARK_UNDERSCORE));

	    CalSetFocus (GetDlgItem (hwnd, IDCN_MARKBOX));
	    return FALSE;

	case WM_COMMAND:
	    switch (wParam)
		{
		case IDOK:

		    viMarkSymbol = 0; /* clear existing bit pattern. This
				      is done so that only the marks specified
				      in dialog will appear on current day */

		    /* bits corresp. to selected mark symbols are set in MarkSymbol */

		    if (IsDlgButtonChecked(hwnd, IDCN_MARKBOX))
			viMarkSymbol |= MARK_BOX;

		    if (IsDlgButtonChecked(hwnd, IDCN_MARKPARENTHESES))
			viMarkSymbol |= MARK_PARENTHESES;

		    if (IsDlgButtonChecked(hwnd, IDCN_MARKCIRCLE))
			viMarkSymbol |= MARK_CIRCLE;

		    if (IsDlgButtonChecked(hwnd, IDCN_MARKCROSS))
			viMarkSymbol |= MARK_CROSS;

		    if (IsDlgButtonChecked(hwnd, IDCN_MARKUNDERSCORE))
			viMarkSymbol |= MARK_UNDERSCORE;

		    EndDialog (hwnd, TRUE);

		    break;

		case IDCANCEL:
		    EndDialog (hwnd, FALSE);
		    break;

		default :
		    return FALSE;
		} /* switch wParam */
            break;

	default :
            return FALSE;

	} /* switch message */
    return TRUE;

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
- Calls detected in the body (see Calls section): `calsetfocus`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L307) | 307 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 307
int  PASCAL     ChangeToPM ( TM *);
BOOL FAR PASCAL FnDaySettings (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnMarkDay ( HWND, unsigned, WORD, LONG); /* added 11/8/88 */
BOOL PASCAL     cIsChLegal (int);
BOOL PASCAL     cFSearchSpec (char *);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
- [FnControls](/functions/calendar/fncontrols) (`WIN31/APPS/CALENDAR/CALCMD2.C:280`)
- [FnSpecialTime](/functions/calendar/fnspecialtime) (`WIN31/APPS/CALENDAR/CALCMD2.C:356`)
- [FnDaySettings](/functions/calendar/fndaysettings) (`WIN31/APPS/CALENDAR/CALCMD2.C:517`)
- [AlertBox](/functions/calendar/alertbox) (`WIN31/APPS/CALENDAR/CALCMD2.C:715`)
- [MergeStrings](/functions/calendar/mergestrings) (`WIN31/APPS/CALENDAR/CALCMD2.C:743`)
- [AddDefExt](/functions/calendar/adddefext) (`WIN31/APPS/CALENDAR/CALCMD2.C:795`)
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) (`WIN31/APPS/CALENDAR/CALCMD2.C:815`)
- [FCheckSave](/functions/calendar/fchecksave) (`WIN31/APPS/CALENDAR/CALCMD2.C:833`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
