/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
*                                                                       *
*         descr:  text synthesis for outline and shadow                 *
*         date:    02/19/87 @ 16:50                                     *
\***********************************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NORASTEROPS
#undef NOCLIPBOARD
#undef NOMB
#undef NOKERNEL
#undef NOMEMMGR
#undef NOLSTRING

#ifdef PENWIN
#undef NOMSG
#endif

// Added by pat 6-21-91
//#define WIN31

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"

#ifdef DBCS_IME
#include <winnls.h>
#endif

#ifdef PENWIN
#include <penwin.h>
extern int (FAR PASCAL *lpfnProcessWriting)(HWND, LPRC);
BOOL PUBLIC TapInText( POINT tapPt );
extern (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL);
extern BOOL (FAR PASCAL *lpfnCorrectWriting)(HWND, LPSTR, int, LPRC, DWORD, DWORD);
extern BOOL (FAR PASCAL *lpfnIsPenEvent)( WORD, LONG);
#endif


extern HWND pbrushWnd[];
extern BOOL imageFlag;
extern int theTool;
extern RECT imageView;
extern LOGFONT theFont;
extern BOOL outline, shadow;
extern int imagePlanes, imagePixels;
extern int paintWid;
extern DWORD *rgbColor;
extern int theForeg, theBackg;
extern BOOL updateFlag;
#ifdef PENWIN
extern BOOL TerminateKill;
extern BOOL fIPExists;
#endif

#define MAXBMWID 40
#define REDRAW 0
#define DELCHAR 1
#define ADDCHAR 2

extern HVBM hImageVBM;

static int yExtra;
static int xBitmap, yBitmap;
static TEXTMETRIC tm;
static HDC paintDC, charDC = NULL;
static HBITMAP charBitmap = NULL;
static BOOL inText = FALSE;
static POINT startPt;
static int charHgt;
static HFONT oldFont, newFont;
static int xMono;
static HDC hMonoDC;
static HBITMAP hMonoBM;
static HBRUSH hbForeg, hbBackg;
static HBITMAP hpForeg, hpBackg;

BOOL FAR PASCAL IsDBCSLeadByte( BYTE );

static int PRIVATE RedrawText(HWND hWnd);

/* For True Type fonts, takes into account negative C widths to determine
 * the correct TextExtent */
WORD GetBitmapTextWidth(
    HDC hDC,
    char *Line,
    int Len)
{
    DWORD Result;
    ABC abc;
    int width;

    Result = GetTextExtent(hDC, Line, Len);
    width = LOWORD(Result);
    if (GetCharABCWidths(hDC, Line[Len-1], Line[Len-1], &abc))
    {
        if (abc.abcC < 0)
            width += -abc.abcC;
    }
// Should add the A width of the first char in the line if A width is negative?
//        if (abc.abcA < 0)
//            width += -abc.abcA;
    return width;
}

static int PRIVATE MakeText(HDC paintDC, int x, int y,
        PSTR buff, int len, HDC charDC,
        BOOL bShadow, BOOL bOutline, int Action)
{
    int i, j;
    int left, width, extent;
    HBRUSH oldBrush;
    HDC theDC;

    if(len <= 0)
        return(0);

    /* yes, I do mean yExtra below, and the +1 is to work with script */
    width = LOWORD(GetBitmapTextWidth(hMonoDC, buff, len)) + yExtra + 1;

    if(Action == REDRAW) {
        left = - xBitmap / 2;
        theDC = paintDC;
    } else {
        left = width - xBitmap;
        theDC = charDC;
        if(left > xMono)
            return(0);

        SetWindowOrg(charDC, x+left, y-1);
        SetBrushOrg(charDC, -imageView.left-x-left-1, -imageView.top-y-2);

        if(Action == DELCHAR) {
            --len;
            VBitBlt(charDC, x+left, y-1, xBitmap, yBitmap,
                    hImageVBM, x+left+imageView.left, y-1+imageView.top, SRCCOPY);
        } else
            BitBlt(charDC, x+left, y-1, xBitmap, yBitmap,
                    paintDC, x+left, y-1, SRCCOPY);
    }
    PatBlt(hMonoDC, -xBitmap/2, 0, xMono, yBitmap, BLACKNESS);
    TextOut(hMonoDC, 0, 0, (LPSTR)buff, len);

    UnrealizeObject(hbBackg);
    oldBrush = SelectObject(theDC, hbBackg);
    if(bShadow) {
        for(i=0; i<5; ++i)
            BitBlt(theDC, x+left, y-i+3, width-left, yBitmap,
                    hMonoDC, left-i+3, 0, ROP_DSPDxax);
    } else if(bOutline) {
        for(i=0; i<3; ++i)
            for(j=0; j<3; ++j)
                BitBlt(theDC, x+left, y+j-1, width-left, yBitmap,
                        hMonoDC, left+i-1, 0, ROP_DSPDxax);
            if (oldBrush)
                SelectObject(theDC, oldBrush);
    }
    if (oldBrush)
        SelectObject(theDC, oldBrush);

    UnrealizeObject(hbForeg);
    oldBrush = SelectObject(theDC, hbForeg);
    BitBlt(theDC, x+left, y, width-left, yBitmap,
            hMonoDC, left, 0, ROP_DSPDxax);
    if (oldBrush)
        SelectObject(theDC, oldBrush);

    if(Action != REDRAW)
        BitBlt(paintDC, x+left, y-1, width-left, yBitmap,
                charDC, x+left, y-1, SRCCOPY);

    CopyToWork(x+left, y, width-left, yBitmap);

    return(xBitmap);
}

