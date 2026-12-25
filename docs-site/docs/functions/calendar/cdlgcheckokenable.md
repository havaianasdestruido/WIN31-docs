---
title: "cDlgCheckOkEnable function reference · WIN31-docs"
description: "** Enable ok button in a dialog box if and only if edit item contains text. Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 315 to 323 in the calendar module"
keywords: ["cDlgCheckOkEnable", "cDlgCheckOkEnable", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/cdlgcheckokenable"
sidebar_label: "cDlgCheckOkEnable"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "cDlgCheckOkEnable function reference \u00b7 WIN31-docs", "name": "cDlgCheckOkEnable", "description": "** Enable ok button in a dialog box if and only if edit item contains text. Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 315 to 323 in the calendar module", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgcheckokenable", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "cDlgCheckOkEnable", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgcheckokenable"}]}, {"@type": "SoftwareSourceCode", "name": "cDlgCheckOkEnable", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L315-L323"}]}`}</script>
</Head>

# `cDlgCheckOkEnable`

** Enable ok button in a dialog box if and only if edit item contains text.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L315-L323) |
| Line range | 315–323 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `bb1bc811e509eac1…` |
| Symbol ID | `cDlgCheckOkEnable-1441bf25` |

## Signature

```c
void PASCAL cDlgCheckOkEnable(hwnd, idEdit, message) HWND hwnd; int idEdit; unsigned message;
```

## Full definition

```c
void PASCAL cDlgCheckOkEnable(hwnd, idEdit, message)
HWND	hwnd;
int	idEdit;
unsigned message;
{
    if (message == EN_CHANGE) {
	EnableWindow(GetDlgItem(hwnd, IDOK), (SendMessage(GetDlgItem(hwnd, idEdit), WM_GETTEXTLENGTH, 0, 0L)));
    }
}
```

## Description

** Enable ok button in a dialog box if and only if edit item contains text. Edit item must have id of idEditSave */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |
| `idEdit` | Declared as `idEdit`. See the source comment above. |
| `message` | Declared as `message`. See the source comment above. |

### Returns

No value is returned (the declaration has no non-void return type).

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
- Build conditions enclosing this definition: #if 0.
- Global(s) declared for this file referenced by name in the body: `hwnd`, `hwnd`, `idEdit`, `message`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| cDlgfnOpen | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L300) | 300 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 300

	case IDCN_EDIT:
	    cDlgCheckOkEnable(hwnd, idEditSave, HIWORD(lParam));
	    break;

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [cDlgOpen](/functions/calendar/cdlgopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:84`)
- [cDlgfnOpen](/functions/calendar/cdlgfnopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:116`)
- [cDlgAddCorrectExtension](/functions/calendar/cdlgaddcorrectextension) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:327`)
- [cDlgCheckFilename](/functions/calendar/cdlgcheckfilename) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:373`)
- [cIsChLegal](/functions/calendar/cischlegal) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:509`)
- [cFSearchSpec](/functions/calendar/cfsearchspec) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:536`)
