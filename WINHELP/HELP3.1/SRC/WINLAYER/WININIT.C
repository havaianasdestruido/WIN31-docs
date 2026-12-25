/*****************************************************************************
*                                                                            *
*  HINIT.C                                                                   *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1988.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Program Description: Main windows entry point                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Revision History:                                                         *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Known Bugs: None                                                          *
*                                                                            *
*                                                                            *
*                                                                            *
*****************************************************************************/

#define publicsw
#define H_NAV
#define H_ASSERT
#define H_MEM
#define H_STR
#define H_BMK
#define H_FNT
#define H_TEXTOUT
#define H_MISCLYR
#define H_CURSOR
#define H_BITMAP
#define H_DLL
#define H_BACK
#define H_HISTORY

#include "hvar.h"
#include "config.h"
#include "vlb.h"
#include "menutabl.h"
#include "sid.h"
#include "hwproc.h"
#include "hmessage.h"
#include "hinit.h"


/*****************************************************************************
*                                                                            *
*                               Variables                                    *
*                                                                            *
*****************************************************************************/

/*------- Variables Used Globally in this Module -----------------------*/

PRIVATE PCHZ  pchHelp = "MS_WINHELP";   /* help's class...                  */
PRIVATE PCHZ  pchNote = "MS_WINNOTE";   /* note window class...             */
PRIVATE PCHZ  pchTopic= "MS_WINTOPIC";  /* topic window class               */
PRIVATE PCHZ  pchIcon = "MS_WINICON" ;  /* icon window                      */

/* following two should be present in hinit.c */
#define MAX_CAPTION 40
char pchCaption[MAX_CAPTION];

PRIVATE HCUR  hcurArrow;                /* default cursor                   */


/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

PRIVATE BOOL near CreateHelpWindows(HINS);
PRIVATE BOOL near RegHelpWinClasses(HINS);
BOOL FAR PASCAL VLBInit( HINSTANCE, HINSTANCE )



/*-----------------------------------------------------------------------------
*   RegHelpWinClasses(HINS)
*
*   Description:
*       This function registers Help's main window and note window and
*       topic window classes.
*
*   Arguments:
*            1. hIns  - current instance handle
*
*   Returns;
*           TRUE, if successful
*           else FALSE
*-----------------------------------------------------------------------------*/
PRIVATE int near RegHelpWinClasses(hIns)
HINS    hIns;
  {
  CLS  cls;
  register PCLS pcls;                   /* pointer to window class          */

  pcls = (PCLS)&cls;

  pcls->hCursor  = hcurArrow;           /* main help window                 */
  pcls -> hIcon = LoadIcon( hIns, MAKEINTRESOURCE( HELPICON ));

  pcls->lpszMenuName  = MAKEINTRESOURCE(MS_WINHELP);
  pcls->lpszClassName = (QCHZ)pchHelp;
  pcls->hbrBackground = COLOR_WINDOW + 1;
  pcls->hInstance     = hIns;
  pcls->style         = CS_VREDRAW | CS_HREDRAW;
  pcls->cbClsExtra    = 0;
  pcls->cbWndExtra    = 0;
  pcls->lpfnWndProc   = HelpWndProc;

  if (!RegisterClass( (QCLS) pcls ) )   /* register new class with WINDOWS  */
    return fFalse;

  pcls->hCursor       = (HCUR)hcurArrow; /* topic window                    */
  pcls->hIcon         = NULL;
  pcls->lpszMenuName  = (QCHZ)NULL;
  pcls->lpszClassName = (QCHZ)pchTopic;
  pcls->hbrBackground = COLOR_WINDOW + 1;
  pcls->hInstance     = hIns;
  pcls->style         =  CS_VREDRAW | CS_HREDRAW;
  pcls->cbClsExtra    = 0;
  pcls->cbWndExtra    = 0;
  pcls->lpfnWndProc   = TopicWndProc;

  if (!RegisterClass( (QCLS) pcls ) )   /* register topic  WINDOWS          */
    return (fFalse);

  pcls->hCursor       = (HCUR)hcurArrow;/* note window                      */
  pcls->hIcon         = NULL;
  pcls->lpszMenuName  = (QCHZ)NULL;
  pcls->lpszClassName = (QCHZ)pchNote;
  pcls->hbrBackground = COLOR_WINDOW + 1;
  pcls->hInstance     = hIns;
  pcls->style         = CS_SAVEBITS;
  pcls->cbClsExtra    = 0;
  pcls->cbWndExtra    = 0;
  pcls->lpfnWndProc   = NoteWndProc;

  if (!RegisterClass( (QCLS) pcls ) )   /* register note  WINDOWS           */
    return (fFalse);

  /* Path window */
  pcls->hCursor  = (HCUR)hcurArrow;
  pcls->hIcon    = NULL;
  pcls->lpszMenuName = (QCHZ)NULL;
  pcls->lpszClassName = (QCHZ)pchPath;
  pcls -> hbrBackground = COLOR_WINDOW + 1;
  pcls->hInstance     = hIns;
  pcls->style = CS_HREDRAW|CS_VREDRAW;
  pcls -> cbClsExtra = 0;
  pcls -> cbWndExtra = 0;
  pcls->lpfnWndProc = PathWndProc;

  /* register Path WINDOW */
  if (!RegisterClass( (QCLS) pcls ) )
    return (fFalse);   /* Initialization failed */

  pcls->hCursor       = (HCUR)hcurArrow;/* icon window                      */
  pcls->hIcon         = NULL;
  pcls->lpszMenuName  = (QCHZ)NULL;
  pcls->lpszClassName = (QCHZ)pchIcon;
  pcls->hbrBackground = GetStockObject( GRAY_BRUSH );
  pcls->hInstance     = hIns;
  pcls->style         = CS_VREDRAW | CS_HREDRAW;
  pcls->cbClsExtra    = 0;
  pcls -> cbWndExtra  = WE_ICON;
  pcls->lpfnWndProc   = IconWndProc;
                                        /* register icon  WINDOWS           */
  if (!RegisterClass( (QCLS) pcls ) )
    return (fFalse);   /* Initialization failed */

  return ( fTrue );
  }

