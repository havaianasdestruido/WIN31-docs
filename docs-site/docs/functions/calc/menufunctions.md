---
title: "MenuFunctions function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIMENU.C, lines 47–274. Defined in WIN31/APPS/CALC/SCIMENU.C lines 47 to 274 in the calc module of WIN31-docs."
keywords: ["MenuFunctions", "MenuFunctions", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/menufunctions"
sidebar_label: "MenuFunctions"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "MenuFunctions function reference \u00b7 WIN31-docs", "name": "MenuFunctions", "description": "Function defined in WIN31/APPS/CALC/SCIMENU.C, lines 47\u2013274. Defined in WIN31/APPS/CALC/SCIMENU.C lines 47 to 274 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/menufunctions", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "MenuFunctions", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/menufunctions"}]}, {"@type": "SoftwareSourceCode", "name": "MenuFunctions", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L47-L274"}]}`}</script>
</Head>

# `MenuFunctions`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIMENU.C, lines 47–274.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L47-L274) |
| Line range | 47–274 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `f8d2f28874c40a5e…` |
| Symbol ID | `MenuFunctions-a6618567` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L233), lines 233–233

## Signature

```c
void FAR PASCAL MenuFunctions(WORD nFunc)
```

## Full definition

```c
void FAR PASCAL MenuFunctions(WORD nFunc)
    {
    BOOL           bCanPaste=FALSE;
    HANDLE         hClipData;
    BYTE FAR       *lpClipData;
    BYTE           b, bLast;
    WORD           wParam;
    DWORD          dwClipSize;
    char	   szJunk[50], szWinIni[2];
    short          nx, nControl;
    static BYTE    rgbMap[CHARSCAN*2]=
                        {
                        'A',65,  'B',66,  'C',67,  'D',68,  'E',69,   'F',70,
                        '0',48,  '1',49,  '2',50,  '3',51,  '4',52,   '5',53,
                        '6',54,  '7',55,  '8',56,  '9',57,
                        '!',FAC, 'S',SIN, 'O',COS, 'T',TAN,
                        'R',REC, 'Y',PWR, '#',CUB, '@',SQR,
                        'M',DMS, 'N',LN,  'L',LOG, 'V',FE,
                        'X',EXP, 'I',INV, 'H',HYP, 'P',PI,
                        '/',DIV, '*',MUL, '%',MOD, '-',SUB,
                        '=',EQU, '+',ADD, '&',AND, '|',OR,
                        '^',XOR, '~',COM, ';',CHOP,'<',LSHF,
                        '(',40,  ')',41,  '.',PNT,',',PNT,
                        '\\',    DATA,
                        'Q',     CLEAR,
                        'S'+128, STAT,
                        'M'+128, STORE,
                        'P'+128, MPLUS,
                        'C'+128, MCLEAR,
                        'R'+128, RECALL,
                        'A'+128, AVE,
                        'T'+128, SUM,
                        'D'+128, DEV,
                        '2'+128, DEG,
                        '3'+128, RAD,
                        '4'+128, GRAD,
                        '5'+128, HEX,
                        '6'+128, DEC,
                        '7'+128, OCT,
                        '8'+128, BIN,
                        '9'+128, SIGN,
                        };




    switch (nFunc)
        {
        case IDM_COPY:

		  	   /* copy the string into work buffer. We may have to work on it */
				lstrcpy (szJunk,szfpNum) ;

				/* if no decimal point has been hit then take off the last 
				   decimal point from the string */
				if  (!bDecp)
				{
					 nx = lstrlen (szJunk) ;
					 if  (szJunk [nx-1] == szDec [0])
					     szJunk [nx-1] = 0 ;
			   }
		      
            /* Copy text to the clipboard through the hidden edit control.*/
            SetWindowText(hEdit, szJunk);
            SendMessage(hEdit, EM_SETSEL, 0, MAKELONG(0,XCHARS));
            SendMessage(hEdit, WM_CUT, 0, 0L);
            break;

        case IDM_PASTE:
            /* Get a handle on the clipboard data and paste by sending the*/
            /* contents one character at a time like it was typed.        */
            if (!OpenClipboard(hgWnd))
                {
		MessageBox(hgWnd, rgpsz[IDS_NOPASTE], rgpsz[IDS_CALC],
                           MB_OK | MB_ICONEXCLAMATION);
                break;
                }

            hClipData=GetClipboardData(CF_TEXT);
            dwClipSize=GlobalSize(hClipData);
            lpClipData=GlobalLock(hClipData);
            bLast=0;

            while (!bError && dwClipSize>0)
                {
                /* Continue this as long as no error occurs.  If one      */
                /* does then it's useless to continue pasting.            */
#ifdef DBCS
                if( IsDBCSLeadByte( b = *lpClipData ) )
                    dwClipSize -= 2;
                else
                    dwClipSize--;
                lpClipData = AnsiNext( lpClipData );
#else
                b=*lpClipData++;
                dwClipSize--;
#endif

                /* Skip spaces and LF and CR.                             */
                if (b==32 || b==10 || b==13)
                    continue;

/*---------------------------------------------------------------------------;
; Now we will check for certain special cases. These are:			           ;
;                                                                            ;
;		(1) Unary Minus. If bLast is still 0 and b is '-' we will force b to   ;
;         be the code for 'SIGN'.											           ;
;		(2) If b is 'x' we will make it the code for EXP						     ;
;	   (3) if bLast is 'x' and b is '+' we will ignore b, as '+' is the dflt. ;
;     (4) if bLast is 'x' and b is '-' we will force b to be SIGN.           ;
;													                                      ;
;  In case (3) we will go back to the top of the loop else we will jmp off   ;
;  to the sendmessage point, bypassing the table lookup.						     ;
;---------------------------------------------------------------------------*/

					 /* check for unary minuses */
					 if  (!bLast && b == '-')
					 {
					 	  bLast = b ;
						  b = SIGN ;
						  goto MappingDone ;
					 }

					 /* check for 'x' */
					 if  ((b == 'x' || b == 'e') && nRadix == 10)
					 {
						  bLast = 'x' ;
					     b = EXP ;
						  goto MappingDone ;
					 }

					 /* if the last character was a 'x' & this is '+' - ignore */
					 if  (bLast=='x' && b =='+' && nRadix == 10)
					     continue ;

					 /* if the last character was a 'x' & this is '-' - change
					    it to be the code for SIGN */
					 if  (bLast=='x' && b=='-' && nRadix == 10)
					 {
					     bLast = b ;
						  b = SIGN ;
						  goto MappingDone ;
					 }

/* -by- AmitC	*/
/*--------------------------------------------------------------------------*/


                /* Check for control character.                           */
                if (bLast==':')
                    nControl=128;
                else
                    nControl=0;

                bLast=b;
                if (b==':')
                    continue;

                b=toupper(b)+nControl;

                nx=0;
                while (b!=rgbMap[nx*2] && nx < CHARSCAN)
                    nx++;

                if (nx==CHARSCAN)
                    break;

		b=rgbMap[(nx*2)+1];

		/* MOD==PERCENT in Standard mode			  */
		if (b==MOD && nCalc==1)
		    b==PERCENT;

MappingDone:
                /* Send the message to the window.                        */
                nx=LOWORD(AnsiUpper((LPSTR)MAKELONG((int)b, 0)));
                SendMessage(hgWnd, WM_COMMAND,
                            (WORD)b,
                            MAKELONG(0,1));
                }
            GlobalUnlock(hClipData);
            CloseClipboard();
            break;

        case IDM_ABOUT:
            /* Start the About Box.                                       */
            if(ShellAbout(hgWnd, rgpsz[IDS_CALC], rgpsz[IDS_CREDITS], LoadIcon(hInst, (LPSTR)"SC")) == -1)
	    	MemErrorMessage();
	
            break;

        case IDM_SC:
        case IDM_SSC:
            if (nCalc != nFunc-(short)IDM_SC)
		{
		nLayout=nFunc-(short)IDM_SC;
		szWinIni[0]='0'+(char)nLayout;
		szWinIni[1]=0;
		WriteProfileString(szAppName, "layout", szWinIni);

                if (hStatBox && !nCalc)
                    SetStat(FALSE);

                bFirstPaint=TRUE;

                InitSciCalc (TRUE);
                }

            break;

/* Standard Help Menu stuff.   18 September 1989   Clark R. Cyr */
        case IDM_USEHELP:
            if(!WinHelp(hgWnd, (LPSTR)NULL, HELP_HELPONHELP, 0L))
	    	MemErrorMessage();
	    		    break;

        case IDM_INDEX:
            if(!WinHelp(hgWnd, (LPSTR) rgpsz[IDS_HELPFILE], HELP_INDEX, 0L))
	    	MemErrorMessage();
            break;

        case IDM_SEARCH:
	    if(!WinHelp(hgWnd, rgpsz[IDS_HELPFILE], HELP_PARTIALKEY, (DWORD)(LPSTR)""))
	    	MemErrorMessage();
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
| `nFunc` | Declared in the signature as `WORD nFunc`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `hInst`, `hgWnd`, `szfpNum`, `bFirstPaint`, `nCalc`, `FAR`.
- Calls detected in the body (see Calls section): `lstrcpy`, `lstrlen`, `shellabout`, `memerrormessage`, `setstat`, `initscicalc`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L233) | 233 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L340) | 340 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 233
void   FAR PASCAL EnableToggles(BOOL bEnable);
void   FAR PASCAL InitSciCalc (BOOL);
void   FAR PASCAL MenuFunctions(WORD);
void   FAR PASCAL SciCalcFunctions (WORD);
void   FAR PASCAL SetStat (BOOL);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 340
        case IDM_INDEX:
            /* Jump to menu command handler in scimenu.c.                 */
            MenuFunctions(wParam);
            DisplayNum ();
            break;
```

## Calls

- [InitSciCalc](/functions/calc/initscicalc) — `void FAR PASCAL InitSciCalc (BOOL bViewChange)`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`
- [MemErrorMessage](/functions/calc/memerrormessage) — `void NEAR PASCAL MemErrorMessage(void)`
- [SetStat](/functions/calc/setstat) — `void FAR PASCAL SetStat (BOOL bOnOff)`
- [ShellAbout](/functions/calendar/shellabout) — `PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon)`

## Related

- [MemErrorMessage](/functions/calc/memerrormessage) (`WIN31/APPS/CALC/SCIMENU.C:41`)
