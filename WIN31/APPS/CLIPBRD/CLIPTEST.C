/* Cliptest.c -- Clipboard test application */


#include "windows.h"
#include "cliptest.h"

/* The following three variables are initialized once when the application
** is first loaded and then copied into each succeeding instance, using the
** GetInstanceData procedure */

HBRUSH hbrWhite;
HBRUSH hbrBlack;
HBRUSH hbrGray;

long FAR PASCAL CliptestWndProc(HWND, unsigned, WORD, LONG);

CliptestCreate(hwnd, lParam)
HWND  hwnd;
LONG  lParam;
{

}

CliptestSize(hWnd, x, y, code)
HWND hWnd;
int x, y;
int code;
{
    switch (code)
    {
        case SIZEICONIC:
            break;
        case SIZEFULLSCREEN:
            break;
        case SIZENORMAL:
            break;
    }
}

CliptestTimer(hWnd, id)
HWND hWnd;
WORD id;
{
    /* A timer event has occurred with ID id.  Process it here. */
}


CliptestPaint(hWnd, hDC, fErase)
HWND hWnd;
HDC hDC;
BOOL fErase;
{
    /* Here the application paints its window. */
}

CliptestGetFocus(hWnd, hWndPrevFocus)
HWND hWnd;
HWND hWndPrevFocus;
{
}

CliptestLoseFocus(hWnd, hWndNewFocus)
HWND hWnd;
HWND hWndNewFocus;
{
}

CliptestCommand(hWnd, id, hWndCtl, codeCtl)
HWND hWnd;
int id;
HWND hWndCtl;
int codeCtl;
{
 if (!OpenClipboard( hWnd))
    return;
 EmptyClipboard();

 switch (id) {
    case miPalette:
        CopyPalette(hWnd);
	break;
    case miBitmap:
        CopyBitmap( hWnd );
        break;
    case miAnisotropic:
        CopyAnisotropic( hWnd );
        break;
    case miIsotropic:
        CopyIsotropic( hWnd );
        break;
    case miHiEnglish:
        CopyAbsolute( hWnd, 2500, 2500, MM_HIENGLISH, ".001 in." ); /* 2.5" sq */
        break;
    case miLoEnglish:
        CopyAbsolute( hWnd, 300, 300, MM_LOENGLISH, ".01 in." ); /* 3" sq */
        break;
    case miHiMetric:
        CopyAbsolute( hWnd, 5000, 5000, MM_HIMETRIC, ".01 mm" );
        break;
    case miLoMetric:
        CopyAbsolute( hWnd, 800, 800, MM_LOMETRIC, ".1 mm" );
        break;
    case miTwips:
        CopyAbsolute( hWnd, 2880, 2880, MM_TWIPS, "TWIPS" );  /* 2" X 2" */
        break;
    case miText:
        CopyTextPicture( hWnd );
        break;
    case miFailure:
        /* A Debugging case, whatever has caused us headaches lately */
        CopyFailure( hWnd );
        break;
 }

 CloseClipboard();
}





CopyBitmap( hWnd)
HWND hWnd;
{
#define dxpBitmap   350
#define dypBitmap   200

 int fSet = FALSE;
 HANDLE hBitmap=NULL;
 HDC hDC=NULL;
 HDC hMDC=NULL;
 RECT rc;

 if ( ((hDC=GetDC( hWnd )) == NULL) ||
      ((hBitmap=CreateCompatibleBitmap( hDC, dxpBitmap, dypBitmap ))==NULL) ||
      ((hMDC=CreateCompatibleDC( hDC )) == NULL) ||
      !SelectObject( hMDC, hBitmap) ||
      !SelectObject( hMDC, GetStockObject( BLACK_PEN )))
        /* Couldn't set up bitmap & Memory DC */
    goto CleanUp;

 /* All is well, draw some stuff into the bitmap */

 fSet = TRUE;
 SetRect( (LPRECT) &rc, 0, 0, dxpBitmap, dypBitmap );
 FillRect( hMDC, (LPRECT)&rc, hbrGray );
#define dxpThird    (dxpBitmap/3)
#define dypThird    (dypBitmap/3)
 Ellipse( hMDC, 0, 0, dxpThird, dypThird  );
 Ellipse( hMDC, dxpBitmap - dxpThird, 0, dxpBitmap, dypThird);
 Ellipse( hMDC, 0, dypBitmap - dypThird, dxpThird, dypBitmap);
 Ellipse( hMDC, dxpBitmap - dxpThird, dypBitmap - dypThird, dxpBitmap, dypBitmap);
 MoveTo( hMDC, 0,0 );
 LineTo( hMDC, dxpBitmap, dypBitmap );
 MoveTo( hMDC, dxpBitmap, 0 );
 LineTo( hMDC, 0, dypBitmap );

CleanUp:
 if (hDC!=NULL)
    ReleaseDC( hWnd, hDC );
 if (hMDC!=NULL)
    DeleteDC( hMDC );
 if (fSet)
    SetClipboardData( CF_BITMAP, hBitmap );
 else if (hBitmap != NULL)
    DeleteObject( hBitmap );
}


