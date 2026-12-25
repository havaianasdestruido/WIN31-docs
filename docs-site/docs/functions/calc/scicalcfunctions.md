---
title: "SciCalcFunctions function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 52–265. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 52 to 265 in the calc module of WIN31-docs."
keywords: ["SciCalcFunctions", "SciCalcFunctions", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/scicalcfunctions"
sidebar_label: "SciCalcFunctions"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SciCalcFunctions function reference \u00b7 WIN31-docs", "name": "SciCalcFunctions", "description": "Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 52\u2013265. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 52 to 265 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/scicalcfunctions", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "SciCalcFunctions", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/scicalcfunctions"}]}, {"@type": "SoftwareSourceCode", "name": "SciCalcFunctions", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L52-L265"}]}`}</script>
</Head>

# `SciCalcFunctions`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 52–265.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L52-L265) |
| Line range | 52–265 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `b9e52f52a9449761…` |
| Symbol ID | `SciCalcFunctions-e813e83c` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L234), lines 234–234

## Signature

```c
void FAR PASCAL SciCalcFunctions (WORD wOp)
```

## Full definition

```c
void FAR PASCAL SciCalcFunctions (WORD wOp)
    {
    long           lIndex, lTemp;
    double	   fpSave, fpSec, fpMin, fpSign=1.0, fpTemp, fpX;

    if (fpNum < 0.0)
	fpSign=-1.0;

    switch (wOp)
        {
        case CHOP:
            /* Return either integer or fractional portion of fpNum       */
            fpTemp=modf(fpNum, &fpMin);

            if (bInv)
                fpNum=fpTemp;
            else
                fpNum=fpMin;
            return;

        /* Return complement.                                             */
        case COM:
            if (fabs(fpNum) > TOPLONG)
                DisplayError (SCERR_DOMAIN);
            else
                fpNum=(double) ~(long) fpNum;
            return;

	case PERCENT:
	    fpNum *=(fpLastNum/100);
	    return;

        case SIN: /* Sine; normal, hyperbolic, arc, and archyperbolic     */
            if(bInv)
                {
		if (bHyp)
                    /* Following is formula for archyperbolic sine. All   */
                    /* real numbers are legal.                            */
                    fpNum=log(fpNum+sqrt(1.0+fpNum*fpNum));
                else
                    fpNum=asin(fpNum)*fpTrigType[nTrig]; /* Calculate arcsine.   */
                }
	    else
		if (bHyp)
                    fpNum=sinh(fpNum); /* Calculate hyperbolic sine.      */
		else
                    fpNum=sin(fpNum/fpTrigType[nTrig]); /* Standard sine.        */

	    return;

        case COS: /* Cosine, follows convention of sine function.         */
            if(bInv)
                {
                if (bHyp)
                    {
                    if (fpNum <1.0) /* Valid range for archyperbolic.     */
                        {
			DisplayError (SCERR_DOMAIN);
			return;
                        }
                    /* Following is archyperbolic cosine formula. All     */
                    /* positive values >=1.0 are valid.                   */
                    fpNum=log(fpNum+sqrt(-1.0+fpNum*fpNum));
                    }
                else
                    fpNum=acos(fpNum)*fpTrigType[nTrig];
                }
            else
                if (bHyp)
                    fpNum=cosh(fpNum);
		else
		    {
		    fpNum=cos(fpNum/fpTrigType[nTrig]);

		    if (fabs(fpNum) < 1.0e-15)
			fpNum=0.0;
		    }
	    return;

        case TAN: /* Same as sine and cosine.                             */
            if(bInv)
                {
                if (bHyp)
                    {
                    if (fabs(fpNum) >= 1.0)
                        {
			DisplayError (SCERR_DOMAIN);
			return;
                        }
                    /* Formula for archyperbolic tangent.  Valid range is */
                    /* -1 to +1.                                          */
                    fpNum=.5*log((1.0+fpNum)/(1.0-fpNum));
                    }
                else
                    fpNum=atan(fpNum)*fpTrigType[nTrig];
                }
            else
                if (bHyp)
                    fpNum=tanh(fpNum);
                else
                    {
                    fpNum=tan(fpNum/fpTrigType[nTrig]);

		    if (fabs(fpNum) > 1e+15)
		    	DisplayError (SCERR_UNDEFINED);
                    }
	    return;

	case REC: /* Reciprocal.					  */
        if  (fpNum==0.0) /* x/0 is illegal.                             */
		      DisplayError(SCERR_DIVIDEZERO);
        else
            fpNum=1/fpNum;
		  
	     return;

   case SQR: /* Square and square root.                              */
	    if(bInv || nCalc)
		fpNum=sqrt(fpNum);
	    else
		{
                /* Check if number is too big.                            */
		if (fabs(fpNum) > 1.0e+154)
		    DisplayError (SCERR_OVERFLOW);
		else
                    fpNum *=fpNum; /* Square that puppy.                  */
		}
	    return;

        case CUB: /* Cubing and cube root functions.                      */
	    if(bInv)
		fpNum=fpSign * pow(fabs(fpNum), 1.0/3.0);
	    else
		{
                /* Check upper limit.                                     */
                if ( fabs(fpNum) > (1.0e+102))
		    DisplayError (SCERR_OVERFLOW);
                else
                    fpNum = fpNum*fpNum*fpNum; /* Cube it, you dig?       */
		}
	    return;

        case LOG: /* Functions for common and natural log.                */
	case LN:
	    if(bInv)
		{
                /* Check maximum for exponentiation for 10ü and eü.       */
                if (wOp==LOG) /* Do exponentiation.                       */
                    fpNum=pow(10.0, fpNum); /* 10ü.                       */
		else
                    fpNum=pow(MATHE, fpNum); /* eü.                       */
		}
            else
		{
                /* Check for illegal logarithm domain.                    */
                if (fpNum<=0.0)
                    DisplayError(SCERR_UNDEFINED);
                else
                    {
		    if (wOp==LOG)
		        fpNum=log10(fpNum);
		    else
		        fpNum=log(fpNum);
                    }
                }
	    return;

        case FAC: /* Calculate factorial.  Inverse is ineffective.        */
            /* Check for negative.                                        */
            if (fpNum < 0.0)
                {
                DisplayError (SCERR_DOMAIN);
		return;
                }


            /* Check for maximum limit.                                   */
	    if (fmod(fpNum, 1.0)!=0.0 || fpNum > 170.0)
		DisplayError (SCERR_OVERFLOW);
            else
                {
                lTemp=(long) fpNum; /* Convert to a interger number.      */
                fpNum=1.0;
                for (lIndex=2; lIndex<=lTemp; lIndex++)
                    fpNum *= (double) lIndex;
                }
            return;

        case DMS:
            /* Degrees <-> degrees/minutes/seconds conversions.           */
            fpTemp = modf(fpSign*fpNum, &fpSave);

	    /* Multiplies fpTemp *100 with bInv TRUE, otherwise *60	  */
	    fpX=60.0+((bInv) ? (40.0) : (0.0));
	    fpSec  = modf((fpTemp*fpX), &fpMin);

	    if (fpSec > 1.0-(1.0e-11))
		    {
		    fpSec=0.0;
		    fpMin+=1.0;
		    }

            if (bInv)
                /* Convert to degrees format.                             */
                fpNum =fpSign*(fpSave + (fpMin/60.0) + (fpSec/36));
            else
                /* Convert to degree-minutes-seconds format.              */
                fpNum=fpSign*(fpSave+(fpMin/100.0)+(fpSec*.006));

            break;

	}
    return;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `wOp` | Declared in the signature as `WORD wOp`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `fpNum`, `nCalc`, `FAR`, `FAR`, `FAR`, `FAR`, `x`.
- Calls detected in the body (see Calls section): `displayerror`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L234) | 234 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L288) | 288 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 234
void   FAR PASCAL InitSciCalc (BOOL);
void   FAR PASCAL MenuFunctions(WORD);
void   FAR PASCAL SciCalcFunctions (WORD);
void   FAR PASCAL SetStat (BOOL);
void   FAR PASCAL StatFunctions (WORD);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 288
            fpNum=fpLastNum;

        SciCalcFunctions (wParam);

        if (bError)
```

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`

## Related

- [DisplayError](/functions/calc/displayerror) (`WIN31/APPS/CALC/SCIFUNC.C:272`)
- [matherr](/functions/calc/matherr) (`WIN31/APPS/CALC/SCIFUNC.C:291`)
- [SignalHandler](/functions/calc/signalhandler) (`WIN31/APPS/CALC/SCIFUNC.C:306`)
- [EnableToggles](/functions/calc/enabletoggles) (`WIN31/APPS/CALC/SCIFUNC.C:333`)
