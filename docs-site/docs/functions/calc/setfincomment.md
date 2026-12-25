---
title: "SetFinComment function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 228–282. Defined in WIN31/APPS/CALC/SCIFIN.C lines 228 to 282 in the calc module of WIN31-docs."
keywords: ["SetFinComment", "SetFinComment", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/setfincomment"
sidebar_label: "SetFinComment"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetFinComment function reference \u00b7 WIN31-docs", "name": "SetFinComment", "description": "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 228\u2013282. Defined in WIN31/APPS/CALC/SCIFIN.C lines 228 to 282 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setfincomment", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "SetFinComment", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setfincomment"}]}, {"@type": "SoftwareSourceCode", "name": "SetFinComment", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L228-L282"}]}`}</script>
</Head>

# `SetFinComment`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 228–282.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L228-L282) |
| Line range | 228–282 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `589ed1bb84f87cd0…` |
| Symbol ID | `SetFinComment-faf85f85` |

## Signature

```c
void FAR PASCAL SetFinComment (int nComment)
```

## Full definition

```c
void FAR PASCAL SetFinComment (int nComment)

{
   register int i; /* Counter */
   LPSTR lpTemp;   /* Pointer to string to display in window */
   HWND hTemp;     /* Temporary window handle */
   RECT rc;        /* Rect for converting dialog to client area units */

   if (nCalc != 2) {
   
      /* Hide comment window */

      hTemp = GetDlgItem (hgWnd,FINCOMMENT);
      if (hTemp)
         ShowWindow (hTemp,SW_HIDE);
      return;
   }

   hTemp = GetDlgItem (hgWnd,FINCOMMENT);
   if (!hTemp)
      return;

   /* Set comment window text */

   if (nComment == -1) {
      SetWindowText (hTemp,szBlank);
      ShowWindow (hTemp,SW_HIDE);
      return;
   }

   /* Locate correct comment */

   lpTemp = (LPSTR) (fs[nFinMode]->bExtra + fs[nFinMode]->nNumEntry *
                     2 * sizeof (int));
   lpTemp += lstrlen (lpTemp) + 1;

   for (i = 0; i < nComment; i++) {
      lpTemp += lstrlen (lpTemp) + 1;
      lpTemp += lstrlen (lpTemp) + 1;
   }
   lpTemp += lstrlen (lpTemp) + 1;

   ShowWindow (hTemp,SW_HIDE);
   SetWindowText (hTemp,lpTemp);

   /* Reposition the comment window so that is it underneath the last form */

   rc.left = 130;
   rc.right = 280;
   rc.top = 25 + fs[nFinMode]->nNumEntry * 14;
   rc.bottom = rc.top + 12;
   MapDialogRect (hgWnd,&rc);
   SetWindowPos (hTemp,NULL,rc.left,rc.top,rc.right - rc.left,
                 rc.bottom - rc.top,SWP_SHOWWINDOW | SWP_NOACTIVATE);
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `nComment` | Declared in the signature as `int nComment`. No further role is stated in the source comments. |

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
- Calls detected in the body (see Calls section): `lstrlen`.

## Used by

No references found in the documented scope. This does **not** mean the function is dead code: callers outside the generated module scope, indirect dispatch, and binary-only callers are not counted here.

## Usage examples

No use sites were detected in the documented scope.

## Calls

- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

- [InitForms](/functions/calc/initforms) (`WIN31/APPS/CALC/SCIFIN.C:31`)
- [DrawFinButtons](/functions/calc/drawfinbuttons) (`WIN31/APPS/CALC/SCIFIN.C:89`)
- [SetFinText](/functions/calc/setfintext) (`WIN31/APPS/CALC/SCIFIN.C:131`)
- [FinFunctions](/functions/calc/finfunctions) (`WIN31/APPS/CALC/SCIFIN.C:299`)