CopyTextPicture( hWnd )
HWND hWnd;
{
#define dxpPicture      300
#define dypPicture      200

    /* These macros convert to a Upper-Right quadrant coordinate system
       with the origin at the Lower-Left of the picture */
#define XFromEXX( exx )     (exx)
#define YFromEXY( exy )     (-(exy)+dypPicture)

 HDC hDC=NULL;
 RECT rc;

 if ( ((hDC=CreateMetaFile( (LPSTR) NULL )) == NULL) )
    goto CleanUp;

 /* Created display context for metafile, draw something */

 SelectObject( hDC, GetStockObject( BLACK_PEN ));

#ifdef ENABLE       /* FAILS */
 SelectObject( hDC, GetStockObject( ANSI_FIXED_FONT ));
#endif
 SelectObject( hDC, GetStockObject( GRAY_BRUSH ));

 Ellipse( hDC, XFromEXX(0), YFromEXY(0),
               XFromEXX(dxpPicture), YFromEXY(dypPicture) );
 MoveTo( hDC, XFromEXX( 0 ), YFromEXY( dypPicture/2 ) );
 LineTo( hDC, XFromEXX( dxpPicture ), YFromEXY( dypPicture/2 ) );

#ifdef ENABLE
 SelectObject( hDC, GetStockObject( WHITE_BRUSH ));
 TextOut( hDC,
          XFromEXX(dxpPicture/2),
          YFromEXY(dypPicture/2),
          (LPSTR)szType, (int)lstrlen( (LPSTR)szType ) );
#endif

CleanUp:
 if (hDC!=NULL)
    {
    HANDLE hMF;

    if ((hMF = CloseMetaFile( hDC )) != NULL)
        {
        HANDLE hmfp;
        METAFILEPICT mfp;
        LPMETAFILEPICT lpmfp;

        if ( ((hmfp=GlobalAlloc( GMEM_MOVEABLE,
                                 (long) sizeof(METAFILEPICT) )) != NULL) &&
             ((lpmfp=(LPMETAFILEPICT)GlobalLock( hmfp )) != NULL))
            {
            lpmfp->mm = MM_TEXT;
            lpmfp->xExt = dxpPicture;
            lpmfp->yExt = dypPicture;
            lpmfp->hMF = hMF;
            GlobalUnlock( hmfp );
            SetClipboardData( CF_METAFILEPICT, hmfp );
            }
        else
            DeleteMetaFile( hMF );
        }
    }
#undef dypPicture
#undef dxpPicture
#undef XFromEXX
#undef YFromEXY
}