BOOL PRIVATE Text2DPInit(HWND hWnd)
{
    DWORD dwOrg;
    HFONT hOldFont;

    if(!(paintDC = GetDisplayDC(hWnd)))
        goto Error1;
    SetTextColor(paintDC, RGB(0, 0, 0));
    SetBkColor(paintDC, RGB(255, 255, 255));
    dwOrg = GetDCOrg(paintDC);
    SetBrushOrg(paintDC, LOWORD(dwOrg)-imageView.left-1,
            HIWORD(dwOrg)-imageView.top-1);

    if(!(newFont = CreateFontIndirect(&theFont)))
        goto Error2;
    hOldFont = SelectObject(paintDC, newFont);
    GetTextMetrics(paintDC, &tm);
    if (hOldFont)
        SelectObject(paintDC, hOldFont);

    startPt.y -= tm.tmAscent;  /* move start pt up */

    yExtra = shadow ? 4 : (outline ? 2 : 1);
    charHgt = tm.tmHeight + tm.tmExternalLeading + yExtra;

    xBitmap = 2*(tm.tmMaxCharWidth + yExtra + tm.tmOverhang);
    yBitmap = tm.tmHeight + yExtra;

    if(!(charBitmap = CreateBitmap(xBitmap, yBitmap,
            (BYTE)imagePlanes, (BYTE)imagePixels, NULL)))
        goto Error3;

    if(!(charDC = CreateCompatibleDC(paintDC)))
        goto Error4;
    SelectObject(charDC, charBitmap);
    SetTextColor(charDC, RGB(0, 0, 0));
    SetBkColor(charDC, RGB(255, 255, 255));

    xMono = paintWid - startPt.x + xBitmap/2;
    if(!(hMonoDC = CreateCompatibleDC(paintDC)))
        goto Error5;
    if(!(hMonoBM = CreateCompatibleBitmap(hMonoDC, xMono, yBitmap)))
        goto Error6;

    SelectObject(hMonoDC, hMonoBM);
    SelectObject(hMonoDC, newFont);
    SetWindowOrg(hMonoDC, -xBitmap/2, 0);
    SetBkColor(hMonoDC, RGB(0, 0, 0));
    SetTextColor(hMonoDC, RGB(255, 255, 255));

    if(!(hpForeg = CreatePatternBM(paintDC, rgbColor[theForeg])))
        goto Error7;
    if(!(hpBackg = CreatePatternBM(paintDC, rgbColor[theBackg])))
        goto Error8;
    if(!(hbForeg = CreatePatternBrush(hpForeg)))
        goto Error9;
    if(!(hbBackg = CreatePatternBrush(hpBackg)))
        goto Error10;

    return(TRUE);

Error10:
    DeleteObject(hbForeg);
Error9:
    DeleteObject(hpBackg);
Error8:
    DeleteObject(hpForeg);
Error7:
    DeleteObject(hMonoBM);
Error6:
    DeleteDC(hMonoDC);
Error5:
    DeleteDC(charDC);
Error4:
    DeleteObject(charBitmap);
Error3:
    DeleteObject(newFont);
Error2:
    ReleaseDC(hWnd, paintDC);
Error1:
    inText = FALSE;
    return(FALSE);
}


/********************************************************
*                                                       *
*         file:    TextDP.c                             *
*         system: PC Paintbrush for MS-Windows          *
*         descr:  text draw proc                        *
*         date:    03/19/87 @ 16:55                     *
********************************************************/

#ifdef KOREA
BOOL WasInterim;
BOOL interim;
#endif

