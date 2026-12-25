---
title: "DisplayNum function reference · WIN31-docs"
description: "Convert fpNum to string in the current radix. Defined in WIN31/APPS/CALC/SCIDISP.C lines 70 to 262 in the calc module of WIN31-docs."
keywords: ["DisplayNum", "DisplayNum", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/displaynum"
sidebar_label: "DisplayNum"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DisplayNum function reference \u00b7 WIN31-docs", "name": "DisplayNum", "description": "Convert fpNum to string in the current radix. Defined in WIN31/APPS/CALC/SCIDISP.C lines 70 to 262 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/displaynum", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "DisplayNum", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/displaynum"}]}, {"@type": "SoftwareSourceCode", "name": "DisplayNum", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDISP.C#L70-L262"}]}`}</script>
</Head>

# `DisplayNum`

Convert fpNum to string in the current radix.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIDISP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDISP.C#L70-L262) |
| Line range | 70–262 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `04edea3abdea33ca…` |
| Symbol ID | `DisplayNum-27a2b645` |
| libclang USR | `c:@F@DisplayNum` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L238), lines 238–238

## Signature

```c
void DisplayNum ()
```

## Full definition

```c
void DisplayNum ()
    {
    double         x, y;
    short          nExp, nx, nTemp;
    char           szJunk[50], szTemp[50];
	 BOOL				 bExpUsed = FALSE ; /* 'e' notation being used in !FE mode */

    /* Check for decimal value.                                           */
    if (nRadix==10)
        {
        y=fabs(fpNum);

        /* Attempt at rounding.                                           */
        /* Get Exponent of current number.                                */
        if (y!=0.0)
            x=pow(10.0,log10(y));
        else
            x=1.0;

        /* Strip exponent, round off, and restore exponent.               */
        y=x*((floor((MAXNEX*(y/x))+.5))/MAXNEX);

        gcvt(y, DIGITS, szJunk);    /* Convert it.                        */
        nTemp=lstrlen(szJunk);

        if (y<1.0 && y>=.1 && bFE==TRUE)
            {
            gcvt(y*10, DIGITS, szJunk);
            lstrcat(szJunk, "e-001");
            }
/* Bug #11543:  If there's been a rounding error and the value is less
 * than 0.1 but still translates to "1.e-001", display it as 0.1 if
 * not using exponential notation.  This is a complete hack, but it
 * works.  Note that the negative sign will be appropriately taken care
 * of below.       16 August 1991    Clark R. Cyr
 */
        else if (!bFE && !lstrcmp(szJunk, "1.e-001"))
            lstrcpy(szJunk, "0.1");

        if  ((y < .1) && (y>SIGDEC) && bFE==FALSE && szJunk[nTemp-5]=='e')
        {
            x=y;
            nExp=0;

				/* entering 0.00000000001 causes wrong values may be because
				   of rounding errors or some such thing. Special case this
					as a quick hack. */

				if  ( x == 1.0e-11)
				{
				    nExp = 11 ;
					 x = 1.0	;
				}
				else
                while (x < 1.0000000)
                {
                    nExp++;
                    x*=10;
                }

            gcvt(x/10, DIGITS, szTemp);

            for (nx=0; nx <48; nx++)
                szTemp[nx]=szTemp[nx+2];

            szJunk[0]='0';
            szJunk[1]='.';

            for (nx=1; nx < nExp; nx++)
                szJunk[nx+1]='0';

            szJunk[nx+1]=0;
				
            lstrcat(szJunk, szTemp);
            nTemp=lstrlen(szJunk);
        }

        if (y>=1.0 && y<MAXNEX && bFE)
            {
            nExp=0;

            while (y >= 10.0)
                {
                y/=10.0;
                nExp++;
                }

            lstrcpy(szTemp, "e+");

            nTemp=nExp;
            while (nTemp<100 && nTemp !=0)
                {
                lstrcat(szTemp, "0");
                nTemp *=10;
                }

            lstrcat(szTemp, itoa(nExp, szJunk, 10));

            gcvt(y, DIGITS, szJunk);
            lstrcat(szJunk, szTemp);
            }

        /* Find decimal point, if any, and replace with intl character. */   
        for (nx=0; szJunk[nx] ; nx++)
        {
            if (szJunk[nx]=='.')
               szJunk[nx]=szDec[0];
        }


		  if  (nTemp > 5 && szJunk [nTemp -5] == 'e') 
				bExpUsed = TRUE ;

        /* Pad with zeros so small decimal numbers entered appear correct. */
        if (nTempCom=='0' && bDecp)
        {
            nNumZeros++; /* Increase the number of padding 0's apprearing.*/

				if  (bExpUsed)
				{
				    lstrcpy (szTemp, &szJunk[nTemp - 5]) ;
					 nTemp -= 5 ;
				}
            for (nx=0; nx < nNumZeros; nx++)
                szJunk[nTemp+nx]='0';  /* Put in some 0's.        */

            szJunk[nTemp+nNumZeros]=0;     /* Null terminate.         */
            nNumZeros--;  /* Bug 16487:  Put back to correct value, don't */
                          /* display extra zeros.  4 Nov 1991  Clark Cyr  */
				if  (bExpUsed)
				{
				    lstrcat (szJunk,szTemp) ;
					 nTemp +=5 ;
				}
        }
	     else
            nNumZeros=0; /* Clear if no decimal point.                    */

        szJunk[XCHARS]=0; /* Guarantee that string isn't too long.    */

        lstrcpy(szTemp, szJunk);
        if (fpNum <0.0)
            lstrcpy(szJunk, "-");
        else
            lstrcpy(szJunk, " ");

        lstrcat(szJunk, szTemp);
	}
    else
        {
        modf(fpNum, &x);
        fpNum=x;

        if (fabs(x) > TOPLONG)  /* Limit of a long.                       */
            {
            nx=SCERR_OVERFLOW;

            /* If negative, give an underflow instead.                    */
            if (x < 0.0)
                nx++;

            DisplayError (nx);
	    return;
	    }
        else
            {
            /* Convert to string of current radix.                        */
            ltoa((DWORD)x & dwChop, szJunk, nRadix);

            /* Copy it to the display buffer converting to uppercase.     */
            lstrcpy(szJunk, AnsiUpper(szJunk));
            }
        }

    /* Copy buffer to the global display holder.                          */
    lstrcpy(szfpNum, szJunk);

	 /* if the length of the string is more than what we can display then
	    set the ERROR flag on & beep else display the string */

	 nTemp = lstrlen (szJunk) ;
    if  ((!nCalc && (nTemp > XCHARS)) || ( nCalc && (nTemp > XCHARSTD)))
	 {
         bError = TRUE ;
			MessageBeep (0) ;
			return ;
	  }

     /* Display the sucker.                                                */
     SetDlgItemText(hgWnd, DISPLAY+nCalc, szJunk);

    return;
    }
```

