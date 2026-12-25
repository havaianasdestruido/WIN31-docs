---
title: "SignalHandler function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 306–330. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 306 to 330 in the calc module of WIN31-docs."
keywords: ["SignalHandler", "SignalHandler", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/signalhandler"
sidebar_label: "SignalHandler"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SignalHandler function reference \u00b7 WIN31-docs", "name": "SignalHandler", "description": "Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 306\u2013330. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 306 to 330 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/signalhandler", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "SignalHandler", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/signalhandler"}]}, {"@type": "SoftwareSourceCode", "name": "SignalHandler", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L306-L330"}]}`}</script>
</Head>

# `SignalHandler`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 306–330.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L306-L330) |
| Line range | 306–330 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `ff73fe81d64698b1…` |
| Symbol ID | `SignalHandler-265873e7` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L205), lines 205–205

## Signature

```c
void FAR cdecl SignalHandler ( iType, iCode) int iType, iCode ;
```

## Full definition

```c
void FAR cdecl SignalHandler ( iType, iCode) 

    int iType, iCode ;

    {
	     if  (iCode == FPE_ZERODIVIDE)
		  {
		      DisplayError (SCERR_DIVIDEZERO) ;
				return ;
		  }

	     if  (iCode == FPE_OVERFLOW)
		  {
		      DisplayError (SCERR_OVERFLOW) ;
				return ;
		  }

	     if  (iCode == FPE_UNDERFLOW)
		  {
		      DisplayError (SCERR_UNDERFLOW) ;
				return ;
		  }

		  DisplayError (SCERR_UNDEFINED) ;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `iType` | Declared in the signature as `iType`. No further role is stated in the source comments. |
| `iCode` | Declared in the signature as `iCode`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `void FAR cdecl`.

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`.
- Calls detected in the body (see Calls section): `displayerror`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L205) | 205 | call | confirmed |
| WinMain | [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L325) | 325 | address | possible |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCIMAIN.C, line 205


void FAR cdecl SignalHandler (int,int) ;

/**************************************************************************/
```

```c
// File: WIN31/APPS/CALC/SCIMAIN.C, line 325

	 /* set up the signal proc */
	 lpSignalHandler = MakeProcInstance ((FARPROC) SignalHandler,hInst) ;
	 signal (SIGFPE,(void (*)()) lpSignalHandler) ;

```

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`

## Related

- [SciCalcFunctions](/functions/calc/scicalcfunctions) (`WIN31/APPS/CALC/SCIFUNC.C:52`)
- [DisplayError](/functions/calc/displayerror) (`WIN31/APPS/CALC/SCIFUNC.C:272`)
- [matherr](/functions/calc/matherr) (`WIN31/APPS/CALC/SCIFUNC.C:291`)
- [EnableToggles](/functions/calc/enabletoggles) (`WIN31/APPS/CALC/SCIFUNC.C:333`)
