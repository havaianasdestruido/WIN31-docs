---
title: "StatFunctions function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 212–356. Defined in WIN31/APPS/CALC/SCISTAT.C lines 212 to 356 in the calc module of WIN31-docs."
keywords: ["StatFunctions", "StatFunctions", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/statfunctions"
sidebar_label: "StatFunctions"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "StatFunctions function reference \u00b7 WIN31-docs", "name": "StatFunctions", "description": "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 212\u2013356. Defined in WIN31/APPS/CALC/SCISTAT.C lines 212 to 356 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/statfunctions", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "StatFunctions", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/statfunctions"}]}, {"@type": "SoftwareSourceCode", "name": "StatFunctions", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L212-L356"}]}`}</script>
</Head>

# `StatFunctions`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 212–356.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L212-L356) |
| Line range | 212–356 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `0bd3f655a196b9cd…` |
| Symbol ID | `StatFunctions-da325f5d` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L236), lines 236–236

## Signature

```c
void FAR PASCAL StatFunctions (WORD wParam)
```

## Full definition

```c
void FAR PASCAL StatFunctions (WORD wParam)
    {
    double         fpTemp, fpX; /* Some temps.                            */
    LONG           lIndex; /* Temp index.                                 */
    DWORD          dwSize; /* Return value for GlobalSize.                */

    switch (wParam)
        {
        case DATA: /* Add current fpNum to listbox.                       */
            if ((lStatNum % lReAllocCount)==0)
                {
                /* If needed, allocate another 96 bytes.                  */

                dwSize=GlobalSize(hgMem);
                if (StatAlloc (1, dwSize))
                    {
                    GlobalCompact(-1L);
                    if (StatAlloc (1, dwSize))
                        {
                        StatError ();
                        return;
                        }
                    }
                hgMem=hMem;
                }

            /* Add the display string to the listbox.                     */
            hListBox=GetDlgItem(hStatBox, STATLIST);

            lIndex=StatAlloc (2,0L);
            if (lIndex==LB_ERR || lIndex==LB_ERRSPACE)
                {
                GlobalCompact(-1L);

                lIndex=StatAlloc (2,0L);
                if (lIndex==LB_ERR || lIndex==LB_ERRSPACE)
                    {
                    StatError ();
                    return;
                    }
                }

            /* Highlight last entered string.                             */
            SendMessage(hListBox, LB_SETCURSEL, (WORD)lIndex, 0L);

            /* Add the number and increase the "n=" value.                */
            lpfpStatNum=(double FAR *)GlobalLock(hgMem);
            lTemp=lpfpStatNum+lStatNum;

            *lTemp=fpNum;  /* Store the number in memory.                 */

            SetNumDisplay (++lStatNum);
            break;

        case AVE: /* Calculate averages and sums.                         */
        case SUM:
            lpfpStatNum=(double FAR *)GlobalLock(hgMem);

            /* Sum the numbers or squares, depending on bInv.             */
            fpNum=0.0;

            for (lIndex=0L; lIndex < lStatNum; lIndex++)
                {
                fpTemp=*(lpfpStatNum+lIndex);
                if (bInv)
                    {
                    if (fpTemp>1e+154 || (fpNum/10 + ((fpTemp/10)*(fpTemp/10))>1e+307))
                        {
                        DisplayError (SCERR_OVERFLOW);
                        break;
                        }
                    fpNum += fpTemp * fpTemp; /* Get sum of squares.      */
                    }
                else
                    {
                    if ((fpNum/10 + fpTemp/10) > 1e+307)
                        {
                        DisplayError (SCERR_OVERFLOW);
                        break;
                        }

                    fpNum += fpTemp; /* Get sum.                          */
                    }
		}

            if (wParam==AVE) /* Divide by lStatNum=# of items for mean.   */
		{
                if (lStatNum==0)
		    {
		    DisplayError (SCERR_DIVIDEZERO);
                    break;
		    }
                fpNum /= lStatNum;
                }
            /* Fall out for sums.                                         */
	    break;

        case DEV: /* Calculate deviations.                                */
            if (lStatNum <=1) /* 1 item or less, NO deviation.            */
		{
		fpNum=0.0;
                return;
		}

            /* Get sum and sum of squares.                                */
            lpfpStatNum=(double FAR *)GlobalLock(hgMem);

            fpNum=fpTemp=0.0;
            for (lIndex=0L; lIndex < lStatNum; lIndex++)
                {
                fpX=*(lpfpStatNum+lIndex);

                if ((fpX > 1e+153) ||
                    ((fpNum/10 + (fpX/100)*fpX) > 1e+307) ||
                    ((fpTemp/10 + fpX/10) > 1e+307))
                    {
                    DisplayError (SCERR_OVERFLOW);
                    break;
                    }


                fpNum += fpX * fpX;
                fpTemp += fpX;
		}

            if (fpTemp > 1e+153)
                {
                DisplayError (SCERR_OVERFLOW);
                break;
                }

            fpTemp=fpNum-(fpTemp*fpTemp/(double)lStatNum) ; /* xý- nxý/ný */

            /* All numbers are identical if fpTemp==0                     */
            if (fpTemp==0.0)
                fpNum=0.0; /* No deviation.                               */
            else
                /* If bInv=TRUE, divide by n (number of data) otherwise   */
                /* divide by n-1.                                         */
                fpNum=sqrt(fpTemp/(lStatNum-1+(long)bInv));
            break;
        }
    GlobalUnlock(hgMem); /* Da memwry is fwee to move as Findows fishes.  */
    return;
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
- Global(s) declared for this file referenced by name in the body: `fpNum`, `bInv`, `hgMem`, `lStatNum`, `lpfpStatNum`, `FAR`, `FAR`, `FAR`, `lTemp`, `hStatBox`, `wParam`.
- Calls detected in the body (see Calls section): `statalloc`, `staterror`, `setnumdisplay`, `displayerror`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L236) | 236 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L184) | 184 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 236
void   FAR PASCAL SciCalcFunctions (WORD);
void   FAR PASCAL SetStat (BOOL);
void   FAR PASCAL StatFunctions (WORD);

void   DisplayNum (void);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 184
        if (hStatBox)
            {
            StatFunctions (wParam);
            if (!bError)
                DisplayNum ();
```

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`
- [SetNumDisplay](/functions/calc/setnumdisplay) — `void NEAR SetNumDisplay (LONG lNum)`
- [StatAlloc](/functions/calc/statalloc) — `long NEAR StatAlloc (WORD wType, DWORD dwSize)`
- [StatError](/functions/calc/staterror) — `void NEAR StatError (void)`

## Related

- [SetStat](/functions/calc/setstat) (`WIN31/APPS/CALC/SCISTAT.C:55`)
- [StatBoxProc](/functions/calc/statboxproc) (`WIN31/APPS/CALC/SCISTAT.C:95`)
- [SetNumDisplay](/functions/calc/setnumdisplay) (`WIN31/APPS/CALC/SCISTAT.C:361`)
- [StatAlloc](/functions/calc/statalloc) (`WIN31/APPS/CALC/SCISTAT.C:372`)
- [StatError](/functions/calc/staterror) (`WIN31/APPS/CALC/SCISTAT.C:390`)
