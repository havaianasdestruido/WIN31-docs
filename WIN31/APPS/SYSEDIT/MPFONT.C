/*
 *  MPFONT.C
 *
 *  Font selection for Multipad
 */

#include "sysedit.h"

/*
 *  data structure passed to the enumeration procedure
 */
typedef struct _enumdata
    {
    HMENU hMenu;
    WORD id;
    } ENUMDATA, FAR * LPENUMDATA;

/*
 *  FontEnumProc()
 *
 *  Adds the facename to the popup menu in the low word of lParam.
 *  Called indirectly by the EnumFonts() function.
 */

short FAR PASCAL FontEnumProc(
    LPLOGFONT lpLF,
    LPTEXTMETRIC lpTM,
    short type,
    LPENUMDATA lpED)
{
    WORD id;
    int flag = MF_APPEND;

    id = lpED->id + cFonts++;

    if (!(cFonts % 10))
	flag |= MF_MENUBARBREAK;

    return ChangeMenu(lpED->hMenu,NULL,lpLF->lfFaceName,id,flag);
}

/*
 *  AddFontsToMenu()
 *
 *  Adds a list of screen font typefaces to the popup menu referred to by
 *  hMenu.
 *
 *  They will be assigned command id's IDM_FONT + index ( + 100 if OEM )
 */

VOID FAR PASCAL AddFontsToMenu(HMENU hMenu)
{
    FARPROC lpfn;
    HDC hdc;
    ENUMDATA enumdata;

    lpfn = MakeProcInstance(FontEnumProc,hInst);

    hdc = GetDC(hwndFrame);

    enumdata.id = IDM_FACENAME;
    enumdata.hMenu = hMenu;

    EnumFonts(hdc,NULL,lpfn,(LPSTR)&enumdata);

    ReleaseDC(hwndFrame,hdc);
    FreeProcInstance(lpfn);
}

/*
 *  ChangeFont()
 *
 *  Changes the font in an edit control (actually, hwndActiveEdit, since
 *  this is always called from CommandHandler()).
 *
 */

VOID FAR PASCAL ChangeFont( WORD iFace, WORD iSize )
{
    char szFace[40];
    HANDLE hFontNew;
    HANDLE hFontOld;
    HANDLE hMenu;

    hFontOld=(HANDLE)SendMessage(hwndActiveEdit,WM_GETFONT,0,0L);

    if (!iFace)
	iFace = GetWindowWord(hwndActive,GWW_FACE);
    if (!iSize)
	iSize = GetWindowWord(hwndActive,GWW_SIZE);

    if (iFace > IDM_FACENAME || iSize > IDM_POINTSIZE)
	{
	if (iFace > IDM_FACENAME)
	    GetMenuString(GetMenu(hwndFrame),iFace,szFace,sizeof(szFace),
		MF_BYCOMMAND);
	else
	    szFace[0]=0;

	hFontNew = CreateFont(
	    iSize-IDM_POINTSIZE,    /* height */
	    0,			    /* default width */
	    0,			    /* no escapement */
	    0,			    /* normal orientation */
	    0,			    /* default weight */
	    0,			    /* not italic */
	    0,			    /* not underlined */
	    0,			    /* not struck out */
	    2,			    /* pick a character set which will allow
				     * both OEM and ANSI to be selected
				     */
	    OUT_DEFAULT_PRECIS,     /* default output precision */
	    CLIP_DEFAULT_PRECIS,    /* and clipping precision */
	    DEFAULT_QUALITY,	    /* I am easy to please... */
	    FF_DONTCARE,	    /* only care about face, really */
	    szFace);		    /* what we really want... */

	if (!hFontNew)
	    return;
	}
    else
	{
	hFontNew = NULL;
	}

    SetWindowWord(hwndActive,GWW_FACE,iFace);
    SetWindowWord(hwndActive,GWW_SIZE,iSize);

    SendMessage(hwndActiveEdit,WM_SETFONT,hFontNew,1L);

    if (hFontOld)
	DeleteObject(hFontOld);
}
