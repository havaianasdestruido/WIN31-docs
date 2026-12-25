---
title: "DrawFinButtons function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 89–116. Defined in WIN31/APPS/CALC/SCIFIN.C lines 89 to 116 in the calc module of WIN31-docs."
keywords: ["DrawFinButtons", "DrawFinButtons", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/drawfinbuttons"
sidebar_label: "DrawFinButtons"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DrawFinButtons function reference \u00b7 WIN31-docs", "name": "DrawFinButtons", "description": "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 89\u2013116. Defined in WIN31/APPS/CALC/SCIFIN.C lines 89 to 116 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/drawfinbuttons", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "DrawFinButtons", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/drawfinbuttons"}]}, {"@type": "SoftwareSourceCode", "name": "DrawFinButtons", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L89-L116"}]}`}</script>
</Head>

# `DrawFinButtons`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 89–116.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L89-L116) |
| Line range | 89–116 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2df25d92a7bb463a…` |
| Symbol ID | `DrawFinButtons-a97b6833` |

## Signature

```c
void FAR PASCAL DrawFinButtons (HDC hDC)
```

## Full definition

```c
void FAR PASCAL DrawFinButtons (HDC hDC)

{
   LPRECT lprc;    /* Pointer to button group rectangle */
   register int i; /* Counter */
   HFONT hFont;    /* Storage for font previously selected in hDC */

   lprc = &gs[NUMGROUPS - 1]->rc;

   if (!RectVisible (hDC,lprc))
      return;

   /* Fill the group rectangle with the background color so we erase the
      old buttons */

   PatB (hDC,lprc->left,lprc->top,lprc->right - lprc->left,
         lprc->bottom - lprc->top,dwColors[7]);
   
   if (hDlgFont)
      hFont = SelectObject (hDC,hDlgFont);

   for (i = 0; i < fs[nFinMode]->nNumEntry; i++)
      if (*(fs[nFinMode]->bExtra + i * 2 * sizeof (int)))
         FlipButton (hDC,NUMGROUPS - 1,i,FALSE);

   if (hDlgFont && hFont)
      SelectObject (hDC,hFont);
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hDC` | Declared in the signature as `HDC hDC`. No further role is stated in the source comments. |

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

## Used by

No references found in the documented scope. This does **not** mean the function is dead code: callers outside the generated module scope, indirect dispatch, and binary-only callers are not counted here.

## Usage examples

No use sites were detected in the documented scope.

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [InitForms](/functions/calc/initforms) (`WIN31/APPS/CALC/SCIFIN.C:31`)
- [SetFinText](/functions/calc/setfintext) (`WIN31/APPS/CALC/SCIFIN.C:131`)
- [SetFinComment](/functions/calc/setfincomment) (`WIN31/APPS/CALC/SCIFIN.C:228`)
- [FinFunctions](/functions/calc/finfunctions) (`WIN31/APPS/CALC/SCIFIN.C:299`)