/*-----------------------------------------------------------------------------
*   VLBInit( HINS, HINS )
*
*   Description:
*       This function registers the virtual listbox window class.
*
*   Arguments:
*            1. hPrev - Previous instance handle
*            2. hIns  - current instance handle
*
*   Returns;
*           TRUE, if successful
*           else FALSE
*-----------------------------------------------------------------------------*/
BOOL FAR PASCAL VLBInit( HINSTANCE hPrev, HINSTANCE hInst )
  {

  WNDCLASS  wcls;

  if( !hPrev )
    {
    wcls.hCursor        = LoadCursor(NULL,IDC_ARROW);
    wcls.hIcon          = NULL;
    wcls.lpszMenuName   = NULL;
    wcls.lpszClassName  = (LPSTR)szVLB;
    wcls.hbrBackground  = (HBRUSH)COLOR_WINDOW+1;
    wcls.hInstance      = hInst;
    wcls.style          = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wcls.lpfnWndProc    = VLBWndProc;
    wcls.cbClsExtra     = 0;
    wcls.cbWndExtra     = wVLBInfoSize;

    if (!RegisterClass(&wcls)) return FALSE;
    }

  return TRUE;

  }

/*-----------------------------------------------------------------------------
*   CreateHelpWindows(HINS)
*
*   Description:
*       This function creates all the windows used in help.
* a. Help Window
* b. Topic WIndow
* c. Note Window
*
*   Arguments:
*      1. hIns  - current instance handle
*
*   Returns;
*     TRUE, if successful
*           else FALSE
*-----------------------------------------------------------------------------*/
PRIVATE BOOL near CreateHelpWindows(hIns)
HINS hIns;
  {
  hwndHelp = CreateWindow((QCHZ)pchHelp,    /* class                        */
                    (QCHZ)pchCaption,       /* caption                      */
                    (DWORD)grfStyleHelp,
                    rctHelp.top,             /*  x - preferred col #         */
                    rctHelp.left,            /*  y - preferred row #         */
                                            /* cx - preferred width         */
                    rctHelp.right-rctHelp.left,
                    rctHelp.bottom-rctHelp.top,
                    (HWND)NULL,            /* no parent                     */
                    (HMNU)NULL,            /* use class menu                */
                    hIns,                  /* handle to window instance     */
                    (QCHZ) NULL            /* no params to pass on          */
                    );
  if ( hwndHelp == NULL )
    return( fFalse );
                                            /*  Create topic window         */
  hwndTopic = CreateWindow((QCHZ)pchTopic,
                    (QCHZ)NULL,
                    (DWORD)grfStyleTopic,
                    0,
                    0,
                    0,
                    0,
                    hwndHelp,               /* parent                       */
                    (HMNU)NULL,
                    hIns,
                    (QCHZ) NULL
                    );
  if ( hwndTopic == NULL )
    return( fFalse );

                                            /*  Create note window          */
  hwndNote = CreateWindow((QCHZ)pchNote,
                    (QCHZ)NULL,
                    (DWORD)grfStyleNote,
                    10,
                    10,
                    120,
                    120,
                    hwndHelp,               /* parent                       */
                    (HMNU)NULL,
                    hIns,
                    (QCHZ) NULL
                    );
  if ( hwndNote == NULL )
    return( fFalse );

  hwndIcon = CreateWindow((QCHZ)pchIcon,
                    (QCHZ)NULL,
                    (DWORD)grfStyleIcon,
                    0,
                    0,
                    0,
                    0,
                    hwndHelp,             /* parent                       */
                    (HMNU)NULL,
                    hIns,
                    (QCHZ) NULL
                    );
  if ( hwndIcon == NULL )
    return( fFalse );

  /*  Create title window  */
  hwndTitle = CreateWindow( (QCHZ)"static",        /* window class        */
                            (QCHZ)NULL,            /* window caption      */
                            (DWORD)grfStyleTitle,  /* window style        */
                            0,                     /* initial x position  */
                            0,                     /* initial y position  */
                            0,                     /* initial x size      */
                            0,                     /* initial y size      */
                            hwndHelp,              /* parent wind handle  */
                            (HMNU)NULL,            /* window menu handle  */
                            hIns,                  /* instance handle     */
                            (QCHZ)NULL );          /* create parameters   */

  if ( hwndTitle == NULL )
    return( fFalse );

  /*  Create Path parent window */

  /*************************************************************************\
  *
  *   This is a trick to allow the path window to
  *   1. Be either in front of or behind the main help window
  *   2. Not appear in the Windows task list
  *
  *   In order to accomplish this, we make it owned by this non-visible
  *   window (hwndPathOwner).  It is class "static" because it doesn't
  *   matter what class it is.
  *
  \*************************************************************************/

  hwndPathOwner = CreateWindow( "static",     /* random handy window class */
                                "",
                                WS_POPUP,     /* window style (not visible) */
                                0,0,0,0,
                                NULL,         /* no parent window handle   */
                                (HMNU)NULL,
                                hIns,
                                (LPSTR)NULL );

  AssertF( IsWindow( hwndPathOwner ) );

  return( fTrue );
}
