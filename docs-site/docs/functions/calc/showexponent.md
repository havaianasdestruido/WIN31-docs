---
title: "ShowExponent function reference · WIN31-docs"
description: "Routine to drive the \"e+xxx\" display when the EXP key is hit. Defined in WIN31/APPS/CALC/SCIEXP.C lines 34 to 128 in the calc module of WIN31-docs."
keywords: ["ShowExponent", "ShowExponent", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/showexponent"
sidebar_label: "ShowExponent"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ShowExponent function reference \u00b7 WIN31-docs", "name": "ShowExponent", "description": "Routine to drive the \"e+xxx\" display when the EXP key is hit. Defined in WIN31/APPS/CALC/SCIEXP.C lines 34 to 128 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/showexponent", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "ShowExponent", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/showexponent"}]}, {"@type": "SoftwareSourceCode", "name": "ShowExponent", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIEXP.C#L34-L128"}]}`}</script>
</Head>

# `ShowExponent`

Routine to drive the "e+xxx" display when the EXP key is hit.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIEXP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIEXP.C#L34-L128) |
| Line range | 34–128 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `562c9449794d0230…` |
| Symbol ID | `ShowExponent-e49494ac` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L252), lines 252–252

## Signature

```c
BOOL NEAR ShowExponent (short nDigit)
```

## Full definition

```c
BOOL NEAR ShowExponent (short nDigit)
    {
    static short   nExp=0,     /* Value of exponent.                      */
                   nExpSign=1; /* Positive/negative value for exponent.   */

    static BOOL    bInit=TRUE; /* Temp.                                   */
    static char    szSaveNum[50];
    static double  fpOldExp, /* Doubles to hold old and new exponents.    */
                   fpNewExp,
                   fpOld;
    char           szTemp[50];
    short          nTemp;

    if (nDigit==EXP || nDigit == PNT)	/* Ignore another EXP/PNT while in EXP mode.	  */
	return TRUE;

    if (nDigit < 0 || nDigit==PNT)  /* Negative causes reset of exponent. */
        {
        if (nDigit==PNT)
            DisplayNum();

        nExp=0;          /* Clear the exponent value.                     */
        bInit=TRUE;
        nExpSign=1;      /* Sign=positive.                                */
	return (FALSE);
	}

	/* check to see that nDigit is in the range 0 - 127, if not then it
	   cannot be a digit and we should not call isdigit () */
	if  (nDigit > 0x7f)
	    return (FALSE) ;

    if (nDigit !=SIGN && isdigit(nDigit)==0) /* Cannot add non-digit.     */
	return (FALSE);

    if (bInit)
        {
        /* Save the number without the exponent before we muck it up.     */
        lstrcpy(szSaveNum, szfpNum);

        fpOld=fpNum;
        fpOldExp=0.0;
        while (fpNum>10.0)
            {
            fpOldExp++;
            fpNum /=10;
            }
        }
    bInit=FALSE;

    /* Check if +/- key is pressed.  If so, reverse the exponent sign.    */
    if (nDigit==SIGN)
	nExpSign=-nExpSign;
    else
        /* Since it's a digit then, multiply the current exponent by 10   */
        /* and add the new digit                                          */
        nExp = (nExp*10)+((nDigit-48));

    fpNewExp=(double)(nExpSign*nExp);    /* Make new exponent.            */

    /* Check if exponent is out of range.  Give an error if so.           */
    if (fabs(fpNewExp+fpOldExp) > 307.0 || fabs(fpNewExp) >307.0)
	{
        if ((fpNewExp+fpOldExp)	> 0 || fpNewExp > 307)
            DisplayError (SCERR_OVERFLOW);
        else
            DisplayError(SCERR_UNDERFLOW);
	return (TRUE);
	}

    fpNum=fpOld*pow(10.0, fpNewExp);

    /* Build display by  taking the number in the display and appending   */
    /* the e, +/-, and a number.                                          */
    lstrcpy(szfpNum, szSaveNum);

    /* Append a + after the 'e' if positive.                              */
    if (nExpSign >=0 )
        lstrcat(szfpNum, "e+");
    else
        lstrcat(szfpNum, "e-");

    nTemp=abs(nExp);
    while (nTemp <100 && nTemp!=0)
        {
        lstrcat(szfpNum, "0");
        nTemp *=10;
        }

    /* Display it all.                                                    */
    itoa(abs(nExp), szTemp, 10);
    lstrcat(szfpNum, szTemp);
    SetDlgItemText(hgWnd, DISPLAY+nCalc, szfpNum);
    return (TRUE);
    }
```

## Description

Routine to drive the "e+xxx" display when the EXP key is hit. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `nDigit` | Declared as `short nDigit`. See the source comment above. |

### Returns

Returns a value of the declared type `BOOL`.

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
- Global(s) declared for this file referenced by name in the body: `szfpNum`, `fpNum`, `hgWnd`, `nCalc`.
- Calls detected in the body (see Calls section): `displaynum`, `lstrcpy`, `displayerror`, `lstrcat`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L252) | 252 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L121) | 121 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L124) | 124 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L370) | 370 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L674) | 674 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 252
void   NEAR SetNumDisplay(LONG);
void   NEAR SetRadix (WORD);
BOOL   NEAR ShowExponent (short);
long   NEAR StatAlloc (WORD, DWORD);
void   NEAR StatError (void);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 121
    if (bExp)
        {
        if (ShowExponent ((short) wParam))
            return;
        else
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 124
            return;
        else
            ShowExponent (-1); /* Reset the exponentiation.               */
        }
    bExp=FALSE;
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 370

                /* Reset any exponentiation.                              */
                ShowExponent (-1);
                }

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 674
                bExp=TRUE;
                /* Start exponent driver.                                 */
                ShowExponent ('0');
                }
            break;
```

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`
- [DisplayNum](/functions/calc/displaynum) — `void DisplayNum ()`
- [lstrcat](/functions/calc/lstrcat) — `PASCAL lstrcat (LPSTR, LPSTR)`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`

## Related

No other documented functions are defined in the same file.
