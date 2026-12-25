---
title: "MemErrorMessage function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIMENU.C, lines 41–45. Defined in WIN31/APPS/CALC/SCIMENU.C lines 41 to 45 in the calc module of WIN31-docs."
keywords: ["MemErrorMessage", "MemErrorMessage", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/memerrormessage"
sidebar_label: "MemErrorMessage"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "MemErrorMessage function reference \u00b7 WIN31-docs", "name": "MemErrorMessage", "description": "Function defined in WIN31/APPS/CALC/SCIMENU.C, lines 41\u201345. Defined in WIN31/APPS/CALC/SCIMENU.C lines 41 to 45 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/memerrormessage", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "MemErrorMessage", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/memerrormessage"}]}, {"@type": "SoftwareSourceCode", "name": "MemErrorMessage", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L41-L45"}]}`}</script>
</Head>

# `MemErrorMessage`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIMENU.C, lines 41–45.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L41-L45) |
| Line range | 41–45 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `029e883578ad1fcb…` |
| Symbol ID | `MemErrorMessage-0a12e9e0` |

## Signature

```c
void NEAR PASCAL MemErrorMessage(void)
```

## Full definition

```c
void NEAR PASCAL MemErrorMessage(void)
{
	MessageBeep(0);
	MessageBox(hgWnd,rgpsz[IDS_STATMEM],NULL,MB_OK|MB_ICONHAND);
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `void NEAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `hgWnd`, `NEAR`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| MenuFunctions | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L234) | 234 | call | confirmed |
| MenuFunctions | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L260) | 260 | call | confirmed |
| MenuFunctions | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L265) | 265 | call | confirmed |
| MenuFunctions | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L270) | 270 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCIMENU.C, line 234
            /* Start the About Box.                                       */
            if(ShellAbout(hgWnd, rgpsz[IDS_CALC], rgpsz[IDS_CREDITS], LoadIcon(hInst, (LPSTR)"SC")) == -1)
	    	MemErrorMessage();
	
            break;
```

```c
// File: WIN31/APPS/CALC/SCIMENU.C, line 260
        case IDM_USEHELP:
            if(!WinHelp(hgWnd, (LPSTR)NULL, HELP_HELPONHELP, 0L))
	    	MemErrorMessage();
	    		    break;

```

```c
// File: WIN31/APPS/CALC/SCIMENU.C, line 265
        case IDM_INDEX:
            if(!WinHelp(hgWnd, (LPSTR) rgpsz[IDS_HELPFILE], HELP_INDEX, 0L))
	    	MemErrorMessage();
            break;

```

```c
// File: WIN31/APPS/CALC/SCIMENU.C, line 270
        case IDM_SEARCH:
	    if(!WinHelp(hgWnd, rgpsz[IDS_HELPFILE], HELP_PARTIALKEY, (DWORD)(LPSTR)""))
	    	MemErrorMessage();
            break;
        }
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [MenuFunctions](/functions/calc/menufunctions) (`WIN31/APPS/CALC/SCIMENU.C:47`)
