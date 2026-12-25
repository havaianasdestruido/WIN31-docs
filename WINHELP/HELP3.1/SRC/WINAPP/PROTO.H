/****************************************************************************
*                                                                            *
*  HDEF.H                                                                    *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Program Description: Exports "general" prototypes for the applet          *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:
*
*  07/10/90  RobertBu  TitleWndProc() was added
*  07/11/90  w-bethf   Added prototype for GetCopyright
*  07/14/90  RobertBu  Added prototypes for CopySpecialDlg(), MoveControlHwnd()
*                      FReadWinPos(), FWriteWinPos() and WriteWinPosHwnd().
*  07/16/90  RobertBu  Changed prototypes for window position writing
*                      functions due to the addition of the fMax flag
*  07/19/90  w-BethF   DoConfig() removed; no longer used.
*  07/19/90  RobertBu  Added prototype for CreateBrowseButtons()
*  07/20/90  w-BethF   GetCopyright() takes SZ instead of LPSTR.
*  07/22/90  RobertBu  Added parameters to ShowNote() and ExecKey;
*                      changed parameter for GetCopyright() to QCH (note:
*                      should be SZ, but SZ is not typedefed in the
*                      right place).
*  09/24/90  Maha      Added prototype CloseAndCleanUpBMFS() call.
*  10/01/90  Maha      Added prototype ResetIcon()
*  10/15/90  LeoN      Added HdeGetEnvHwnd
*  90/10/26  kevynct   Changed TitleWndProc to NSRWndProc
*  10/29/90  RobertBu  Added prototype for LGetInfo
*  10/30/90  RobertBu  Added prototype for CreateCoreButtons()
*  11/02/90  RobertBu  Added prototypes for HpalGet() and BrodcastChildren()
*  11/06/90  RobertBu  Removed the prototype for SGLTest()
*
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/
#define PUBLIC extern

PUBLIC DLGRET   BookMarkDlg   ( HWND, unsigned, WORD, LONG );
PUBLIC DLGRET   DefineDlg     ( HWND, unsigned, WORD, LONG );
PUBLIC DLGRET   SearchDlg     ( HWND, unsigned, WORD, LONG );
PUBLIC DLGRET   AnnotateDlg   ( HWND, unsigned, WORD, LONG );
PUBLIC DLGRET   AboutDlg      ( HWND, unsigned, WORD, LONG );
PUBLIC DLGRET   FileDlg       ( HWND, unsigned, WORD, LONG );
PUBLIC DLGRET   FSDriverDlg   ( HWND, unsigned, WORD, LONG );
PUBLIC DLGRET   AnnoDriverDlg ( HWND, unsigned, WORD, LONG );
PUBLIC DLGRET   GotoDlg       ( HWND, unsigned, WORD, LONG );
PUBLIC DLGRET   CopySpecialDlg( HWND, unsigned, WORD, LONG );

PUBLIC WNDPROC HelpWndProc    ( HWND, unsigned, WORD, LONG );
PUBLIC WNDPROC NoteWndProc    ( HWND, unsigned, WORD, LONG );
/* This is for Help 4.0, but is left in for winhelp.def compatability */
PUBLIC WNDPROC PathWndProc    ( HWND, unsigned, WORD, LONG );
PUBLIC WNDPROC TopicWndProc   ( HWND, unsigned, WORD, LONG );
PUBLIC WNDPROC IconWndProc    ( HWND, unsigned, WORD, LONG );
PUBLIC WNDPROC NSRWndProc     ( HWND, unsigned, WORD, LONG );
PUBLIC WNDPROC ShadowWndProc  ( HWND, unsigned, WORD, LONG );

PUBLIC VOID FAR TrackShadowHwnd           ( HWND );
PUBLIC VOID FAR QuitHelp                  ( VOID );
PUBLIC VOID FAR DestroyHelp               ( VOID );
PUBLIC VOID FAR TestFont                  ( HDS  );
PUBLIC int  FAR PASCAL CallDialog         ( HINS, int, HWND, QPRC );
PUBLIC HDS  FAR PASCAL GetAndSetHDS       ( HWND, HDE );
PUBLIC void FAR PASCAL RelHDS             ( HWND, HDE, HDS );
PUBLIC void FAR PASCAL ClearBMMenu        ( HMENU );
PUBLIC BOOL FAR PASCAL UpdBMMenu          ( HDE, HMENU );
PUBLIC void FAR PASCAL CloseAndCleanUpBMFS( VOID );
PUBLIC BOOL FAR PASCAL FEnlistEnv         ( HWND, HDE );
PUBLIC HDE  FAR PASCAL HdeDefectEnv       ( HWND );
PUBLIC BOOL FAR PASCAL FSetEnv            ( HWND );
PUBLIC HDE  FAR PASCAL HdeGetEnv          ( VOID );
PUBLIC HDE  FAR PASCAL HdeGetEnvHwnd      ( HWND );
PUBLIC HWND FAR PASCAL HwndGetEnv         ( VOID );
PUBLIC HDE  FAR PASCAL HdeRemoveEnv       ( VOID );
PUBLIC VOID FAR PASCAL CBTNewWindows      ( VOID );
PUBLIC VOID FAR PASCAL GetCopyright       ( QCH );
PUBLIC BOOL FAR PASCAL FReadWinPos        ( int *, int *, int *, int *, int *, char );
PUBLIC VOID FAR PASCAL WriteWinPos        ( int ,int, int, int, int, char );
PUBLIC VOID FAR PASCAL WriteWinPosHwnd    ( HWND, int, char );
PUBLIC BOOL FAR PASCAL FDestroyDialogsHwnd( HWND, BOOL );
PUBLIC VOID FAR PASCAL MoveControlHwnd    ( HWND, WORD, int, int, int, int );
PUBLIC VOID FAR PASCAL RegisterDialog     ( HWND, WORD, BOOL );
PUBLIC VOID FAR CreateBrowseButtons       ( HWND );
PUBLIC VOID FAR CreateCoreButtons         ( HWND );
PUBLIC BOOL FAR PASCAL FExecKey           ( HWND, WORD, BOOL, WORD );
PUBLIC VOID FAR PASCAL ShowNote           ( FM, HDE, LONG, BOOL );
PUBLIC VOID FAR PASCAL ResetIcon          ( VOID );
PUBLIC LONG FAR PASCAL LGetInfo           ( WORD, HWND );
PUBLIC HPAL FAR PASCAL HpalGet            ( VOID );
PUBLIC VOID FAR PASCAL BrodcastChildren   ( HWND, WORD, WORD, LONG );
