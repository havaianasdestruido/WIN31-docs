---
title: "DestroyAbortWnd function reference · WIN31-docs"
description: "Enable Tiled window, THEN destroy dialog window. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 1037 to 1042 in the calendar module of WIN31-docs."
keywords: ["DestroyAbortWnd", "DestroyAbortWnd", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/destroyabortwnd"
sidebar_label: "DestroyAbortWnd"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DestroyAbortWnd function reference \u00b7 WIN31-docs", "name": "DestroyAbortWnd", "description": "Enable Tiled window, THEN destroy dialog window. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 1037 to 1042 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/destroyabortwnd", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DestroyAbortWnd", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/destroyabortwnd"}]}, {"@type": "SoftwareSourceCode", "name": "DestroyAbortWnd", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1037-L1042"}]}`}</script>
</Head>

# `DestroyAbortWnd`

Enable Tiled window, THEN destroy dialog window.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1037-L1042) |
| Line range | 1037–1042 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2c0aee6d25246f1a…` |
| Symbol ID | `DestroyAbortWnd-98a8a74e` |
| libclang USR | `c:@F@DestroyAbortWnd` |

## Signature

```c
DestroyAbortWnd()
```

## Full definition

```c
DestroyAbortWnd()
{
    EnableWindow (vhwnd0, TRUE);
    DestroyWindow (vhwndAbortPrint);
    vhwndAbortPrint = NULL;
}
```

## Description

Enable Tiled window, THEN destroy dialog window. */

### Parameters

This function declares no parameters.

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
- Global(s) declared for this file referenced by name in the body: `vhwndAbortPrint`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| EndPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L963) | 963 | call | confirmed |
| FnDlgAbortPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1016) | 1016 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 963
      */
     if(!vfAbortPrint)
	DestroyAbortWnd();

     DeleteDC (vhDCPrint);
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 1016
	  case WM_COMMAND:
	       vfAbortPrint = TRUE;
	       DestroyAbortWnd();
	       vhwndAbortPrint = NULL;
	       return (TRUE);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FnPrint](/functions/calendar/fnprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:98`)
- [Print](/functions/calendar/print) (`WIN31/APPS/CALENDAR/CALPRINT.C:144`)
- [atopix](/functions/calendar/atopix) (`WIN31/APPS/CALENDAR/CALPRINT.C:336`)
- [PrintDate](/functions/calendar/printdate) (`WIN31/APPS/CALENDAR/CALPRINT.C:370`)
- [PrintHeading](/functions/calendar/printheading) (`WIN31/APPS/CALENDAR/CALPRINT.C:557`)
- [PrintBlankLn](/functions/calendar/printblankln) (`WIN31/APPS/CALENDAR/CALPRINT.C:592`)
- [PrintLine](/functions/calendar/printline) (`WIN31/APPS/CALENDAR/CALPRINT.C:608`)
- [PrintHeaderFooter](/functions/calendar/printheaderfooter) (`WIN31/APPS/CALENDAR/CALPRINT.C:650`)
- [TranslateString](/functions/calendar/translatestring) (`WIN31/APPS/CALENDAR/CALPRINT.C:707`)
- [NewPage](/functions/calendar/newpage) (`WIN31/APPS/CALENDAR/CALPRINT.C:882`)
- [BeginPrint](/functions/calendar/beginprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:902`)
- [EndPrint](/functions/calendar/endprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:950`)
- [FnProcAbortPrint](/functions/calendar/fnprocabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:977`)
- [FnDlgAbortPrint](/functions/calendar/fndlgabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:1001`)
- [CalPrintAlert](/functions/calendar/calprintalert) (`WIN31/APPS/CALENDAR/CALPRINT.C:1045`)
- [GetPrinterDC](/functions/calendar/getprinterdc) (`WIN31/APPS/CALENDAR/CALPRINT.C:1077`)
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) (`WIN31/APPS/CALENDAR/CALPRINT.C:1142`)
