---
title: "CreateBrushes function reference · WIN31-docs"
description: "CreateBrushes */ Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 26 to 38 in the calendar module of WIN31-docs. Signature BOOL PASCAL CreateBrushes ()."
keywords: ["CreateBrushes", "CreateBrushes", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/createbrushes"
sidebar_label: "CreateBrushes"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CreateBrushes function reference \u00b7 WIN31-docs", "name": "CreateBrushes", "description": "CreateBrushes */ Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 26 to 38 in the calendar module of WIN31-docs. Signature BOOL PASCAL CreateBrushes ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/createbrushes", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CreateBrushes", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/createbrushes"}]}, {"@type": "SoftwareSourceCode", "name": "CreateBrushes", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L26-L38"}]}`}</script>
</Head>

# `CreateBrushes`

CreateBrushes */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCOLOR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L26-L38) |
| Line range | 26–38 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `8401f7fdf34fb517…` |
| Symbol ID | `CreateBrushes-c34d29e3` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L195), lines 195–195

## Signature

```c
BOOL PASCAL CreateBrushes ()
```

## Full definition

```c
BOOL PASCAL CreateBrushes ()

     {

     if (!(vhbrBackMain = CreateSolidBrush(GetSysColor (COLOR_APPWORKSPACE))))
            return FALSE;
     if (!(vhbrBackSub = CreateSolidBrush(GetSysColor (COLOR_WINDOW))))
        return FALSE;
     if (!(vhbrBorder = CreateSolidBrush(GetSysColor (COLOR_WINDOWFRAME))))
        return FALSE;

     return TRUE;
     }
```

## Description

CreateBrushes */

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `BOOL`.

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L591) | 591 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L146) | 146 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L195) | 195 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 591
	       */
	       DestroyBrushes ();
               CreateBrushes ();

               /* Repaint since AppWorkspace color may have changed */
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 146

     /* Create the brushes. */
     if (!CreateBrushes ())
        /* Destroy any brushes that were created on failure. */
        return CalTerminate(0);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 195

/* From calcolor.c : */
BOOL PASCAL     CreateBrushes (VOID);
VOID PASCAL     DestroyBrushes (VOID);
VOID PASCAL     PaintBack (HWND, HDC);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [DestroyBrushes](/functions/calendar/destroybrushes) (`WIN31/APPS/CALENDAR/CALCOLOR.C:43`)
- [PaintBack](/functions/calendar/paintback) (`WIN31/APPS/CALENDAR/CALCOLOR.C:58`)
- [CalGetDC](/functions/calendar/calgetdc) (`WIN31/APPS/CALENDAR/CALCOLOR.C:80`)
- [SetDefaultColors](/functions/calendar/setdefaultcolors) (`WIN31/APPS/CALENDAR/CALCOLOR.C:97`)
- [DrawAlarmBell](/functions/calendar/drawalarmbell) (`WIN31/APPS/CALENDAR/CALCOLOR.C:112`)
