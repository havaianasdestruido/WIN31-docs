---
title: "CheckButtonEnable function reference · WIN31-docs"
description: "CheckButtonEnable - Enable specified button if edit field not null, disable the button if the edit Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 815 to 826 in"
keywords: ["CheckButtonEnable", "CheckButtonEnable", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/checkbuttonenable"
sidebar_label: "CheckButtonEnable"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CheckButtonEnable function reference \u00b7 WIN31-docs", "name": "CheckButtonEnable", "description": "CheckButtonEnable - Enable specified button if edit field not null, disable the button if the edit Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 815 to 826 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/checkbuttonenable", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CheckButtonEnable", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/checkbuttonenable"}]}, {"@type": "SoftwareSourceCode", "name": "CheckButtonEnable", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L815-L826"}]}`}</script>
</Head>

# `CheckButtonEnable`

CheckButtonEnable - Enable specified button if edit field not null, disable the button if the edit field is null.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L815-L826) |
| Line range | 815–826 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `a2603d5770ae89e3…` |
| Symbol ID | `CheckButtonEnable-b6b13cb5` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L313), lines 313–313

## Signature

```c
VOID PASCAL CheckButtonEnable (hwnd, idButton, message) HWND hwnd; int idButton; unsigned message;
```

## Full definition

```c
VOID PASCAL CheckButtonEnable (hwnd, idButton, message)
     HWND hwnd;
     int  idButton;
     unsigned message;
     {
     if (message == EN_CHANGE)
	  {
	  EnableWindow (GetDlgItem (hwnd, idButton),
	   (SendMessage (GetDlgItem (hwnd, IDCN_EDIT),
	   WM_GETTEXTLENGTH, 0, 0L)));
	  }
     }
```

## Description

CheckButtonEnable - Enable specified button if edit field not null, disable the button if the edit field is null.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |
| `idButton` | Declared as `idButton`. See the source comment above. |
| `message` | Declared as `message`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hwnd`, `message`, `hwnd`, `message`, `hwnd`, `message`, `hwnd`, `message`, `hwnd`, `message`, `hwnd`, `message`, `hwnd`, `idButton`, `message`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L389) | 389 | call | confirmed |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L390) | 390 | call | confirmed |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L410) | 410 | call | confirmed |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L412) | 412 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L313) | 313 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 389

	       /* Enable or disable the Insert and Delete buttons. */
	       CheckButtonEnable (hwnd, IDCN_INSERT, EN_CHANGE);
	       CheckButtonEnable (hwnd, IDCN_DELETE, EN_CHANGE);

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 390
	       /* Enable or disable the Insert and Delete buttons. */
	       CheckButtonEnable (hwnd, IDCN_INSERT, EN_CHANGE);
	       CheckButtonEnable (hwnd, IDCN_DELETE, EN_CHANGE);

	       /* Check if the display is in 24Hr format; If so, disable the
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 410
		    {
		    case IDCN_EDIT:
			 CheckButtonEnable (hwnd, IDCN_INSERT,
			  HIWORD (lParam));
			 CheckButtonEnable (hwnd, IDCN_DELETE,
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 412
			 CheckButtonEnable (hwnd, IDCN_INSERT,
			  HIWORD (lParam));
			 CheckButtonEnable (hwnd, IDCN_DELETE,
			  HIWORD (lParam));
			 break;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 313
VOID PASCAL     ConvertUpperSz (char *);
VOID PASCAL     AddDefExt (LPSTR);
VOID PASCAL     CheckButtonEnable (HWND, int, unsigned);
BOOL PASCAL     FCheckSave (BOOL);
VOID PASCAL     RecordEdits (VOID);
```

## Calls

No calls to documented-scope functions were detected in this body.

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
- [FCheckSave](/functions/calendar/fchecksave) (`WIN31/APPS/CALENDAR/CALCMD2.C:833`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