static POINT endPt;
static int buffIdx, lineLen;
static unsigned char textBuff[TEXTBUFFsize+1], *linePtr;
static unsigned char tempBuff[TEXTBUFFsize+1], *ptempBuff, *ptextBuff;

void Text2DP(hWnd, code, wParam, newPt)
HWND hWnd;
unsigned code, wParam;
POINT newPt;
{
    static BOOL fDBCSchar = FALSE;			
    unsigned char c;

    switch (code) {
    case WM_LBUTTONDOWN:

#ifdef PENWIN // NOTE: there is a matching ifdef for the closing brace
      ShowCursor(FALSE);    // Hide cursor
      if( !lpfnRegisterPenApp || (*lpfnProcessWriting)(hWnd, NULL) < 0)
        {
        if(lpfnIsPenEvent && ((*lpfnIsPenEvent)( code, GetMessageExtraInfo())))
          { 
          if(fIPExists)
            {
            if(TapInText(newPt))
              {
              ShowCursor(TRUE);    // Unhide cursor
              break;
              }  
            }
          }
#endif // PENWIN
   		  /* initialize text input */
           SendMessage(hWnd, WM_TERMINATE, 0, 0L);
	   /* Set the update flag so that the text will get saved down
	    * on the next WM_TERMINATE message.  Note that we do not call
	    * UpdFlag because we do not want Undo enabled (since it does
	    * nothing with the text tool).  This flag has just been cleared
	    * by the previous WM_TERMINATE call.
	    * BUG #8871 GEORGEP 9 DEC 91
	    */
	   updateFlag = TRUE;

           inText = TRUE;

#ifdef PENWIN
           // Clear the textBuff
           while (buffIdx--)
              textBuff[buffIdx] = NULL;
#endif        
           lineLen = buffIdx = 0;
           linePtr = textBuff;
           *linePtr = '\0';
		  
           startPt = newPt;
           if(!Text2DPInit(hWnd))
               break;
           endPt = startPt;

#ifdef DBCS_IME
	   /* I am sure the current IME input mode is disabled at this time */
	   WINNLSEnableIME(NULL,TRUE);
#endif

           CreateCaret(hWnd, (HBITMAP)NULL, 1, yBitmap);
#ifdef PENWIN
           fIPExists = TRUE;
#endif        
           SetCaretPos(endPt.x, endPt.y);
           ShowCaret(hWnd);
#ifdef PENWIN
        }
      ShowCursor(TRUE);    // Hide cursor
#endif // PENWIN
        break;

    /* display a typed character */
#ifdef KOREA
    case WM_INTERIM:
#endif
    case WM_CHAR:
        if(!inText)
            break;

        HideCaret(NULL);
        c = (unsigned char)wParam;

        if(c == BS && buffIdx <= 0) {
            /* do nothing */
        } else if(c == BS) {
            if( AnsiPrev(textBuff,&textBuff[buffIdx]) ==		
                 (LPSTR)&textBuff[buffIdx-2] ){					
                 --buffIdx;										
                 fDBCSchar = TRUE;								
            }													
            --buffIdx;

            if(lineLen == 0) {
                endPt.y -= charHgt;
                for(--linePtr;
                        *(linePtr-1)!=CR && linePtr>textBuff;
                        --linePtr, ++lineLen)
                    /* do nothing */ ;
                if (lineLen > 0)
                    endPt.x = startPt.x + yExtra - tm.tmOverhang +
                            LOWORD(GetTextExtent(hMonoDC, linePtr, lineLen));
                else
                    endPt.x = startPt.x;
            } else {
                if( fDBCSchar ){								
                     MakeText(paintDC, startPt.x, endPt.y,		
                          linePtr, lineLen, charDC, shadow, outline, DELCHAR);	
                     lineLen--;									
                }												
                MakeText(paintDC, startPt.x, endPt.y,
                        linePtr, lineLen, charDC, shadow, outline, DELCHAR);
                --lineLen;
            }

#ifdef PENWIN
            textBuff[buffIdx] = NULL;
#endif
            if (lineLen > 0)
                endPt.x = startPt.x + yExtra - tm.tmOverhang +
                        LOWORD(GetTextExtent(hMonoDC, linePtr, lineLen));
            else
                endPt.x = startPt.x;
            SetCaretPos(endPt.x, endPt.y);
            fDBCSchar = FALSE;					/* DBCS */
        } else if(c == CR && buffIdx < TEXTBUFFsize) {
            textBuff[buffIdx++] = c;
            linePtr = &textBuff[buffIdx];
            lineLen = 0;

            endPt.x = startPt.x;
            endPt.y += charHgt;
            SetCaretPos(endPt.x, endPt.y);
        } else if(buffIdx < TEXTBUFFsize) {
            textBuff[buffIdx++] = c;					
            ++lineLen;									
	    if( !IsDBCSLeadByte(c) || fDBCSchar ){
		fDBCSchar = FALSE;
#ifndef KOREA
		MakeText(paintDC, startPt.x, endPt.y,
		    linePtr, lineLen, charDC, shadow, outline, ADDCHAR);
		endPt.x = startPt.x + yExtra - tm.tmOverhang +
		    LOWORD(GetTextExtent(hMonoDC, linePtr, lineLen));
		SetCaretPos(endPt.x, endPt.y);
            } else if( IsDBCSLeadByte(c) )				
		fDBCSchar = TRUE;

#else  // Hangeul interim character support

		if (WasInterim)
		    MakeText(paintDC, startPt.x, endPt.y,
			linePtr, lineLen, charDC, shadow, outline, DELCHAR);
		MakeText(paintDC, startPt.x, endPt.y,
		    linePtr, lineLen, charDC, shadow, outline, ADDCHAR);

		if (interim) {
		    buffIdx -= 2;
		    lineLen -= 2;
		} else
		    endPt.x = startPt.x + yExtra - tm.tmOverhang +		       /* DBCS */
			LOWORD(GetTextExtent(hMonoDC, linePtr, lineLen));
		SetCaretPos(endPt.x, endPt.y);
	    } else if( IsDBCSLeadByte(c) ) {
		WasInterim = interim;
		interim = (LOBYTE (newPt.y) == 0xF0);
		fDBCSchar = TRUE;
	    }
#endif // KOREA

	}

        ShowCaret(hWnd);
        break;

    /* font related menu item or color was selected */
    case WM_CHANGEFONT:
        if(!inText)
            break;

	/* Clear the update flag so that the current text will not get
	 * saved down on the next WM_TERMINATE message.  (It was set on the
	 * LBUTTONDOWN message).
	 * BUG #8871 GEORGEP 10 DEC 91
	 */
	updateFlag = FALSE;

        SendMessage(hWnd, WM_TERMINATE, 0, 0L);
        inText = TRUE;

        /* Actually, we just want an undo here, and later we will redo */
        UndoRect(0, 0, 0, 0);

        startPt.y += tm.tmAscent;  /* move start point back to center */
        if(!Text2DPInit(hWnd))
            break;

        endPt = startPt;
        RedrawText(hWnd);

	/* Set the update flag so that the text will get saved down
	 * on the next WM_TERMINATE message.  Note that we do not call
	 * UpdFlag because we do not want Undo enabled (since it does
	 * nothing with the text tool).  This flag has just been cleared
	 * above.
	 * BUG #8871 GEORGEP 9 DEC 91
	 */
	updateFlag = TRUE;

        break;

    case WM_PASTE:
        if (inText)
        {
            /* In text mode, we have already established a startPt 
             * Paste clipbrd text at the end of the current text buffer */
            if (PasteTextFromClipbrd())
                imageFlag = TRUE;
        }
        else 
        {
            /* Tell the user to identify the startPt for the Paste and then 
             * try again */
            SimpleMessage(IDSTextPasteMsg, "", MB_OK);
        }
        break;

    /* terminate text input */
    case WM_TERMINATE:
        UpdatImg();        /* We use undo to redraw text, so we must do
			    * UpdatImg every time a new text block is started,
			    * so Undo does not really work for the text tool.
			    * Making it work would be a new feature
			    * BUG 8871 - GEORGEP - 9 DEC 91
			    */

        if(!inText)
            break;
        inText = FALSE;

#ifdef DBCS_IME
	/* I am sure the current IME input mode is enabled at this time */
	WINNLSEnableIME(NULL,FALSE);
#endif

        DestroyCaret();
#ifdef PENWIN
        fIPExists = FALSE;
#endif        

        DeleteDC(charDC);
        DeleteObject(charBitmap);

        DeleteDC(hMonoDC);
        DeleteObject(hMonoBM);

        DeleteObject(hbForeg);
        DeleteObject(hbBackg);
        DeleteObject(hpForeg);
        DeleteObject(hpBackg);

        DeleteObject(newFont);
        ReleaseDC(hWnd, paintDC);
        break;

#ifdef PENWIN
	case WM_CORRECTTEXT:
        if(!inText)
            break;
        
        // Set TerminateKill so that the WM_TERMINATE is not sent 
        TerminateKill = FALSE;
        HideCaret(hWnd);
        if((*lpfnCorrectWriting)( hWnd, (LPSTR)textBuff, TEXTBUFFsize, NULL,
                      CWR_STRIPLF|CWR_STRIPTAB, NULL))
           {
#ifdef STRIPLINEFEEDS
           ptempBuff = tempBuff;
           ptextBuff = textBuff;
           
           // Also need to strip tabs for now.
		     while( *ptextBuff )
              {
              if( *ptextBuff != 0x0a && *ptextBuff != 0x09 )
                 *ptempBuff++ = *ptextBuff;
              ptextBuff++;
              }
           *ptempBuff = NULL;

           lstrcpy((LPSTR)textBuff,(LPSTR)tempBuff);
#endif // STRIPLINEFEEDS
           buffIdx = lstrlen((LPSTR)textBuff);
           }
        TerminateKill = TRUE;
        UndoRect(0, 0, 0, 0);
        endPt = startPt;
        RedrawText(hWnd);
        ShowCaret(hWnd);
        break;
#endif // PENWIN

    default:
        break;
    }
}