CopyAbsolute( hWnd, dxaPicture, dyaPicture, mm, szType )
HWND hWnd;
int dxaPicture;
int dyaPicture;
int mm;
char *szType;
{
    /* These macros convert to a Upper-Right quadrant coordinate system
       with the origin at the Lower-Left of the picture */
#define XFromEXX( exx )     (exx)
#define YFromEXY( exy )     ((exy)-dyaPicture)

 HDC hDC=NULL;
 RECT rc;

 if ( ((hDC=CreateMetaFile( (LPSTR) NULL )) == NULL) )
    goto CleanUp;

 /* Created display context for metafile, draw something */

 SelectObject( hDC, GetStockObject( BLACK_PEN ));

#ifdef ENABLE       /* FAILS */
 SelectObject( hDC, GetStockObject( ANSI_FIXED_FONT ));
#endif
 SelectObject( hDC, GetStockObject( GRAY_BRUSH ));

 Ellipse( hDC, XFromEXX(0), YFromEXY(0),
               XFromEXX(dxaPicture), YFromEXY(dyaPicture) );

#ifdef ENABLE
 SelectObject( hDC, GetStockObject( WHITE_BRUSH ));
 TextOut( hDC,
          XFromEXX(dxaPicture/2),
          YFromEXY(dyaPicture/2),
          (LPSTR)szType, (int)lstrlen( (LPSTR)szType ) );
#endif

CleanUp:
 if (hDC!=NULL)
    {
    HANDLE hMF;

    if ((hMF = CloseMetaFile( hDC )) != NULL)
        {
        HANDLE hmfp;
        METAFILEPICT mfp;
        LPMETAFILEPICT lpmfp;

        if ( ((hmfp=GlobalAlloc( GMEM_MOVEABLE,
                                 (long) sizeof(METAFILEPICT) )) != NULL) &&
             ((lpmfp=(LPMETAFILEPICT)GlobalLock( hmfp )) != NULL))
            {
            lpmfp->mm = mm;
            lpmfp->xExt = dxaPicture;
            lpmfp->yExt = dyaPicture;
            lpmfp->hMF = hMF;
            GlobalUnlock( hmfp );
            SetClipboardData( CF_METAFILEPICT, hmfp );
            }
        else
            DeleteMetaFile( hMF );
        }
    }
#undef XFromEXX
#undef YFromEXY
}



CopyIsotropic( hWnd )
HWND hWnd;
{
 HDC hDC=NULL;
 RECT rc;

 if ( ((hDC=CreateMetaFile( (LPSTR) NULL )) == NULL) )
    goto CleanUp;

 /* Created display context for metafile, draw something */

 SelectObject( hDC, GetStockObject( BLACK_PEN ));
 SetWindowExt( hDC, 1000, -1000 );
 SetWindowOrg( hDC, 0, 1000 );

 Ellipse( hDC, 0, 1000, 1000, 0 );       /* A CIRCLE */

CleanUp:
 if (hDC!=NULL)
    {
    HANDLE hMF;

    if ((hMF = CloseMetaFile( hDC )) != NULL)
        {
        HANDLE hmfp;
        METAFILEPICT mfp;
        LPMETAFILEPICT lpmfp;

        if ( ((hmfp=GlobalAlloc( GMEM_MOVEABLE,
                                 (long) sizeof(METAFILEPICT) )) != NULL) &&
             ((lpmfp=(LPMETAFILEPICT)GlobalLock( hmfp )) != NULL))
            {
            lpmfp->mm = MM_ISOTROPIC;
            lpmfp->xExt = -1;
            lpmfp->yExt = -1;
            lpmfp->hMF = hMF;
            GlobalUnlock( hmfp );
            SetClipboardData( CF_METAFILEPICT, hmfp );
            }
        else
            DeleteMetaFile( hMF );
        }
    }
}



CopyAnisotropic( hWnd )
HWND hWnd;
{
 HDC hDC=NULL;
 RECT rc;

 if ( ((hDC=CreateMetaFile( (LPSTR) NULL )) == NULL) )
    goto CleanUp;

 /* Created display context for metafile, draw something */

 SelectObject( hDC, GetStockObject( BLACK_PEN ));
 SetWindowExt( hDC, 1000, -1000 );
 SetWindowOrg( hDC, 0, 1000 );

 Ellipse( hDC, 0, 1000, 1000, 0 );       /* A CIRCLE */

CleanUp:
 if (hDC!=NULL)
    {
    HANDLE hMF;

    if ((hMF = CloseMetaFile( hDC )) != NULL)
        {
        HANDLE hmfp;
        METAFILEPICT mfp;
        LPMETAFILEPICT lpmfp;

        if ( ((hmfp=GlobalAlloc( GMEM_MOVEABLE,
                                 (long) sizeof(METAFILEPICT) )) != NULL) &&
             ((lpmfp=(LPMETAFILEPICT)GlobalLock( hmfp )) != NULL))
            {
            lpmfp->mm = MM_ANISOTROPIC;
            lpmfp->xExt = 0;
            lpmfp->yExt = 0;
            lpmfp->hMF = hMF;
            GlobalUnlock( hmfp );
            SetClipboardData( CF_METAFILEPICT, hmfp );
            }
        else
            DeleteMetaFile( hMF );
        }
    }
}

