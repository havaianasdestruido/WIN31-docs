---
title: "FinFunctions function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 299–661. Defined in WIN31/APPS/CALC/SCIFIN.C lines 299 to 661 in the calc module of WIN31-docs."
keywords: ["FinFunctions", "FinFunctions", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/finfunctions"
sidebar_label: "FinFunctions"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FinFunctions function reference \u00b7 WIN31-docs", "name": "FinFunctions", "description": "Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 299\u2013661. Defined in WIN31/APPS/CALC/SCIFIN.C lines 299 to 661 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/finfunctions", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "FinFunctions", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/finfunctions"}]}, {"@type": "SoftwareSourceCode", "name": "FinFunctions", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L299-L661"}]}`}</script>
</Head>

# `FinFunctions`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIFIN.C, lines 299–661.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L299-L661) |
| Line range | 299–661 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `97d538dc5a977595…` |
| Symbol ID | `FinFunctions-50955c1c` |

## Signature

```c
void FAR PASCAL FinFunctions (WORD wParam)
```

## Full definition

```c
void FAR PASCAL FinFunctions (WORD wParam)

{
   double fpTotal;  /* Total owing an amortized loan */
   double fpMonth;  /* Monthly payment on amortized loan */
   double fpOldBal; /* Old amortized loan balance */
   double fpRem;    /* Number of periods remaining */
   int nTemp;       /* Temporary copy of nFinDisp */
   register int i;  /* Counter */

   /* Set focus to the custom text control associated with the button
      pressed */

   SendDlgItemMessage (hgWnd,FINFORM + wParam - FINCHECK,WM_SETFOCUS,0,0L);
   nTemp = FINFORM + wParam - FINCHECK;

   /* Perform the appropriate financial calculation */

   switch (nFinMode) {

      case 0:

         /* Calculate simple interest */

         switch (wParam) {

            case FINCK1:

               /* Calculate P = FB / (1 + IR * N) */

               fpFinNum[1] = fpNum = fpFinNum[4] / 
                                     (1.0 + fpFinNum[2] * fpFinNum[3]);
               DisplayNum ();
               return;

            case FINCK2:

               /* Calculate IR = (FB - P) / (P * N) */

               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               if (fpFinNum[3] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 2,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpFinNum[2] = fpNum = (fpFinNum[4] - fpFinNum[1]) / 
                                     (fpFinNum[1] * fpFinNum[3]);
               DisplayNum ();
               return;

            case FINCK3:

               /* Calculate N = (FB - P) / (P * IR) */

               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpFinNum[3] = fpNum = (fpFinNum[4] - fpFinNum[1]) / 
                                     (fpFinNum[1] * fpFinNum[2]);
               DisplayNum ();
               return;

            case FINCK4:

               /* Calculate FB = P + P * IR * N */

               fpFinNum[4] = fpNum = fpFinNum[1] + 
                             fpFinNum[1] * fpFinNum[2] * fpFinNum[3];
               DisplayNum ();
               return;

            default:
            
               return;
         }

      case 1:

         /* Calculate compound interest */

         switch (wParam) {

            case FINCK1:

               /* Calculate PV=-(FV+PMT/IR*((1+IR)^N-1))/((1+IR)^N) */

               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpNum = -(fpFinNum[5] + fpFinNum[4] / fpFinNum[2] * 
                       (pow (1.0 + fpFinNum[2],fpFinNum[3]) - 1.0)) /
                       pow (1.0 + fpFinNum[2],fpFinNum[3]);
               fpFinNum[1] = fpNum;
               DisplayNum ();
               return;

            case FINCK2:

               /* Calculate IR = (FB / P)^(1/N) - 1 */

               if (fpFinNum[3] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 2,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpFinNum[2] = fpNum = pow (fpFinNum[4] / fpFinNum[1],
                                          1 / fpFinNum[3]) - 1.0;
               DisplayNum ();
               return;

            case FINCK3:

               /* Calculate N = ln (FB / P) / ln (1 + IR) */

               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpFinNum[3] = fpNum = log (fpFinNum[4] / fpFinNum[1]) /
                                     log (1.0 + fpFinNum[2]);
               DisplayNum ();
               return;

            case FINCK4:

               /* Calculate PMT=-IR*(FV+PV*(1+IR)^N)/((1+IR)^N-1) */

               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpNum = -fpFinNum[2] * (fpFinNum[5] + fpFinNum[1] *
                       pow (1.0 + fpFinNum[2],fpFinNum[3])) / 
                       (pow (1.0 + fpFinNum[2],fpFinNum[3]) - 1.0);
               fpFinNum[4] = fpNum;
               DisplayNum ();
               return;

            case FINCK5:

               /* Calculate FV=-PV*((1+IR)^N)-((1+IR)^N-1)/IR */

               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpNum = -fpFinNum[1] * pow (1.0 + fpFinNum[2],fpFinNum[3]) -
                       fpFinNum[4] * 
                       (pow (1.0 + fpFinNum[2],fpFinNum[3]) - 1.0) / 
                       fpFinNum[2];
               fpFinNum[5] = fpNum; 
               DisplayNum ();
               return;

            default:

               return;
         }

      case 2:

         /* Calculate periodic interest rate */

         switch (wParam) {

            case FINCK1:

               /* Calculate N = ln (APR + 1) / ln (PR + 1) */

               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpFinNum[1] = fpNum = log (fpFinNum[3] + 1.0) /
                                     log (fpFinNum[2] + 1.0);
               DisplayNum ();
               return;
               
            case FINCK2:

               /* Calculate PR = (APR + 1) ^ (1 / N) - 1 */

               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpFinNum[2] = fpNum = pow (fpFinNum[3] + 1.0,
                                          1.0 / fpFinNum[1]) - 1.0;
               DisplayNum ();
               return;

            case FINCK3:

               /* Calculate APR = (1 + PR) ^ N - 1 */

               fpFinNum[3] = fpNum = pow (1.0 + fpFinNum[2],
                                          fpFinNum[1]) - 1.0;
               DisplayNum ();
               return;

            default:

               return;
         }

      case 4:

         /* Calculate Amortization Schedule */

         switch (wParam) {

            case FINCK1:

               /* Calculate PV=-(PMT/IR*((1+IR)^NLEFT-1))/((1+IR)^NLEFT) */

               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpFinNum[1] = -(-fpFinNum[4] / fpFinNum[2] * 
                              (pow (1.0 + fpFinNum[2],fpFinNum[3]) - 1.0)) /
                              pow (1.0 + fpFinNum[2],fpFinNum[3]);
               fpNum = fpFinNum[1];
               nFinDisp = FINFORM;
               DisplayNum ();
               break;

            case FINCK3:

               /* Calculate N=ln(PMT/(IR*PV+PMT))/ln(1+IR) */

               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               if (fpFinNum[1] == 0.0 && fpFinNum[4] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
              
               /* Check for minimum payment */

               if (fpFinNum[2] * fpFinNum[1] - fpFinNum[4] >= 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 3,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_MINPAY);
                  return;
               }
 
               fpFinNum[3] = log (-fpFinNum[4] / (fpFinNum[2] * fpFinNum[1] -
                                  fpFinNum[4])) / log (1.0 + fpFinNum[2]);
               fpNum = fpFinNum[3];
               nFinDisp = FINFORM + 2;
               DisplayNum ();
               break;
               
            case FINCK4:

               /* Calculate PMT=IR*(PV*(1+IR)^N)/((1+IR)^N-1) */

               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
               fpFinNum[4] = fpFinNum[2] * (fpFinNum[1] *
                             pow (1.0 + fpFinNum[2],fpFinNum[3])) / 
                             (pow (1.0 + fpFinNum[2],fpFinNum[3]) - 1.0);
               fpNum = fpFinNum[4];
               nFinDisp = FINFORM + 3;
               DisplayNum ();
               break;

            default:
               return;
         }
         fpMonth = -fpFinNum[4];
         fpTotal = -fpMonth * fpFinNum[3];
         if (fpFinNum[5] == 0.0) {
            for (i = 6; i <= 9; i++)
               fpFinNum[i] = 0.0;
            fpFinNum[10] = fpFinNum[1];
         } else {

            /* Calculate PV=-(PMT/IR*((1+IR)^NLEFT-1))/((1+IR)^NLEFT) */

            fpRem = fpFinNum[3] - fpFinNum[5] + 1.0;
            fpOldBal = -(fpMonth / fpFinNum[2] * 
                       (pow (1.0 + fpFinNum[2],fpRem) - 1.0)) /
                       pow (1.0 + fpFinNum[2],fpRem);

            /* Calculate the principal and interest payments */

            fpFinNum[7] = fpOldBal * fpFinNum[2];
            fpFinNum[6] = -fpMonth - fpFinNum[7];
            fpFinNum[8] = fpFinNum[1] - fpOldBal + fpFinNum[6];
            fpFinNum[9] = -fpMonth * fpFinNum[5] - fpFinNum[8];
            fpFinNum[10] = fpOldBal - fpFinNum[6];
         }

         /* Display all the values */

         fpNum = fpFinNum[4];
         nFinDisp = FINFORM + 3;
         DisplayNum ();
         fpNum = fpFinNum[5];
         nFinDisp = FINFORM + 4;
         DisplayNum ();
         fpNum = fpFinNum[6];
         nFinDisp = FINFORM + 5;
         DisplayNum ();
         fpNum = fpFinNum[7];
         nFinDisp = FINFORM + 6;
         DisplayNum ();
         fpNum = fpFinNum[8];
         nFinDisp = FINFORM + 7;
         DisplayNum ();
         fpNum = fpFinNum[9];
         nFinDisp = FINFORM + 8;
         DisplayNum ();
         fpNum = fpFinNum[10];
         nFinDisp = FINFORM + 9;
         DisplayNum ();
         nFinDisp = nTemp;
         fpNum = fpFinNum[nFinDisp - FINFORM + 1];

         return;
      
      default:

         return;
   }
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `wParam` | Declared in the signature as `WORD wParam`. No further role is stated in the source comments. |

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
- Calls detected in the body (see Calls section): `displaynum`, `displayerror`.

## Used by

No references found in the documented scope. This does **not** mean the function is dead code: callers outside the generated module scope, indirect dispatch, and binary-only callers are not counted here.

## Usage examples

No use sites were detected in the documented scope.

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`
- [DisplayNum](/functions/calc/displaynum) — `void DisplayNum ()`

## Related

- [InitForms](/functions/calc/initforms) (`WIN31/APPS/CALC/SCIFIN.C:31`)
- [DrawFinButtons](/functions/calc/drawfinbuttons) (`WIN31/APPS/CALC/SCIFIN.C:89`)
- [SetFinText](/functions/calc/setfintext) (`WIN31/APPS/CALC/SCIFIN.C:131`)
- [SetFinComment](/functions/calc/setfincomment) (`WIN31/APPS/CALC/SCIFIN.C:228`)
