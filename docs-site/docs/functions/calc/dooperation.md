---
title: "DoOperation function reference · WIN31-docs"
description: "Routines to perform standard operations &|^~<<>>+-/*% and pwr. Defined in WIN31/APPS/CALC/SCIOPER.C lines 25 to 125 in the calc module of WIN31-docs."
keywords: ["DoOperation", "DoOperation", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/dooperation"
sidebar_label: "DoOperation"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DoOperation function reference \u00b7 WIN31-docs", "name": "DoOperation", "description": "Routines to perform standard operations &|^~<<>>+-/*% and pwr. Defined in WIN31/APPS/CALC/SCIOPER.C lines 25 to 125 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/dooperation", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "DoOperation", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/dooperation"}]}, {"@type": "SoftwareSourceCode", "name": "DoOperation", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L25-L125"}]}`}</script>
</Head>

# `DoOperation`

Routines to perform standard operations &|^~\<\<\>\>+-/*% and pwr.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L25-L125) |
| Line range | 25–125 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `063fc0fb43b47cba…` |
| Symbol ID | `DoOperation-e2b25a48` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L243), lines 243–243

## Signature

```c
double NEAR DoOperation (short nOperation, double fpx)
```

## Full definition

```c
double NEAR DoOperation (short nOperation, double fpx)
    {
    double         fpTemp1, fpTemp2, fa1, fa2;

    fa1=fabs(fpNum);
    fa2=fabs(fpx);

    if (nOperation>=AND && nOperation <=LSHF && (fa1 > TOPLONG || fa2 > TOPLONG))
        {
        DisplayError (SCERR_OVERFLOW);
        return 0.0;
        }

    switch (nOperation)
        {
        /* Buncha ops.  Hope *this* doesn't confuse anyone <smirk>.       */
        case AND:  return (double) ((long) fpx & (long) fpNum);
        case OR:   return (double) ((long) fpx | (long) fpNum);
        case XOR:  return (double) ((long) fpx ^ (long) fpNum);
        case RSHF: SetBox (INV, bInv=FALSE);
                   return (double) ((long) fpx >> (long) fpNum);
        case LSHF: return (double) ((long) fpx << (long) fpNum);

        case ADD:
            if (fpNum >0.0 && fpx > 0.0)
                {
                fpTemp1=fpNum/10.0;
                fpTemp2=fpx/10.0;

                if (fpTemp1+fpTemp2 > 1e+307)
                    {
                    DisplayError (SCERR_OVERFLOW);
                    break;
                    }
                }
          return fpx + fpNum;

        case SUB:
            if (fpNum <0.0)
                {
                fpTemp1=fpNum/10.0;
                fpTemp2=fpx/10.0;

                if (fpTemp1-fpTemp2 > 1e+307)
                    {
                    DisplayError(SCERR_OVERFLOW);
                    break;
                    }
                }
          return fpx - fpNum;

        case MUL:
            if (fpNum!=0.0 && fpx!=0.0)
                if (log(fa1) + log10(fa2) > 307.0)
                    {
                    DisplayError (SCERR_OVERFLOW);
                    break;
                    }

            return fpx * fpNum;

	case DIV:
        case MOD:
            /* Zero divisor is illegal.                                   */
	    if (fpNum==0.0)
		{
		DisplayError (SCERR_DIVIDEZERO);
		break;
		}
            if (nOperation==DIV)
                {
                if (fa2!=0.0)  /* Prevent taking log of 0.                */
                    {
                    if ((log10(fa2) - log10(fa1)) > 307.0)
                        {
                        DisplayError (SCERR_OVERFLOW);
                        break;
                        }
                    }

                return fpx/fpNum;   /* Do division.                       */
                }

            return fmod(fpx,fpNum);     /* Do Mod.                        */

        case PWR:     /* Calculates fpx to the fpNum(th) power or root.   */
            if (bInv) /* Switch for fpNum(th) root. Null root illegal.    */
		{
                SetBox (INV, bInv=FALSE);
                if (fpNum==0.0)
                    {
		    DisplayError (SCERR_DOMAIN);
		    break;
                    }
                fpNum=1/fpNum;         /* Root.                           */
                }
            return pow(fpx, fpNum);    /* Power.                          */

	}
    return 0.0; /* Default returns 0.0.  No operation.                    */
    }
```

## Description

Routines to perform standard operations &|^~\<\<\>\>+-/*% and pwr. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `nOperation` | Declared as `short nOperation`. See the source comment above. |
| `fpx` | Declared as `double fpx`. See the source comment above. |

### Returns

Returns a value of the declared type `double`.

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
- Global(s) declared for this file referenced by name in the body: `fpNum`, `bInv`.
- Calls detected in the body (see Calls section): `displayerror`, `setbox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L243) | 243 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L254) | 254 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L462) | 462 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L515) | 515 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L523) | 523 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 243
void   NEAR BoxPaint (HWND);    /* Config option */
void   NEAR ColorInit (DWORD);  /* Config option */
double NEAR DoOperation (short, double);
void   NEAR DrawTheStupidThing(void);
void   NEAR FlipThePuppy(WORD);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 254
			of the array and recheck precedence against the new operator */

		fpNum=DoOperation (nOpCode, fpLastNum);
		if ((nPrecNum !=0)	&& (nPrecOp[nPrecNum-1]))
		{
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 462

                    /* Do the current or last operation.                  */
                    fpNum=fpLastNum=DoOperation (nOpCode,fpLastNum);

                    /* Check for errors.  If this wasn't done, DisplayNum */
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 515
                {
                /* Get the operation and number and return result.                    */
                fpNum=DoOperation (nOpCode, fpLastNum);

					 /* now process the precedence stack till we get to an 
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 523
					 {
                    fpLastNum=fpPrecNum[nPrecNum];
                    fpNum=DoOperation (nOpCode,fpLastNum);
                }

```

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`
- [SetBox](/functions/calc/setbox) — `void NEAR SetBox (WORD id, BOOL bOnOff)`

## Related

No other documented functions are defined in the same file.