CopyPalette(hWnd)
HWND	hWnd;
{
   HPALETTE	hPalette;
   HANDLE	hLogPalette;
   LPLOGPALETTE  lpLogPalette;

   if(!(hLogPalette = GlobalAlloc(GMEM_ZEROINIT | GMEM_MOVEABLE, 
   			(DWORD)(sizeof(LOGPALETTE) + 10 * sizeof(PALETTEENTRY)))))
	goto Palette_Error;
   if(!(lpLogPalette = (LPLOGPALETTE)GlobalLock(hLogPalette)))
        goto Palette_Error;
   
   lpLogPalette->palVersion = 0x300;  /* Windows 3.00 */
   lpLogPalette->palNumEntries = 10;

   if(!(hPalette = CreatePalette(lpLogPalette)))
       goto  Palette_Error;

    SetClipboardData(CF_PALETTE, hPalette);

Palette_Error:
    if(lpLogPalette)
        GlobalUnlock(hLogPalette);
    if(hLogPalette)
	GlobalFree(hLogPalette);
}

CopyFailure( hWnd )
HWND hWnd;
{
#define dxaPicture  2880
#define dyaPicture  2880

    /* These macros convert to a Upper-Right quadrant coordinate system
       with the origin at the Lower-Left of the picture */
#define XFromEXX( exx )     (exx)
#define YFromEXY( exy )     ((exy)-dyaPicture)

 HDC hDC=NULL;
 RECT rc;

 if ( ((hDC=CreateMetaFile( (LPSTR) NULL )) == NULL) )
    goto CleanUp;

 /* Created display context for metafile, draw something */

 SelectObject( hDC, GetStockObject( ANSI_FIXED_FONT ));
#ifdef ENABLE
 SelectObject( hDC, GetStockObject( BLACK_PEN ));
 SelectObject( hDC, GetStockObject( GRAY_BRUSH ));
#endif

#ifdef ENABLE
 Ellipse( hDC, XFromEXX(0), YFromEXY(0),
               XFromEXX(dxaPicture), YFromEXY(dyaPicture) );
#endif

    {
#ifdef ENABLE
    SelectObject( hDC, GetStockObject( WHITE_BRUSH ));
#endif
    TextOut( hDC,
             XFromEXX(dxaPicture/2),
             YFromEXY(dyaPicture/2),
             (LPSTR)"TWIPS", 5 );
    }

CleanUp:
 if (hDC!=NULL)
    {
    HANDLE hMF;

    if ((hMF = CloseMetaFile( hDC )) != NULL)
        {
#ifdef ENABLE
        HANDLE hmfp;
        METAFILEPICT mfp;
        LPMETAFILEPICT lpmfp;

        if ( ((hmfp=GlobalAlloc( GMEM_MOVEABLE,
                                 (long) sizeof(METAFILEPICT) )) != NULL) &&
             ((lpmfp=(LPMETAFILEPICT)GlobalLock( hmfp )) != NULL))
            {
            lpmfp->mm = MM_TWIPS;
            lpmfp->xExt = dxaPicture;
            lpmfp->yExt = dyaPicture;
            lpmfp->hMF = hMF;
            GlobalUnlock( hmfp );
            SetClipboardData( CF_METAFILEPICT, hmfp );
            }
        else
            DeleteMetaFile( hMF );
#endif
        }
    }
#undef dyaPicture
#undef dxaPicture
}






CliptestCharInput(hWnd, ch, cRepeat)
HWND hWnd;
int ch;
int cRepeat;
{
    /* ignore cRepeat if you want to ignore auto-repeated keys */
    while (cRepeat-- != 0)
    {
    }
}

CliptestMouse(hWnd, message, wParam, lParam)
HWND       hWnd;
unsigned   message;
WORD       wParam;
POINT      lParam;
{
    if (message == WM_MOUSEMOVE)
        {
        }
    if (message == WM_LBUTTONDOWN)
        {
        }
    if (message == WM_LBUTTONUP)
        {
        }
}


CliptestVertScroll(hWnd, code, posNew)
HWND hWnd;
int code;
WORD posNew;
{
    switch (code)
    {
        case SB_LINEUP:
            break;
        case SB_LINEDOWN:
            break;
        case SB_PAGEUP:
            break;
        case SB_PAGEDOWN:
            break;
        case SB_THUMBPOSITION:
            /* position to posNew */
            break;
        case SB_THUMBTRACK:
            break;
    }
}

