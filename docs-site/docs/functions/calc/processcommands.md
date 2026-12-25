---
title: "ProcessCommands function reference · WIN31-docs"
description: "Last command entered. Defined in WIN31/APPS/CALC/SCICOMM.C lines 85 to 700 in the calc module of WIN31-docs. Signature void NEAR ProcessCommands(wParam) WORD"
keywords: ["ProcessCommands", "ProcessCommands", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/processcommands"
sidebar_label: "ProcessCommands"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ProcessCommands function reference \u00b7 WIN31-docs", "name": "ProcessCommands", "description": "Last command entered. Defined in WIN31/APPS/CALC/SCICOMM.C lines 85 to 700 in the calc module of WIN31-docs. Signature void NEAR ProcessCommands(wParam) WORD", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/processcommands", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "ProcessCommands", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/processcommands"}]}, {"@type": "SoftwareSourceCode", "name": "ProcessCommands", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L85-L700"}]}`}</script>
</Head>

# `ProcessCommands`

Last command entered.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L85-L700) |
| Line range | 85–700 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2161b14c26f26bdc…` |
| Symbol ID | `ProcessCommands-381d34ba` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L248), lines 248–248

## Signature

```c
void NEAR ProcessCommands(wParam) WORD wParam;
```

## Full definition

```c
void NEAR ProcessCommands(wParam)
    WORD           wParam;
    {
    static BOOL    bExp=FALSE, /* Flag for current ShowExponent state.    */
                   bNoPrevEqu=TRUE, /* Flag for previous equals.          */
                   bChangeOp=FALSE; /* Flag for changing operation.       */
    static short    nNeg=1; /* Current sign either 1 or -1.                */
    double         fpSec, fpSave;
    static double  fpHold;
    double         fpTemp, fpx;
    short	   nx, ni;
    char           szJunk[50], szTemp[50];
    static DWORD   dwLens[3]={-1, 0xFFFF, 0xFF};
    static BYTE    rgbPrec[24]={0,0, OR,0, XOR,0, AND,1, ADD,2, SUB,2,
                                RSHF, 3, LSHF,3, MOD,3, DIV,3, MUL, 3, PWR, 4};


    if (wParam!=INV && wParam!=HYP && wParam!=STAT && wParam!=FE
	&& wParam!=MCLEAR && wParam!=BACK && wParam!=DEG && wParam!=RAD
        && wParam !=GRAD && wParam<256 && wParam >=32)
	{
	nLastCom=nTempCom; /* Save the last commands.			  */
	nTempCom=wParam;
	}

    /* if error and not a clear key or help key, BEEP. */
    if (bError && (wParam !=CLEAR) && (wParam !=CENTR) && (wParam != IDM_USEHELP) 
               && (wParam != IDM_INDEX))
        {
        MessageBeep(0);
        return;
        }

    /* Jump to exponent handling routine if bExp flag is set.             */
    if (bExp)
        {
        if (ShowExponent ((short) wParam))
            return;
        else
            ShowExponent (-1); /* Reset the exponentiation.               */
        }
    bExp=FALSE;

    /* Note that a lot of things here could be under the switch below     */
    /* but since related functions have sequential ID's, we can do a more */
    /* space efficient range comparison instead of a LOT of cases.        */


    /* If last command was a function and new key is a digit, then kill   */
    /* the environment/reset the numbers.  This is so digits entered      */
    /* after a function (without and operator in between) do not get      */
    /* added on to the display. 					  */
    if (isxu(wParam) || wParam==PNT)
	 if ((nLastCom >=CHOP && nLastCom<=HEX)
	    || (nLastCom==')' && nParNum==0)
	    || wParam==IDM_PASTE)
	    {
	    fpNum=fpTemp=fpLastNum=0.0;
	    nOpCode=nLastCom=bDecp=FALSE;
	    nNeg=nDecNum=bNoPrevEqu=1;
	    }


    /* Statements to interpret number/hex keys.                           */
    if (wParam <=SIGN && isxu(wParam))     /* Only a digit.               */
        {
        wParam=CONV(wParam);
        if (wParam > (nRadix-1))
            {
            MessageBeep(0);
            return;
            }

        if (bDecp) /* Is the decimal point active?                        */
            /* Add new digit after decimal point.                         */
            fpNum +=((double)nNeg*wParam)/pow(10.0,(double)nDecNum++);
        else
            /* Multiply the current number by raidx and add the new entry.*/
            /* This part of code is always executed for a radix other     */
            /* Than 10.                                                   */
            {
            if (fpNum >= (1e+308/(double)nRadix))
                {
                DisplayError (SCERR_OVERFLOW);
                return;
                }

            fpNum=fpNum*(double)nRadix + (double)nNeg*wParam;
            }

        DisplayNum (); /* Display the new number.                         */
        return;
        }

    if (xwParam(AVE,DATA))
        {
        /* Do statistics functions on data in fpStatNum array.        */
        if (hStatBox)
            {
            StatFunctions (wParam);
            if (!bError)
                DisplayNum ();
            }
        else
            /* Beep if the stat box is not active.                    */
            MessageBeep(0);

        /* Reset the inverse flag since some functions use it.        */
        SetBox (INV, bInv=FALSE);
        return;
        }

    if (xwParam(AND,PWR))
	{
	if (bInv && wParam==LSHF)
	    {
//	    SetBox (INV, bInv=FALSE);
	    wParam=RSHF;
	    }

	/* Change the operation if last input was operation.	      */
	if (nLastCom >=AND && nLastCom <=PWR)
	    {
	    nOpCode=wParam;
	    return;
	    }

	/* bChangeOp is true if there was an operation done and the   */
	/* current fpNum is the result of that operation.  This is so */
	/* entering 3+4+5= gives 7 after the first + and 12 after the */
	/* the =.  The rest of this stuff attempts to do precedence in*/
        /* Scientific mode.                                           */
	if (bChangeOp)
	    {

	 DoPrecedenceCheckAgain:

	    nx=0;
	    while (wParam!=rgbPrec[nx*2] && nx <12)
		nx++;

	    ni=0;
	    while (nOpCode!=rgbPrec[ni*2] && ni <12)
		ni++;

	    if (nx==12) nx=0;
	    if (ni==12) ni=0;

	    if (rgbPrec[nx*2+1] > rgbPrec[ni*2+1] && nCalc==0)
		{
		if (nPrecNum <25)
		    {
		    fpPrecNum[nPrecNum]=fpLastNum;
		    nPrecOp[nPrecNum]=nOpCode;
		    }
		else
		    {
		    nPrecNum=24;
		    MessageBeep(0);
		    }
		nPrecNum++;
		}
	    else
		{

		/* do the last operation and then if the precedence array is not 
		   empty or the top is not the '(' demarcator then pop the top
			of the array and recheck precedence against the new operator */

		fpNum=DoOperation (nOpCode, fpLastNum);
		if ((nPrecNum !=0)	&& (nPrecOp[nPrecNum-1]))
		{
		    nPrecNum--;
		    nOpCode=nPrecOp[nPrecNum] ;
			 fpLastNum=fpPrecNum[nPrecNum];
			 goto DoPrecedenceCheckAgain ;
		}

		if (!bError)
		    DisplayNum ();
		}
	    }

        fpLastNum=fpNum;
        fpNum=0.0;
        nNeg=1;
        nOpCode=wParam;
        bNoPrevEqu=bChangeOp=nDecNum=TRUE;
        bDecp=FALSE;
        return;
        }

    if (xwParam(CHOP,PERCENT))
        {
        /* Functions are unary operations.                            */

        /* If the last thing done was an operator, fpNum was cleared. */
        /* In that case we better use the number before the operator  */
        /* was entered, otherwise, things like 5+ 1/x give Divide By  */
        /* zero.  This way 5+=gives 10 like most calculators do.      */
        if (nLastCom >=AND && nLastCom <=PWR)
            fpNum=fpLastNum;

        SciCalcFunctions (wParam);

        if (bError)
            return;

        /* Display the result, reset flags, and reset indicators.     */
        DisplayNum ();

		  /* reset the bInv and bHyp flags and indicators if they are set 
		     and have been used */

		  if  (  bInv && (wParam == CHOP || wParam == SIN || wParam == COS ||
		                 wParam == TAN   || wParam == SQR || wParam == CUB ||
							  wParam == LOG   || wParam == LN || wParam == DMS))
		  {
            bInv=FALSE;
            SetBox (INV, FALSE);
		  }
		  if  (  bHyp && (wParam == SIN || wParam == COS || wParam == TAN))
		  {
				bHyp = FALSE ;
            SetBox (HYP, FALSE);
		  }
        bNoPrevEqu=TRUE;
        nNeg=1;
        return;
        }

    if (xwParam(BIN,HEX))
        {
        /* Change radix and update display.                           */
        if (nCalc==1)
            wParam=DEC;

        SetRadix (wParam);
        nDecNum=0;
        bDecp=FALSE;
        return;
        }

    /* Now branch off to do other commands and functions.                 */
    switch(wParam)
        {
        case IDM_COPY:
        case IDM_PASTE:
        case IDM_ABOUT:
        case IDM_SC:
        case IDM_SSC:
        case IDM_SEARCH:
        case IDM_USEHELP:
        case IDM_INDEX:
            /* Jump to menu command handler in scimenu.c.                 */
            MenuFunctions(wParam);
            DisplayNum ();
            break;

        case CLEAR: /* Total clear.                                       */
            fpTemp=fpLastNum=0.0;
            nPrecNum=nTempCom=nLastCom=nOpCode=nParNum=bFE=bChangeOp=FALSE;
            bNoPrevEqu=TRUE;

				/* clear the paranthesis status box indicator, this will not be
				   cleared for CENTR */

            SetDlgItemText(hgWnd, PARTEXT, szBlank);

            /* fall through */

        case CENTR: /* Clear only temporary values.                       */
            fpNum=0.0;
            nNeg=1;
            nDecNum=0;

            if (!nCalc)
                {
                EnableToggles (TRUE);
                /* Clear the INV, HYP indicators & leave (=xx indicator 
					    active   */
                SetBox (INV, bExp=bInv=FALSE);
                SetBox (HYP, bHyp=FALSE);

                /* Reset any exponentiation.                              */
                ShowExponent (-1);
                }

            bDecp=bError=FALSE;
            DisplayNum ();
            break;

        case STAT: /* Shift focus to Statistix Box if it's active.       */
            if (hStatBox)
                SetFocus(hStatBox);
            else
                SetStat (TRUE);
            break;

        case BACK: /* Divide number by current radix and truncate.        */

		      /* if we have a decimal point, but nDecNum = 1, we will back
				   over the decimal point */

				if  (bDecp && nDecNum == 1)
				{
                bDecp=FALSE;
                nDecNum=0;
				}

            if (bDecp && nDecNum > 1)
                {
                /* Temp is current fraction.  Decrements nDecNum.         */
                fpTemp=pow(10.0, (double) ((--nDecNum)-1));

                /* Chop off the last digit entered.                       */
                modf(fpNum*fpTemp, &fpx);
                fpNum=fpx/fpTemp;
                }
            else
                /* Nuke the last whole digit by simple division.          */
                modf(fpNum/(double) nRadix, &fpNum);

            if (fpNum==0.0)
                nNeg=1;

		   /* if 'nTempCom' is '0' the last digit entered before the BACK was
			   a zero and we are still in the case where the current number is
				0.000.... . In this case if nNumZeros is > 2, we should reduce
				it by 2, DisplayNum will increase it by one and on the whole we
				we will have one 0 less.  
				
				In this case if nNumZeros is = 1, it should be made 0 and also
				nTempCom should be set to '.' */

				if  (nTempCom == '0')
				    if  (nNumZeros >= 2)
					     nNumZeros -= 2 ;
					 else
					 {
					     nNumZeros = 0 ;
						  nTempCom = '.' ;
					 }

			/* if the number is now zero, but nDecNum is > 1, then nTempCom
			   must be set to '0' and nNumZeros must be nDecNum - 2 
				This is so that if you back on 0.002 you get 0.00 instead of
				just 0 */

				if  (fpNum == 0.0 && nDecNum > 1)
				{
				    nTempCom = '0' ;
					 nNumZeros = nDecNum - 2 ;
				}

            DisplayNum();
            break;

        /* EQU enables the user to press it multiple times after and      */
        /* operation to enable repeats of the last operation.  I don't    */
        /* know if I can explain what the hell I did here...              */
        case EQU:
            do
                {
                /* Last thing keyed in was an operator.  Lets do the op on*/
                /* a duplicate of the last entry.                         */
                if (nLastCom >=AND && nLastCom <=PWR)
                    fpNum=fpLastNum;

                if (nOpCode) /* Is there a valid operation around?        */
                    {
                    /* If this is the first EQU in a string, set fpHold=fpNum */
                    /* Otherwise let fpNum=fpTemp.  This keeps fpNum constant */
                    /* through all EQUs in a row.                         */
                    (bNoPrevEqu) ? (fpHold=fpNum):(fpNum=fpHold);

                    /* Do the current or last operation.                  */
                    fpNum=fpLastNum=DoOperation (nOpCode,fpLastNum);

                    /* Check for errors.  If this wasn't done, DisplayNum */
                    /* would immediately overwrite any error message.     */
                    if (!bError)
                        DisplayNum ();

                    /* No longer the first EQU.                           */
                    bNoPrevEqu=FALSE;
                    }

                if (nPrecNum==0 || nCalc==1)
                    break;

                nOpCode=nPrecOp[--nPrecNum];
                fpLastNum=fpPrecNum[nPrecNum];
                bNoPrevEqu=TRUE;
                }
            while (nPrecNum >= 0);						  

            bChangeOp=FALSE;
            break;



        case '(':
        case ')':
            nx=0;
            if (wParam=='(')
                nx=1;

            if ((nParNum >= 25 && nx) || (!nParNum && !nx))
                {
                MessageBeep(0);
                return;
                }

            if (nx)
                {
                /* Open level of parentheses, save number and operation.              */
                fpParNum[nParNum]=fpLastNum;
                nOp[nParNum++]=nOpCode;

					 /* save a special marker on the precedence array */
		          nPrecOp[nPrecNum++]=0 ;

                fpLastNum=0.0; /* Reset number and operation.                         */
                nTempCom=0;
                nOpCode=ADD;
                }
            else
                {
                /* Get the operation and number and return result.                    */
                fpNum=DoOperation (nOpCode, fpLastNum);

					 /* now process the precedence stack till we get to an 
					   opcode which is zero. */

                while (nOpCode = nPrecOp[--nPrecNum])
					 {
                    fpLastNum=fpPrecNum[nPrecNum];
                    fpNum=DoOperation (nOpCode,fpLastNum);
                }

					 /* now get back the operation and opcode at the beigining 
					    of this paranthesis pair */

                fpLastNum=fpParNum[--nParNum];
                nOpCode=nOp[nParNum];

					 /* if nOpCode is a valid operator then set bChangeOp to
					    be true else set it false */

					 if  (nOpCode)
                    bChangeOp=TRUE;
					 else
					     bChangeOp=FALSE ;
                }

            /* Set the "(=xx" indicator.                                          */
            lstrcpy(szJunk, "(=");
            lstrcat(szJunk, itoa(nParNum,szTemp,10));
            SetDlgItemText(hgWnd, PARTEXT, (nParNum) ? (szJunk) : (szBlank));

            if (bError)
                break;

            if (nx)
                {
                /* Build a display string of nParNum "("'s.                           */
                for (nx=0; nx < nParNum; nx++)
                    szJunk[nx]='(';

                szJunk[nx]=0; /* Null-terminate.                                  */
                SetDlgItemText(hgWnd, DISPLAY+nCalc, szJunk);
                bChangeOp=FALSE;
                }
            else
                DisplayNum ();

            break;

        case DEG:
        case RAD:
        case GRAD:
            nTrig = wParam-DEG;

            if (nRadix==10)
                nDecMode=nTrig;
            else
                {
                dwChop=dwLens[nTrig];
                nHexMode=nTrig;
                }

            CheckRadioButton(hgWnd, DEG, GRAD, nTrig+DEG);
            DisplayNum ();
            break;

        case SIGN:
            /* Change the sign.                                           */
            fpNum =-fpNum;
            nNeg  =-nNeg;
            DisplayNum ();
            break;

        case RECALL:
            /* Recall immediate memory value.                             */
            fpNum=fpMem;

            if (fpNum <0.0)
                nNeg=-1;
            else
                nNeg=1;

            DisplayNum ();
            break;

        case MPLUS:
            /* MPLUS adds fpNum to immediate memory and kills the "mem"   */
            /* indicator if the result is zero.                           */

            if (fpNum >0.0 && fpMem > 0.0)
                {
                fpSave=fpNum/10.0;
                fpSec=fpMem/10.0;

                if (fpSave+fpSec > 1e+307)
                    {
                    DisplayError (SCERR_OVERFLOW);
                    break;
                    }
                }

            fpMem+=fpNum;

            SetDlgItemText(hgWnd,MEMTEXT+nCalc, (fpMem) ? (" M"):(szBlank));
            break;

        case STORE:
        case MCLEAR:
            if (wParam==STORE)
                fpMem=fpNum;
            else
                fpMem=0.0;

            SetDlgItemText(hgWnd,MEMTEXT+nCalc,(fpMem) ? (" M"):(szBlank));
            break;

        case PI:
            if (nRadix==10)
                {
                /* Return c if bInv==FALSE, or 2c if bInv==TRUE.          */
                fpNum = (bInv) ? (2.0*PI_VAL) : (PI_VAL);
                DisplayNum ();
                SetBox (INV, bInv=FALSE);
                break;
                }
            else
                {
                MessageBeep(0);
                break;
                }

        case FE:
            /* Toggle exponential notation display.                     
			      Also the nNumZeros variable must be reset (fix for #5891) */
				nNumZeros = 0 ;
            bFE=!bFE;
            DisplayNum ();
            break;

        case EXP:
            if (bFE)
                DisplayNum ();

            nx=lstrlen(szfpNum);

            /* Test for exponent and exit if already active.              */
            if (szfpNum[nx-5]=='e'|| szfpNum[nx-3]=='e' || nRadix !=10)
                /* Cannot exponentiate non-decimal values.                */
                MessageBeep(0);
            else
                {
                if (fpNum==0.0)
                    {
                    fpNum=1.0;
                    DisplayNum ();
                    }

                bExp=TRUE;
                /* Start exponent driver.                                 */
                ShowExponent ('0');
                }
            break;

        case PNT:
            /* Set decimal point flag to true.Only on first use.  Only C  */
            /* or CE can clear bDecp.  bDecp only set in decimal mode.    */
            if (!bDecp && nRadix==10)
                {
                bDecp=TRUE;
                nDecNum=1;
		}

            break;


        /* Last three cases are toggles.                                  */
        case INV:
            SetBox (wParam, bInv=!bInv);
            break;

        case HYP:
            SetBox (wParam, bHyp=!bHyp);
            break;
        }
    return;
    }
```

