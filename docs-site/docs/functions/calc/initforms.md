---
title: "InitForms function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 31–72. Defined in WIN31/APPS/CALC/SCIFIN.C lines 31 to 72 in the calc module of WIN31-docs."
keywords: ["InitForms", "InitForms", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/initforms"
sidebar_label: "InitForms"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "InitForms function reference \u00b7 WIN31-docs", "name": "InitForms", "description": "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 31\u201372. Defined in WIN31/APPS/CALC/SCIFIN.C lines 31 to 72 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/initforms", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "InitForms", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/initforms"}]}, {"@type": "SoftwareSourceCode", "name": "InitForms", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L31-L72"}]}`}</script>
</Head>

# `InitForms`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 31–72.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L31-L72) |
| Line range | 31–72 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `19c4ebbc1cb9883c…` |
| Symbol ID | `InitForms-65092d3b` |

## Signature

```c
void FAR PASCAL InitForms (void)
```

## Full definition

```c
void FAR PASCAL InitForms (void)

{
   register int i; /* Counter */

   for (i = 0; i < NUMFORMS; i++) {
      hfs[i] = FindResource (hInst,MAKEINTRESOURCE (i + 1),
                             MAKEINTRESOURCE (FINGROUP)); 
      if (!hfs[i]) {

#ifdef DEBUG
         OutputDebugString ("SCICALC: InitForms: FindResource failed.");
#endif

         fs[i] = NULL;
         continue;
      }
      hfs[i] = LoadResource (hInst,hfs[i]);
      if (!hfs[i]) {

#ifdef DEBUG
         OutputDebugString ("SCICALC: InitForms: LoadResource failed.");
#endif

         fs[i] = NULL;
         continue;
      }
      fs[i] = (FINSTRUCT FAR *) LockResource (hfs[i]);
      if (!fs[i]) {

#ifdef DEBUG
         OutputDebugString ("SCICALC: InitForms: LockResource failed.");
#endif

         continue;
      }
   }

   /* Initialize financial calculator mode */

   nFinMode = 0;
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `void FAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`.
- Calls detected in the body (see Calls section): `outputdebugstring`.

## Used by

No references found in the documented scope. This does **not** mean the function is dead code: callers outside the generated module scope, indirect dispatch, and binary-only callers are not counted here.

## Usage examples

No use sites were detected in the documented scope.

## Calls

- [OutputDebugString](/functions/calc/outputdebugstring) — `PASCAL OutputDebugString(LPSTR)`

## Related

- [DrawFinButtons](/functions/calc/drawfinbuttons) (`WIN31/APPS/CALC/SCIFIN.C:89`)
- [SetFinText](/functions/calc/setfintext) (`WIN31/APPS/CALC/SCIFIN.C:131`)
- [SetFinComment](/functions/calc/setfincomment) (`WIN31/APPS/CALC/SCIFIN.C:228`)
- [FinFunctions](/functions/calc/finfunctions) (`WIN31/APPS/CALC/SCIFIN.C:299`)