static int PRIVATE RedrawText(
    HWND hWnd)
{
    int i;

    for(i=lineLen=0, linePtr=textBuff; i < buffIdx; ++i) {
        if (textBuff[i] == CR) {
            MakeText(paintDC, startPt.x, endPt.y,
                    linePtr, lineLen, charDC, shadow, outline, REDRAW);
            linePtr += lineLen + 1;
            lineLen = 0;
            endPt.y += charHgt;
        } else
            ++lineLen;
    }
    MakeText(paintDC, startPt.x, endPt.y,
            linePtr, lineLen, charDC, shadow, outline, REDRAW);

    if (lineLen > 0)
        endPt.x = startPt.x + yExtra - tm.tmOverhang +
                LOWORD(GetTextExtent(hMonoDC, linePtr, lineLen));
    else
        endPt.x = startPt.x;
    CreateCaret(hWnd, (HBITMAP)NULL, 1, yBitmap);
#ifdef DBCS_IME
    /* I am sure that the current IME input mode is disabled at this time */
    WINNLSEnableIME(NULL,TRUE);
#endif

#ifdef PENWIN
        fIPExists = TRUE;
#endif        
    SetCaretPos(endPt.x, endPt.y);
    ShowCaret(hWnd);
    return TRUE;
}

int PasteTextFromClipbrd(
    void)
{
    HANDLE hText;
    LPSTR lpText;
    int i, j, TextLen;
    HWND hWnd = pbrushWnd[PAINTid];

    /* quit if we cannot open the clipbrd */
    if (!OpenClipboard(hWnd))
    {
        PbrushOkError(IDSNoClipboard, MB_ICONEXCLAMATION);
        return FALSE;
    }

    if (!(hText = GetClipboardData(CF_TEXT)) || !(lpText = GlobalLock(hText)))
    {
        CloseClipboard();
        return FALSE;
    }

    TextLen = lstrlen(lpText);
    if ((TextLen + lstrlen(textBuff)) >= TEXTBUFFsize)
    {
        GlobalUnlock(hText);
        CloseClipboard();
        return FALSE;
    }

    for (i = 0, j = 0; j < TextLen; j++)
    {
        if (lpText[j] != LF)    /* skip LF */
        {
            textBuff[buffIdx+i] = lpText[j];
            i++;
        }
    }

    textBuff[buffIdx+i] = 0;
    buffIdx = lstrlen(textBuff);

    GlobalUnlock(hText);
    CloseClipboard();
    SendMessage(hWnd, WM_CHANGEFONT, 0, 0L);
    return TRUE;
}

#ifdef PENWIN
BOOL PUBLIC TapInText( POINT tapPt )
{
int cch = 0,idx = 0;
int temp_y, end_x;


	// check if tapped outside of text (LEFT | ABOVE | BELOW)
	if( tapPt.x < startPt.x || tapPt.y < startPt.y || tapPt.y > endPt.y+charHgt)
		return FALSE;

	temp_y = startPt.y+charHgt;	

	// walk the text buffer
	while( idx <= buffIdx )
	{
		if( textBuff[idx] != CR && idx != buffIdx )
			cch++;
		else
		{
			if( tapPt.y < temp_y )  // user tapped in this line; calc endpoint
			{
				end_x = startPt.x + yExtra - tm.tmOverhang +			
                    LOWORD(GetTextExtent(hMonoDC, &textBuff[idx-cch], cch));	
				if( tapPt.x < end_x )  // is tap within line?
				{
					MessageBeep(0);
					return TRUE;
				}
				break;
			} 
			else 
			{
				cch = 0;
				temp_y += charHgt;
			}
		}
		idx++;
	}
	return FALSE;
}
#endif