## Description

Last command entered. */ Process all keyclicks whether by mouse or accelerator. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `wParam` | Declared as `wParam`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `hgWnd`, `fpNum`, `nCalc`, `bHyp`, `szBlank`, `dwChop`, `nNumZeros`, `nLastCom`, `wParam`.
- Calls detected in the body (see Calls section): `showexponent`, `displayerror`, `displaynum`, `statfunctions`, `setbox`, `dooperation`, `scicalcfunctions`, `setradix`, `menufunctions`, `enabletoggles`, `setstat`, `lstrcpy`, `lstrcat`, `lstrlen`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L248) | 248 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L89) | 89 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L110) | 110 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 248
short  NEAR GetKey(WORD, WORD);

void   NEAR ProcessCommands(WORD);
void   NEAR SetBox (WORD, BOOL);
void   NEAR SetNumDisplay(LONG);
```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 89
                {
                FlipThePuppy(nID);
                ProcessCommands (nID);
                }
            break;
```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 110

            if (nTemp <NUMKEYS)
                ProcessCommands(wParam);
            break;

```

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`
- [DisplayNum](/functions/calc/displaynum) — `void DisplayNum ()`
- [DoOperation](/functions/calc/dooperation) — `double NEAR DoOperation (short nOperation, double fpx)`
- [EnableToggles](/functions/calc/enabletoggles) — `void FAR PASCAL EnableToggles(BOOL bEnable)`
- [lstrcat](/functions/calc/lstrcat) — `PASCAL lstrcat (LPSTR, LPSTR)`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`
- [MenuFunctions](/functions/calc/menufunctions) — `void FAR PASCAL MenuFunctions(WORD nFunc)`
- [SciCalcFunctions](/functions/calc/scicalcfunctions) — `void FAR PASCAL SciCalcFunctions (WORD wOp)`
- [SetBox](/functions/calc/setbox) — `void NEAR SetBox (WORD id, BOOL bOnOff)`
- [SetRadix](/functions/calc/setradix) — `void NEAR SetRadix (WORD wRadix)`
- [SetStat](/functions/calc/setstat) — `void FAR PASCAL SetStat (BOOL bOnOff)`
- [ShowExponent](/functions/calc/showexponent) — `BOOL NEAR ShowExponent (short nDigit)`
- [StatFunctions](/functions/calc/statfunctions) — `void FAR PASCAL StatFunctions (WORD wParam)`

## Related

No other documented functions are defined in the same file.
