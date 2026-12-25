---
title: "DateTimeAlert function reference · WIN31-docs"
description: "Display error when user types date or time in wrong Format */ Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 898 to 937 in the calendar module of WIN31-docs."
keywords: ["DateTimeAlert", "DateTimeAlert", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/datetimealert"
sidebar_label: "DateTimeAlert"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DateTimeAlert function reference \u00b7 WIN31-docs", "name": "DateTimeAlert", "description": "Display error when user types date or time in wrong Format */ Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 898 to 937 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/datetimealert", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DateTimeAlert", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/datetimealert"}]}, {"@type": "SoftwareSourceCode", "name": "DateTimeAlert", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L898-L937"}]}`}</script>
</Head>

# `DateTimeAlert`

Display error when user types date or time in wrong Format */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L898-L937) |
| Line range | 898–937 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `c54197c7b73fb8d0…` |
| Symbol ID | `DateTimeAlert-4efb4e23` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L316), lines 316–316

## Signature

```c
VOID PASCAL DateTimeAlert(fDate, iErr) BOOL fDate; int iErr;
```

## Full definition

```c
VOID PASCAL DateTimeAlert(fDate, iErr)
    BOOL    fDate;
    int     iErr;
    {
    char    sz[256];
    char    *pch1;
    char    *pch2 = 0;
    DOSDATE dd;

    switch (iErr)
        {
	/* Range error only occurs for dates */
	case PD_ERRRANGE:
	    pch1 = vrgsz[IDS_DATERANGE];
	    break;

	case PD_ERRSUBRANGE:
	    pch1 = vrgsz[fDate ? IDS_DATESUBRANGE : IDS_TIMESUBRANGE];
	    break;

	case PD_ERRFORMAT:
	    pch1 = fDate ? vrgsz[IDS_BADDATE] : vrgsz[IDS_BADTIME];
	    pch2 = sz;
	    if (fDate)
		{
		dd.month = vd3Sel.wMonth + 1;
		dd.day = vd3Sel.wDay + 1;
		dd.year = vd3Sel.wYear + 1980;
#ifdef JAPAN
		GetDateString(&dd, pch2, GDS_LONG);
#else
		GetDateString(&dd, pch2, GDS_SHORT);
#endif
		}
	    else
		GetTimeSz(vftCur.tm, pch2);
	    break;
        }
    AlertBox (pch1, pch2, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
    }
```

## Description

Display error when user types date or time in wrong Format */

### Parameters

| Parameter | Notes |
| --- | --- |
| `fDate` | Declared as `fDate`. See the source comment above. |
| `iErr` | Declared as `iErr`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `sz`, `fDate`, `iErr`.
- Calls detected in the body (see Calls section): `gettimesz`, `alertbox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FnDate | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L254) | 254 | call | confirmed |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L442) | 442 | call | confirmed |
| FnDaySettings | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L572) | 572 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L316) | 316 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 254
			      {
			      /* Error in date - put up message box. */
			      DateTimeAlert(TRUE, iErr);
			      /* line added to fix keyboard hang problem
				 when running under 1.11 */
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 442
			      {
			      /* Error in time - put up message box. */
			      DateTimeAlert(FALSE, iErr);
			      /* Don't end the dialog - they will have to
				 enter a proper time or cancel.
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 572
			      {
			      /* Error in time - put up message box. */
			      DateTimeAlert(FALSE, iErr);

			      /* Don't end the dialog - they will have to
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 316
BOOL PASCAL     FCheckSave (BOOL);
VOID PASCAL     RecordEdits (VOID);
VOID PASCAL     DateTimeAlert(BOOL, int);
BOOL PASCAL     far MergeStrings();
BOOL PASCAL	CallSaveAsDialog ();
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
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