CliptestHorzScroll(hWnd, code, posNew)
HWND hWnd;
int code;
int posNew;
{
    switch (code)
    {
        case SB_LINEUP:     /* line left */
            break;
        case SB_LINEDOWN:   /* line right */
            break;
        case SB_PAGEUP:     /* page left */
            break;
        case SB_PAGEDOWN:   /* page right */
            break;
        case SB_THUMBPOSITION:
            /* position to posNew */
            break;
        case SB_THUMBTRACK:
            break;
    }
}

/* Procedure called every time a new instance of the application
** is created */

int PASCAL WinMain( hInstance, hPrevInstance, lpszCmdLine, cmdShow )
HANDLE hInstance, hPrevInstance;
LPSTR  lpszCmdLine;
int    cmdShow;
{
    MSG   msg;
    HWND  hWnd;
    char  szAppName[30];

    if (!hPrevInstance)
    {
        if (!CliptestInit( hInstance ))
            return FALSE;
    }
    else
        /* get data from previous instance */
    {
        /* Copy global instance variables from previous instance */
        GetInstanceData( hPrevInstance, (PSTR)&hbrWhite, sizeof( hbrWhite ) );
        GetInstanceData( hPrevInstance, (PSTR)&hbrBlack, sizeof( hbrBlack ) );
        GetInstanceData( hPrevInstance, (PSTR)&hbrGray,  sizeof( hbrGray ) );
    }

        /* Create a window instance of class "Cliptest" */
    LoadString( hInstance, 1, (LPSTR)szAppName, 30);
    hWnd = CreateWindow((LPSTR) "Cliptest", /* window class name */
                      (LPSTR)szAppName,  /* name appearing in window caption */
                      WS_TILEDWINDOW | WS_VSCROLL | WS_HSCROLL, /* Style */
                      0,            /*   x  */
                      0,            /*   y  */
                      0,            /*  cx  */
                      100,          /*  cy  */
                      (HWND)NULL,   /*  parent window */
                      (HMENU)NULL,  /*  menu to be used, or child window id */
                      (HANDLE)hInstance, /*  handle to window instance */
                      (LPSTR)NULL        /*  params to pass on      */
                      );

        /* Make window visible */
    ShowWindow(hWnd, cmdShow);
    UpdateWindow(hWnd);

        /* Quit message will terminate application */
    while (GetMessage((LPMSG)&msg, NULL, 0, 0))
        {
        TranslateMessage((LPMSG)&msg);
        DispatchMessage((LPMSG)&msg);
        }
    exit(0);
}

/* Procedure called when the application is loaded */
int CliptestInit( hInstance )
HANDLE hInstance;
{
    PWNDCLASS   pCliptestClass;

    /* set up some default brushes */
    hbrWhite = GetStockObject( WHITE_BRUSH );
    hbrBlack = GetStockObject( BLACK_BRUSH );
    hbrGray  = GetStockObject( GRAY_BRUSH );

    /* Allocate class structure in local heap */
    pCliptestClass = (PWNDCLASS)LocalAlloc( LPTR, sizeof(WNDCLASS) );

    /* get necessary resources */
    pCliptestClass->hCursor  = LoadCursor( NULL, IDC_ARROW );
    pCliptestClass->hIcon    = LoadIcon( hInstance, (LPSTR)"Cliptest" );
    pCliptestClass->lpszMenuName = (LPSTR)"Cliptest" ;

    pCliptestClass->lpszClassName = (LPSTR)"Cliptest";
    pCliptestClass->hbrBackground = hbrWhite;
    pCliptestClass->hInstance     = hInstance;

    pCliptestClass->style = CS_VREDRAW | CS_HREDRAW;

    /* Register our Window Proc */
    pCliptestClass->lpfnWndProc = CliptestWndProc;

    /* register this new class with WINDOWS */
    if (!RegisterClass( (LPWNDCLASS)pCliptestClass ) )
        return FALSE;   /* Initialization failed */

    LocalFree( (HANDLE)pCliptestClass );

    return TRUE;    /* Initialization succeeded */
}

