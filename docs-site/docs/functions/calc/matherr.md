---
title: "matherr function reference · WIN31-docs"
description: "Routine to handle general math errors coming from the math library. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 291 to 302 in the calc module of WIN31-docs."
keywords: ["matherr", "matherr", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/matherr"
sidebar_label: "matherr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "matherr function reference \u00b7 WIN31-docs", "name": "matherr", "description": "Routine to handle general math errors coming from the math library. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 291 to 302 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/matherr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "matherr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/matherr"}]}, {"@type": "SoftwareSourceCode", "name": "matherr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L291-L302"}]}`}</script>
</Head>

# `matherr`

Routine to handle general math errors coming from the math library.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L291-L302) |
| Line range | 291–302 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `86f7d352e865dd09…` |
| Symbol ID | `matherr-b97e0b94` |
| libclang USR | `c:@F@matherr` |

## Signature

```c
int matherr(x) struct exception *x;
```

## Full definition

```c
int matherr(x)
    struct exception *x;
    {
    short          nErr=x->type;

    if (nErr==DOMAIN || nErr==OVERFLOW || nErr==UNDERFLOW)
        DisplayError (nErr);
    else
        DisplayError (SCERR_UNDEFINED); /* General error.                 */

    return TRUE;
    }
```

## Description

Routine to handle general math errors coming from the math library. */ Frees app from checking domains on sines, logs, etc. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `x` | Declared as `x`. See the source comment above. |

### Returns

Returns a value of the declared type `int`.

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
- Global(s) declared for this file referenced by name in the body: `x`.
- Calls detected in the body (see Calls section): `displayerror`.

## Used by

No references found in the documented scope. This does **not** mean the function is dead code: callers outside the generated module scope, indirect dispatch, and binary-only callers are not counted here.

## Usage examples

No use sites were detected in the documented scope.

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`

## Related

- [SciCalcFunctions](/functions/calc/scicalcfunctions) (`WIN31/APPS/CALC/SCIFUNC.C:52`)
- [DisplayError](/functions/calc/displayerror) (`WIN31/APPS/CALC/SCIFUNC.C:272`)
- [SignalHandler](/functions/calc/signalhandler) (`WIN31/APPS/CALC/SCIFUNC.C:306`)
- [EnableToggles](/functions/calc/enabletoggles) (`WIN31/APPS/CALC/SCIFUNC.C:333`)
