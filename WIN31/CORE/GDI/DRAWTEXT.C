/****************************Module*Header******************************\
* Module Name: drawtext.c
*
* Routines:
* INTEGER FAR	MFDrawText(HDC hDC, LPSTR lpchText, INTEGER cchText,
*				  LPRECT lprc, WORD format)
* LPSTR NEAR	SkipWord(LPSTR lpch, LPSTR lpchEnd, BOOL fBreakSpace)
* INTEGER FAR	TabText(INTEGER cx, INTEGER y, LPSTR lpchStart,
*				    LPSTR lpchEnd, INTEGER format)
* LPSTR NEAR	TabSkip(LPSTR lpStart, LPSTR lpEnd)
*
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* A general description of how the module is used goes here.
*
* Additional information such as restrictions, limitations, or special
* algorithms used if they are externally visible or effect proper use
* of the module.
\***********************************************************************/

/* Control manager stuff */

#define LSTRING
#define CTLMGR
#define NOMENUS
#define NOSOUND
#define NOCLIPBOARD
#define NOICON
#define NOMB
#define NOSYSMETRICS
#define NOMETAFILE
#define NOWH
#define NOCOMM

/* DrawText format flags */

#define DT_LEFT        0x00
#define DT_CENTER      0x01
#define DT_RIGHT       0x02
#define DT_TOP         0x00
#define DT_VCENTER     0x04
#define DT_BOTTOM      0x08
#define DT_WORDBREAK       0x10
#define DT_SINGLELINE      0x20
#define DT_EXPANDTABS      0x40
#define DT_TABSTOP     0x80
#define DT_NOCLIP      0x100
#define DT_EXTERNALLEADING 0x200
#define DT_CALCHEIGHT      0x400


#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gditype.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdipfont.inc"
#include    "gdilfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdidc.inc"
#include    "gdimeta.inc"
#include    "gdixform.inc"
#include    "gdipal.inc"
#include    "gdi.h"

#include    "vecttext.h"

#define CXMARGIN    16
#define TAB ((CHAR)'\t')
#define CR  ((CHAR)'\r')
#define LF  ((CHAR)'\n')
#define DT_HFMTMASK 0x03
#define DT_VFMTMASK 0x0c

typedef TEXTMETRIC   FAR *LPTEXTMETRIC;

HDC hDCDrawText;
INTEGER cxTab;
INTEGER xLeft;
INTEGER cxMax;
INTEGER xsign;
INTEGER ysign;
INTEGER cxChar;

LPSTR NEAR SkipWord(LPSTR, LPSTR, BOOL);

LPSTR FAR PASCAL	AnsiNext(LPSTR);
INTEGER FAR PASCAL	CheckMetaFile(INTEGER);
DWORD API		GetTextExtent(HDC,LPSTR,short);
DWORD FAR PASCAL	GetDCOrg(HDC);
short FAR PASCAL	IntersectVisRect(HDC, short, short, short, short);
INTEGER FAR PASCAL	MFDrawText(HDC hDC, LPSTR lpchText, INTEGER cchText,
					    LPRECT lprc, WORD format);
short FAR PASCAL	RestoreVisRgn(HDC);
short FAR PASCAL	SaveVisRgn(HDC);
LPSTR NEAR		TabSkip(LPSTR lpStart, LPSTR lpEnd);
INTEGER FAR		TabText(INTEGER, INTEGER, LPSTR, LPSTR, INTEGER);


/**************************Public*Routine*******************************\
*
* INTEGER FAR PASCAL MFDrawText(HDC hDC, LPSTR lpchText, INTEGER cchText,
*					 LPRECT lprc, WORD format)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* 	Added this nifty comment block.
\***********************************************************************/

INTEGER FAR PASCAL MFDrawText(HDC hDC, LPSTR lpchText, INTEGER cchText,
				       LPRECT lprc, WORD format)
{
    REGISTER INTEGER cx;
    REGISTER INTEGER y;
    RECT rc;
    INTEGER cyLine;
    CHAR  ch;
    LPSTR lpchEnd;
    LPSTR lpch;
    LPSTR lpchLine;
    LPSTR lpchLineEnd;
    INTEGER yLine;
    BOOL fDrawLine;
    TEXTMETRIC tm;
    DWORD org;
    DWORD extView, extPort;

    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE))
        return(FALSE);

    if (ISMETAFILE(hDC))
        return(CheckMetaFile(METADRAWTEXT));

    hDCDrawText = hDC;
    extView = GetViewportExt(hDCDrawText);
    extPort = GetWindowExt(hDCDrawText);

    xsign = 1;
    if ((LWORD(extView) ^ LWORD(extPort)) & 0x8000)
        xsign = -1;

    ysign = 1;
    if ((HWORD(extView) ^ HWORD(extPort)) & 0x8000)
        ysign = -1;

    if (!(format & DT_NOCLIP)) 
    {
        rc = *lprc;
        LPtoDP(hDC, (LPPOINT) & rc, 2);
        org = GetDCOrg(hDC);
        rc.left   += LWORD(org);
        rc.top    += HWORD(org);
        rc.right  += LWORD(org);
        rc.bottom += HWORD(org);
        SaveVisRgn(hDC);
        IntersectVisRect(hDC, rc.left, rc.top, rc.right, rc.bottom);
    }

    yLine = cyLine = 0;			// Make these 0 in case we exit early

// cxMax is a count, so we want it positive always
    if ((cxMax = (lprc->right - lprc->left) * xsign) == 0)
        goto Exit;

    if (cchText == 0)
        goto Exit;
    if (cchText == -1)
        cchText = lstrlen(lpchText);

// count variables are generally positive always, except where noted
    GetTextMetrics(hDC, (LPTEXTMETRIC) & tm);
