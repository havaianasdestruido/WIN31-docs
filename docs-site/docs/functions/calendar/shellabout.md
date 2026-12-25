---
title: "ShellAbout function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/CALCMD.C, lines Defined in WIN31/APPS/CALENDAR/CALCMD.C lines 22 to 22 in the"
keywords: ["ShellAbout", "ShellAbout", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/shellabout"
sidebar_label: "ShellAbout"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ShellAbout function reference \u00b7 WIN31-docs", "name": "ShellAbout", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/CALCMD.C, lines Defined in WIN31/APPS/CALENDAR/CALCMD.C lines 22 to 22 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/shellabout", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ShellAbout", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/shellabout"}]}, {"@type": "SoftwareSourceCode", "name": "ShellAbout", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L22"}]}`}</script>
</Head>

# `ShellAbout`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/CALCMD.C, lines 22–22.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L22) |
| Line range | 22–22 |
| Module | [calendar](/modules/calendar) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | None detected |
| Source hash (SHA-256) | `a7e559bdabbd9acf…` |
| Symbol ID | `ShellAbout-bb3bbbf8` |

## Signature

```c
PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon);
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hWnd` | Declared in the signature as `HWND hWnd`. No further role is stated in the source comments. |
| `szApp` | Declared in the signature as `LPSTR szApp`. No further role is stated in the source comments. |
| `szOtherStuff` | Declared in the signature as `LPSTR szOtherStuff`. No further role is stated in the source comments. |
| `hIcon` | Declared in the signature as `HICON hIcon`. No further role is stated in the source comments. |

### Returns

Prototype only: the return type comes from the declaration; see the linked definition page if one exists in this documentation set.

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| MenuFunctions | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L233) | 233 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L22) | 22 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L53) | 53 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCIMENU.C, line 233
        case IDM_ABOUT:
            /* Start the About Box.                                       */
            if(ShellAbout(hgWnd, rgpsz[IDS_CALC], rgpsz[IDS_CREDITS], LoadIcon(hInst, (LPSTR)"SC")) == -1)
	    	MemErrorMessage();
	
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 22
extern char szComma[];

extern int FAR PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon);

/**** CalCommand - process menu command. */
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 53
	  {
          case IDCM_ABOUT:
               ShellAbout(hwnd, vrgsz[IDS_CALENDAR], "", 
                          LoadIcon(GetWindowWord(hwnd, GWW_HINSTANCE), MAKEINTRESOURCE(1)));
               break;
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CalCommand](/functions/calendar/calcommand) (`WIN31/APPS/CALENDAR/CALCMD.C:26`)
- [FDoDialog](/functions/calendar/fdodialog) (`WIN31/APPS/CALENDAR/CALCMD.C:414`)