## Description

Convert fpNum to string in the current radix. Radix 10 conversion */ done by gcvt, others by ltoa. */

### Parameters

This function declares no parameters.

### Returns

No value is returned (the declaration has no non-void return type).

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
- Global(s) declared for this file referenced by name in the body: `fpNum`, `nTempCom`, `bDecp`, `hgWnd`, `szfpNum`, `dwChop`, `nNumZeros`.
- Calls detected in the body (see Calls section): `lstrlen`, `lstrcat`, `lstrcmp`, `lstrcpy`, `displayerror`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L238) | 238 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L175) | 175 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L186) | 186 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L264) | 264 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L294) | 294 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L341) | 341 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L374) | 374 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L440) | 440 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L467) | 467 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L560) | 560 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L578) | 578 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L585) | 585 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L597) | 597 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L636) | 636 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L651) | 651 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L656) | 656 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L669) | 669 | call | confirmed |
| ShowExponent | [WIN31/APPS/CALC/SCIEXP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIEXP.C#L53) | 53 | call | confirmed |
| SetFinText | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L190) | 190 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L331) | 331 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L350) | 350 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L369) | 369 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L378) | 378 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L405) | 405 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L424) | 424 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L443) | 443 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L459) | 459 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L476) | 476 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L501) | 501 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L515) | 515 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L524) | 524 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L552) | 552 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L582) | 582 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L599) | 599 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L633) | 633 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L636) | 636 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L639) | 639 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L642) | 642 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L645) | 645 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L648) | 648 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L651) | 651 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L63) | 63 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L67) | 67 | call | confirmed |
| SetRadix | [WIN31/APPS/CALC/SCISET.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISET.C#L52) | 52 | call | confirmed |
| StatBoxProc | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L133) | 133 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 238
void   FAR PASCAL StatFunctions (WORD);