/* Procedures which make up the window class. */
long FAR PASCAL CliptestWndProc(hWnd, message, wParam, lParam)
HWND       hWnd;
unsigned   message;
WORD       wParam;
LONG       lParam;
{
    PAINTSTRUCT  ps;

    switch (message)
    {
        case WM_CREATE:
            /* Window's being created; lParam contains lpParam field
            ** passed to CreateWindow */
            CliptestCreate(hWnd,lParam);
            break;

        case WM_DESTROY:
            /* Window's being destroyed. */
            PostQuitMessage(0);     /* Cause application to be terminated */
            break;

        case WM_SIZE:
            /* Window's size is changing.  lParam contains the width
            ** and height, in the low and high words, respectively.
            ** wParam contains SIZENORMAL for "normal" size changes,
            ** SIZEICONIC when the window is being made iconic, and
            ** SIZEFULLSCREEN when the window is being made full screen. */
            CliptestSize(hWnd, MAKEPOINT(lParam).x, MAKEPOINT(lParam).y,
                             wParam);
            break;

        case WM_PAINT:
            /* Time for the window to draw itself. */
            BeginPaint(hWnd, (LPPAINTSTRUCT)&ps);
            CliptestPaint(hWnd,  ps.hdc, ps.fErase);
            EndPaint(hWnd, (LPPAINTSTRUCT)&ps);
            break;

        case WM_SETFOCUS:
            /* The window is getting the focus.  wParam contains the window
            ** handle of the window that previously had the focus. */
            CliptestGetFocus(hWnd, (HWND)wParam);
            break;

        case WM_KILLFOCUS:
            /* The window is losing the focus.  wParam contains the window
            ** handle of the window about to get the focus, or NULL. */
            CliptestLoseFocus(hWnd, (HWND)wParam);
            break;

        case WM_COMMAND:
            /* A menu item has been selected, or a control is notifying
            ** its parent.  wParam is the menu item value (for menus),
            ** or control ID (for controls).  For controls, the low word
            ** of lParam has the window handle of the control, and the hi
            ** word has the notification code.  For menus, lParam contains
            ** 0L. */
            CliptestCommand(hWnd, wParam, (HWND)LOWORD(lParam),
                            HIWORD(lParam));
            break;

            /* Data interchange request. */
        case WM_RENDERFORMAT:
        case WM_RENDERALLFORMATS:
        case WM_DESTROYCLIPBOARD:
        case WM_DRAWCLIPBOARD:
            break;

        /* For each of following mouse window messages, wParam contains
        ** bits indicating whether or not various virtual keys are down,
        ** and lParam is a POINT containing the mouse coordinates.   The
        ** keydown bits of wParam are:  MK_LBUTTON (set if Left Button is
        ** down); MK_RBUTTON (set if Right Button is down); MK_SHIFT (set
        ** if Shift Key is down); MK_ALTERNATE (set if Alt Key is down);
        ** and MK_CONTROL (set if Control Key is down). */

        case WM_MOUSEMOVE:
            CliptestMouse(hWnd, message, wParam, MAKEPOINT(lParam));
            break;
        case WM_LBUTTONDOWN:
            CliptestMouse(hWnd, message, wParam, MAKEPOINT(lParam));
        case WM_RBUTTONDOWN:
        case WM_LBUTTONUP:
            CliptestMouse(hWnd, message, wParam, MAKEPOINT(lParam));
        case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDBLCLK:
            break;

        case WM_CHAR:
            /* Character input.  wParam contains the character code, and
            ** the low word of lParam contains the auto-repeat count. */
            CliptestCharInput(hWnd, wParam, LOWORD(lParam));
            break;

        case WM_TIMER:
            /* Timer message.  wParam contains the timer ID value */
            CliptestTimer(hWnd, wParam);
            break;

        case WM_VSCROLL:
            /* Vertical scroll bar input.  wParam contains the
            ** scroll code.  For the thumb movement codes, the low
            ** word of lParam contain the new scroll position.
            ** Possible values for wParam are: SB_LINEUP, SB_LINEDOWN,
            ** SB_PAGEUP, SB_PAGEDOWN, SB_THUMBPOSITION, SB_THUMBTRACK */
            CliptestVertScroll(hWnd, wParam, LOWORD(lParam));
            break;

        case WM_HSCROLL:
            /* Horizontal scroll bar input.  Parameters same as for
            ** WM_HSCROLL.  UP and DOWN should be interpreted as LEFT
            ** and RIGHT, respectively. */
            CliptestHorzScroll(hWnd, wParam, (int)lParam);
            break;

        default:

            /* Everything else comes here.  This call MUST exist
            ** in your window proc.  */

            return(DefWindowProc(hWnd, message, wParam, lParam));
            break;
    }

    /* A window proc should always return something */
    return(0L);
}


