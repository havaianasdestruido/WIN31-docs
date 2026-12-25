/**************************************************************************/
/*** SCICALC Scientific Calculator for Windows 3.00.12                  ***/
/*** By Kraig Brockschmidt, Microsoft Co-op, Contractor, 1988-1989      ***/
/*** (c)1989 Microsoft Corporation.  All Rights Reserved.               ***/
/***                                                                    ***/
/*** scimenu.c                                                          ***/
/***                                                                    ***/
/*** Functions contained:                                               ***/
/***    MenuFunctions--handles menu options.                            ***/
/***                                                                    ***/
/*** Functions called:                                                  ***/
/***    DisplayNum                                                      ***/
/***                                                                    ***/
/*** Last modification Thu  06-Dec-1989                                 ***/
/*** (-by- Amit Chatterjee [amitc])                                     ***/
/***                                                                    ***/
/*** Modified the 'PASTE' menu to check for unary minus, e, e+ & e-     ***/
/*** in DEC mode.														               ***/
/***                                                                    ***/
/*** Also modified the COPY code to not copy the last '.' in the display***/
/*** if a decimal point has not been hit.									      ***/
/***                                                                    ***/
/**************************************************************************/

#include "scicalc.h"
#include <shellapi.h>
#include <ctype.h>

#define CHARSCAN    67

extern double      fpNum;
extern HANDLE      hInst;
extern HWND        hgWnd, hEdit, hStatBox;
extern char	   szfpNum[50], szAppName[10], nLayout, szDec[5],
		   *rgpsz[CSTRINGS];
extern BOOL        bFirstPaint, bError, bDecp;
extern short       nCalc, nRadix;


/* Menu handling routine for COPY, PASTE, ABOUT, and HELP.                */
void NEAR PASCAL MemErrorMessage(void)
{
	MessageBeep(0);
	MessageBox(hgWnd,rgpsz[IDS_STATMEM],NULL,MB_OK|MB_ICONHAND);
}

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