void   DisplayNum (void);

/* Internal near calls.                                                   */
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 175
            }

        DisplayNum (); /* Display the new number.                         */
        return;
        }
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 186
            StatFunctions (wParam);
            if (!bError)
                DisplayNum ();
            }
        else
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 264

		if (!bError)
		    DisplayNum ();
		}
	    }
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 294

        /* Display the result, reset flags, and reset indicators.     */
        DisplayNum ();

		  /* reset the bInv and bHyp flags and indicators if they are set 
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 341
            /* Jump to menu command handler in scimenu.c.                 */
            MenuFunctions(wParam);
            DisplayNum ();
            break;

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 374

            bDecp=bError=FALSE;
            DisplayNum ();
            break;

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 440
				}

            DisplayNum();
            break;

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 467
                    /* would immediately overwrite any error message.     */
                    if (!bError)
                        DisplayNum ();

                    /* No longer the first EQU.                           */
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 560
                }
            else
                DisplayNum ();

            break;
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 578

            CheckRadioButton(hgWnd, DEG, GRAD, nTrig+DEG);
            DisplayNum ();
            break;

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 585
            fpNum =-fpNum;
            nNeg  =-nNeg;
            DisplayNum ();
            break;

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 597
                nNeg=1;

            DisplayNum ();
            break;

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 636
                /* Return c if bInv==FALSE, or 2c if bInv==TRUE.          */
                fpNum = (bInv) ? (2.0*PI_VAL) : (PI_VAL);
                DisplayNum ();
                SetBox (INV, bInv=FALSE);
                break;
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 651
				nNumZeros = 0 ;
            bFE=!bFE;
            DisplayNum ();
            break;

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 656
        case EXP:
            if (bFE)
                DisplayNum ();

            nx=lstrlen(szfpNum);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 669
                    {
                    fpNum=1.0;
                    DisplayNum ();
                    }

