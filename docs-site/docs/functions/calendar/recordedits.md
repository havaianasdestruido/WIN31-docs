---
title: "RecordEdits function reference · WIN31-docs"
description: "RecordEdits - if the notes or the appointment description edit control has the focus, record the Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 885 to 893 in"
keywords: ["RecordEdits", "RecordEdits", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/recordedits"
sidebar_label: "RecordEdits"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "RecordEdits function reference \u00b7 WIN31-docs", "name": "RecordEdits", "description": "RecordEdits - if the notes or the appointment description edit control has the focus, record the Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 885 to 893 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/recordedits", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "RecordEdits", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/recordedits"}]}, {"@type": "SoftwareSourceCode", "name": "RecordEdits", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L885-L893"}]}`}</script>
</Head>

# `RecordEdits`

RecordEdits - if the notes or the appointment description edit control has the focus, record the contents of the edit control without changing the focus.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L885-L893) |
| Line range | 885–893 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `c7a11453dcde56e6…` |
| Symbol ID | `RecordEdits-2d9b9904` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L315), lines 315–315

## Signature

```c
VOID PASCAL RecordEdits ()
```

## Full definition

```c
VOID PASCAL RecordEdits ()
     {
     register HWND hwndFocus;

     if ((hwndFocus = GetFocus ()) == vhwnd2C)
	  StoreNotes ();
     else if (hwndFocus == vhwnd3)
	  StoreQd ();
     }
```

## Description

RecordEdits - if the notes or the appointment description edit control has the focus, record the contents of the edit control without changing the focus.

### Parameters

This function declares no parameters.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`.
- Calls detected in the body (see Calls section): `storenotes`, `storeqd`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FCheckSave | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L840) | 840 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L198) | 198 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L315) | 315 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 840
      */

     RecordEdits ();

     if (vfDirty)
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 198
        it was, so we don't do a CalSetFocus ((HWND)NULL) here.
      */
     RecordEdits ();


```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 315
VOID PASCAL     CheckButtonEnable (HWND, int, unsigned);
BOOL PASCAL     FCheckSave (BOOL);
VOID PASCAL     RecordEdits (VOID);
VOID PASCAL     DateTimeAlert(BOOL, int);
BOOL PASCAL     far MergeStrings();
```

## Calls

- [StoreNotes](/functions/calendar/storenotes) — `VOID PASCAL StoreNotes ()`
- [StoreQd](/functions/calendar/storeqd) — `VOID PASCAL StoreQd ()`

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
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