// cyLine will be signed, space hack
    cyLine = (tm.tmHeight + ((format & DT_EXTERNALLEADING) ? tm.tmExternalLeading : 0)) * ysign;
// cxTab will not be signed
    cxTab  = (cxChar = tm.tmAveCharWidth) * ((format & DT_TABSTOP) ? HBYTE(format) : 8);
    xLeft  = lprc->left;
    y = lprc->top;

    lpchEnd = lpchText + cchText;
    if (format & DT_SINGLELINE) 
    {
        switch (format & DT_VFMTMASK) 
        {
        case DT_BOTTOM:
            y = lprc->bottom - tm.tmHeight * ysign;
            break;
        case DT_VCENTER:
            y = lprc->top + ((lprc->bottom - y - tm.tmHeight) >> 1) * ysign;
            break;
        }
        TabText(0, y, lpchText, lpchEnd, format);
        goto Exit;
    }

    cx    = 0;
    yLine = y;
    lpchLine = lpchLineEnd = lpchText;
    fDrawLine = FALSE;
    while (lpchText != lpchEnd) 
    {
        lpchLineEnd = lpch = SkipWord(lpchText, lpchEnd, (format & DT_WORDBREAK));
        cx = TabText(cx, 0, lpchText, lpch, -1);

        if ((format & DT_WORDBREAK) && cx > cxMax && lpchText != lpchLine) 
        {
            if (*lpchText == ' ')	// skip space at end of word if there
                lpchText++;
            lpchLineEnd = lpch = lpchText;		// back up
            fDrawLine = TRUE;
            cx = 0;
            y += cyLine;
        }
        else 
        {
            if ((ch = *lpch) == CR || ch == LF) 
            {						// ch = CR or LF
                if (*++lpch == (char)(ch ^ (LF ^ CR)))	// If followed by LF
                    lpch++;				// or CR, skip it
                fDrawLine = TRUE;
                cx = 0;
                y += cyLine;
            }
        }
        lpchText = lpch;		// point at beginning of next word
        if (fDrawLine) 
        {				// output current run if new line
            TabText(0, yLine, lpchLine, lpchLineEnd, format);
            yLine = y;
            lpchLine = lpchLineEnd = lpchText;
            fDrawLine = FALSE;
        }
    }
    TabText(0, yLine, lpchLine, lpchLineEnd, format);

Exit:
    if (!(format & DT_NOCLIP)) RestoreVisRgn(hDC);
    return(yLine + cyLine);
}


/**************************Public*Routine*******************************\
* INTEGER FAR TabText(INTEGER cx, INTEGER y, LPSTR lpchStart,
*				  LPSTR lpchEnd, INTEGER format)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
\***********************************************************************/

INTEGER FAR TabText(INTEGER cx, INTEGER y, LPSTR lpchStart,
				LPSTR lpchEnd, INTEGER format)
{
    LPSTR   lpch;
    REGISTER INTEGER x;

    x = xLeft;
    if (format != -1) 
    {
        if ((format & DT_HFMTMASK) != DT_LEFT) 
        {
            x = cxMax - TabText(0, 0, lpchStart, lpchEnd, -1);
            if ((format & DT_HFMTMASK) == DT_CENTER)
                x >>= 1;
            x += xLeft;
        }
    }

    if (format == -1 || (format & DT_EXPANDTABS)) 
    {
        while (TRUE) 
        {
            lpch = TabSkip(lpchStart, lpchEnd);
            if (format != -1 && !(format & DT_CALCHEIGHT))
                TextOut(hDCDrawText, x + (cx * xsign), y, lpchStart, lpch - lpchStart);
            cx += (INTEGER)GetTextExtent(hDCDrawText, lpchStart, lpch - lpchStart);
            if (lpch >= lpchEnd)
                break;
            if (*lpch == '\t') 
            {
                lpch++;
/* Add in .5 char width to round up to nearest char */
                cx = (((cx + (cxChar >> 1)) / cxTab) + 1) * cxTab;
            }
            lpchStart = lpch;
        }
    }
    else 
    {
        if (!(format & DT_CALCHEIGHT))
            TextOut(hDCDrawText, x + (cx * xsign), y, lpchStart, lpchEnd - lpchStart);
    }
    return(cx);
}


/**************************Public*Routine*******************************\
* LPSTR NEAR TabSkip(LPSTR lpStart, LPSTR lpEnd)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

LPSTR NEAR TabSkip(LPSTR lpStart, LPSTR lpEnd)
{
    while (lpStart < lpEnd) 
    {
        if (*lpStart == '\t')
            break;
        if (*lpStart == 0)
            lpStart++;
        else
            lpStart = AnsiNext(lpStart);
    }
    return(lpStart);
}


/**************************Public*Routine*******************************\
* LPSTR NEAR SkipWord(LPSTR lpch, LPSTR lpchEnd, BOOL fBreakSpace)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
\***********************************************************************/

LPSTR NEAR SkipWord(LPSTR lpch, LPSTR lpchEnd, BOOL fBreakSpace)
{
    REGISTER INTEGER ichNonWhite;

/*
    ichNonWhite is used to make sure we always make progress
    */

    ichNonWhite = 1;
    while (lpch < lpchEnd) 
    {
        switch (*lpch) 
        {
        case '\r':
        case '\n':
        case '\t':
            return(lpch + ichNonWhite);
            break;
        case ' ':
            if (fBreakSpace) 
            {
                return(lpch + ichNonWhite);
                break;
            }
/* else fall thru */
        default:
            if (*lpch == 0)
                lpch++;
            else
                lpch = AnsiNext(lpch);
            ichNonWhite = 0;
            break;
        }
    }
    return lpch - 1;
}
