---
title: "SetFinText function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 131–211. Defined in WIN31/APPS/CALC/SCIFIN.C lines 131 to 211 in the calc module of WIN31-docs."
keywords: ["SetFinText", "SetFinText", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/setfintext"
sidebar_label: "SetFinText"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetFinText function reference \u00b7 WIN31-docs", "name": "SetFinText", "description": "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 131\u2013211. Defined in WIN31/APPS/CALC/SCIFIN.C lines 131 to 211 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setfintext", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "SetFinText", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setfintext"}]}, {"@type": "SoftwareSourceCode", "name": "SetFinText", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L131-L211"}]}`}</script>
</Head>

# `SetFinText`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 131–211.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L131-L211) |
| Line range | 131–211 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `7684c51daaba53de…` |
| Symbol ID | `SetFinText-dc8e3863` |

## Signature

```c
void FAR PASCAL SetFinText (void)
```

## Full definition

```c
void FAR PASCAL SetFinText (void)

{
   register int i; /* Counter */
   LPSTR lpTemp;   /* Pointer to string to display in window */
   HWND hTemp;     /* Temporary window handle */
   int nTemp;      /* Temporary copy of nFinDisp */
   double fpTemp;  /* Temporary copy of fpNum */
   LONG lStyle;    /* Window style bits */

   if (nCalc != 2) {

      /* Disable all the windows */

      hTemp = GetDlgItem (hgWnd,FINTITLE);
      if (hTemp)
         ShowWindow (hTemp,SW_HIDE);
      for (i = 0; i < MAXVARS; i++) {
         hTemp = GetDlgItem (hgWnd,FINVAR + i);
         if (hTemp)
            ShowWindow (hTemp,SW_HIDE);
         hTemp = GetDlgItem (hgWnd,FINFORM + i);
         if (hTemp)
            ShowWindow (hTemp,SW_HIDE);
      }
      return;
   }
   
   /* Set the form title */

   lpTemp = (LPSTR) (fs[nFinMode]->bExtra + fs[nFinMode]->nNumEntry *
                     2 * sizeof (int));
   hTemp = GetDlgItem (hgWnd,FINTITLE);
   if (hTemp) {
      SetWindowText (hTemp,lpTemp);
      ShowWindow (hTemp,SW_SHOW);
   }
   lpTemp += lstrlen (lpTemp) + 1;

   /* Set the variable titles and values */

   nTemp = nFinDisp;
   fpTemp = fpNum;
   for (i = 0; i < fs[nFinMode]->nNumEntry; i++) {
      hTemp = GetDlgItem (hgWnd,FINVAR + i);
      if (hTemp) { 
         SetWindowText (hTemp,lpTemp);
         ShowWindow (hTemp,SW_SHOW);
      }
      hTemp = GetDlgItem (hgWnd,FINFORM + i);
      if (hTemp) {
         nFinDisp = FINFORM + i;
         fpNum = fpFinNum[i + 1];
         lStyle = GetWindowLong (hTemp,GWL_STYLE);
         if (nTemp == FINFORM + i)
            lStyle &= ~SS_DISABLED;
         else
            lStyle |= SS_DISABLED;
         SetWindowLong (hTemp,GWL_STYLE,lStyle);
         DisplayNum ();
         ShowWindow (hTemp,SW_SHOW);
         EnableWindow (hTemp,*((LPINT) (fs[nFinMode]->bExtra + sizeof (int) +
                                        i * 2 * sizeof (int))));
      }
      lpTemp += lstrlen (lpTemp) + 1;
      lpTemp += lstrlen (lpTemp) + 1;
   }
   nFinDisp = nTemp;
   fpNum = fpTemp;

   /* Hide the unused variable titles and values */

   for (i = fs[nFinMode]->nNumEntry; i < MAXVARS; i++) {
      hTemp = GetDlgItem (hgWnd,FINVAR + i);
      if (hTemp)
         ShowWindow (hTemp,SW_HIDE);
      hTemp = GetDlgItem (hgWnd,FINFORM + i);
      if (hTemp) 
         ShowWindow (hTemp,SW_HIDE);
   }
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
- Calls detected in the body (see Calls section): `lstrlen`, `displaynum`.

## Used by

No references found in the documented scope. This does **not** mean the function is dead code: callers outside the generated module scope, indirect dispatch, and binary-only callers are not counted here.

## Usage examples

No use sites were detected in the documented scope.

## Calls

- [DisplayNum](/functions/calc/displaynum) — `void DisplayNum ()`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

- [InitForms](/functions/calc/initforms) (`WIN31/APPS/CALC/SCIFIN.C:31`)
- [DrawFinButtons](/functions/calc/drawfinbuttons) (`WIN31/APPS/CALC/SCIFIN.C:89`)
- [SetFinComment](/functions/calc/setfincomment) (`WIN31/APPS/CALC/SCIFIN.C:228`)
- [FinFunctions](/functions/calc/finfunctions) (`WIN31/APPS/CALC/SCIFIN.C:299`)