```

```c
// File: WIN31/APPS/CALC/SCIEXP.C, line 53
        {
        if (nDigit==PNT)
            DisplayNum();

        nExp=0;          /* Clear the exponent value.                     */
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 190
            lStyle |= SS_DISABLED;
         SetWindowLong (hTemp,GWL_STYLE,lStyle);
         DisplayNum ();
         ShowWindow (hTemp,SW_SHOW);
         EnableWindow (hTemp,*((LPINT) (fs[nFinMode]->bExtra + sizeof (int) +
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 331
               fpFinNum[1] = fpNum = fpFinNum[4] / 
                                     (1.0 + fpFinNum[2] * fpFinNum[3]);
               DisplayNum ();
               return;

```

<details>
<summary>Additional use sites</summary>

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 350
               fpFinNum[2] = fpNum = (fpFinNum[4] - fpFinNum[1]) / 
                                     (fpFinNum[1] * fpFinNum[3]);
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 369
               fpFinNum[3] = fpNum = (fpFinNum[4] - fpFinNum[1]) / 
                                     (fpFinNum[1] * fpFinNum[2]);
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 378
               fpFinNum[4] = fpNum = fpFinNum[1] + 
                             fpFinNum[1] * fpFinNum[2] * fpFinNum[3];
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 405
                       pow (1.0 + fpFinNum[2],fpFinNum[3]);
               fpFinNum[1] = fpNum;
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 424
               fpFinNum[2] = fpNum = pow (fpFinNum[4] / fpFinNum[1],
                                          1 / fpFinNum[3]) - 1.0;
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 443
               fpFinNum[3] = fpNum = log (fpFinNum[4] / fpFinNum[1]) /
                                     log (1.0 + fpFinNum[2]);
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 459
                       (pow (1.0 + fpFinNum[2],fpFinNum[3]) - 1.0);
               fpFinNum[4] = fpNum;
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 476
                       fpFinNum[2];
               fpFinNum[5] = fpNum; 
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 501
               fpFinNum[1] = fpNum = log (fpFinNum[3] + 1.0) /
                                     log (fpFinNum[2] + 1.0);
               DisplayNum ();
               return;
               
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 515
               fpFinNum[2] = fpNum = pow (fpFinNum[3] + 1.0,
                                          1.0 / fpFinNum[1]) - 1.0;
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 524
               fpFinNum[3] = fpNum = pow (1.0 + fpFinNum[2],
                                          fpFinNum[1]) - 1.0;
               DisplayNum ();
               return;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 552
               fpNum = fpFinNum[1];
               nFinDisp = FINFORM;
               DisplayNum ();
               break;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 582
               fpNum = fpFinNum[3];
               nFinDisp = FINFORM + 2;
               DisplayNum ();
               break;
               
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 599
               fpNum = fpFinNum[4];
               nFinDisp = FINFORM + 3;
               DisplayNum ();
               break;

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 633
         fpNum = fpFinNum[4];
         nFinDisp = FINFORM + 3;
         DisplayNum ();
         fpNum = fpFinNum[5];
         nFinDisp = FINFORM + 4;
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 636
         fpNum = fpFinNum[5];
         nFinDisp = FINFORM + 4;
         DisplayNum ();
         fpNum = fpFinNum[6];
         nFinDisp = FINFORM + 5;
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 639
         fpNum = fpFinNum[6];
         nFinDisp = FINFORM + 5;
         DisplayNum ();
         fpNum = fpFinNum[7];
         nFinDisp = FINFORM + 6;
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 642
         fpNum = fpFinNum[7];
         nFinDisp = FINFORM + 6;
         DisplayNum ();
         fpNum = fpFinNum[8];
         nFinDisp = FINFORM + 7;
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 645
         fpNum = fpFinNum[8];
         nFinDisp = FINFORM + 7;
         DisplayNum ();
         fpNum = fpFinNum[9];
         nFinDisp = FINFORM + 8;
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 648
         fpNum = fpFinNum[9];
         nFinDisp = FINFORM + 8;
         DisplayNum ();
         fpNum = fpFinNum[10];
         nFinDisp = FINFORM + 9;
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 651
         fpNum = fpFinNum[10];
         nFinDisp = FINFORM + 9;
         DisplayNum ();
         nFinDisp = nTemp;
         fpNum = fpFinNum[nFinDisp - FINFORM + 1];
```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 63
                fpLocal = fpNum;
				    fpNum = fpLastNum ;
				    DisplayNum () ;
				    fpNum = fpLocal ;
				}
```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 67
				}
				else
					 DisplayNum () ;
            break;

```

```c
// File: WIN31/APPS/CALC/SCISET.C, line 52


    DisplayNum ();
    return;
    }
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 133

                /*SendMessage(hgWnd, WM_COMMAND, DISPFP, 0L);*/
                DisplayNum ();
                nTempCom = 32;
                GlobalUnlock(hgMem); /* Let the memory move!              */
```

</details>

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`
- [lstrcat](/functions/calc/lstrcat) — `PASCAL lstrcat (LPSTR, LPSTR)`
- [lstrcmp](/functions/calc/lstrcmp) — `PASCAL lstrcmp (LPSTR, LPSTR)`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

No other documented functions are defined in the same file.
