'----------------------------------------------------------------------------
'
'  WATT.inc -- API Declarations for WATTDrvr
'
'  To include the various portions of this file, any combination of the
'  following $DEFINE's must be used in your script prior to $INCLUDEing
'  Watt.INC:
'
'     WATT:  includes all of WATT.INC
'
'         WATTSCR:  includes all of WATTSCR, Declares& Error codes
'             WATTSCR_DECL: includes all SCR Declares
'             WATTSCR_ERRS: includes all SCR Error codes
'
'         WATTDLGS: includes all of WATTDLGS, Declares& Error codes
'             WATTDLGS_DECL: includes all DLGS Declares
'             WATTDLGS_ERRS: includes all DLGS Error codes
'
'         WATTEVNT: includes all of WATTEVNT, Declares, Mouse event,& Error codes
'             WATTEVNT_DECL:  includes all EVNT Declares
'             WATTEVNT_MOUSE: includes all EVNT Mouse event codes
'             WATTEVNT_ERRS:  includes all EVNT Error codes
'
'         WATTCTRL: includes all of WATTCTRL
'             W_WINDOW
'             W_MENU
'             W_CONTROL: includes all of the control declares & routines
'                 W_BUTTON
'                 W_CHECK
'                 W_OPTION
'                 W_EDIT
'                 W_LIST
'                 W_COMBO
'
'
'  NOTE: Including WATT.INC without out using any of the above $DEFINE's will
'        include only WATTDRVR.EXE trappable and untrappable error codes,
'        and declares for CRLF, TRUE (-1), FALSE(0), Key values for
'        PlayKeys()), and a few routines from WATTCtrl.  Along with "Key"
'        and "Wait", two layered routines for PlayKeys() and SleepDelay().
'
'----------------------------------------------------------------------------
'
'              Copyright (C) 1991 Microsoft Corporation
'
'  You have a royalty-free right to use, modify, reproduce and distribute
'  this file (and/or any modified version) in any way you find useful,
'  provided that you agree that Microsoft has no warranty, obligation or
'  liability for its contents.  Refer to the Microsoft Windows Programmer's
'  Reference for further information.
'
'  This file is not garanteed by Microsoft to be error free.  Every effort
'  has been made to ensure proper data-types and declarations etc., but no
'  testing has been performed using this include file.  Additionally, some
'  API's, though listed, may not be compatible with the WATTDrvr language.
'
'----------------------------------------------------------------------------

'----------------------------------------------------------------------------
' Copyright Microsoft Corporation 1990-1991
'----------------------------------------------------------------------------
'$DEFINE WATT_INCLUDED


'----------------------------------------------------------------------------
' Generic Global Variables
'----------------------------------------------------------------------------
Global CRLF As String
CRLF = Chr$(13) + Chr$(10)
Const TRUE  = -1
Const FALSE = 0


'----------------------------------------------------------------------------
' Unrecoverable WATTDRVR error codes
'----------------------------------------------------------------------------
Const ERR_STACK_OVERFLOW         = 0
Const ERR_STACK_UNDERFLOW        = 1
Const ERR_OUT_OF_STRING_SPACE    = 2
Const ERR_CANT_LOAD_WATTVIEW_DLL = 3
Const ERR_OUT_OF_MEMORY          = 4


'----------------------------------------------------------------------------
' Recoverable WATTDRVR error codes
'----------------------------------------------------------------------------
Const ERR_GOSUB_STACK_OVERFLOW   = 5
Const ERR_RETURN_WITHOUT_GOSUB   = 6
Const ERR_BAD_FILE_NUMBER        = 7
Const ERR_FILE_IO                = 8
Const ERR_RUN_CMD_TOO_LONG       = 9
Const ERR_SHELL_CMD_TOO_LONG     = 10
Const ERR_SETFILE                = 11
Const ERR_FILE_NUMBER_IN_USE     = 12
Const ERR_CANT_OPEN_FILE         = 13
Const ERR_ILLEGAL_FUNCTION_CALL  = 14
Const ERR_INVALID_PATH           = 15
Const ERR_INVALID_DRIVE          = 16
Const ERR_NO_CURRENT_WORKING_DIR = 17
Const ERR_BAD_RUN_CMD            = 18
Const ERR_DIVISION_BY_ZERO       = 19
Const ERR_CANT_LOAD_DLL          = 20
Const ERR_PROC_NOT_FOUND_IN_DLL  = 21
Const ERR_CANNOT_RESUME          = 22
Const ERR_MEM_ALLOC              = 23
Const ERR_INVALID_POINTER        = 24
Const ERR_INVALID_ALLOC_SIZE     = 25
Const ERR_NULL_PIONTER_REF       = 26
Const ERR_SUBSCRIPT_RANGE        = 27


'-----------------------------------------------------------------------------
' Key contants used with WKey, PlayKeys, & PlayKeyshWnd
'-----------------------------------------------------------------------------
Const K_ENTER  = "{ENTER}"
Const K_ESC    = "{ESC}"
Const K_UP     = "{UP}"
Const K_DOWN   = "{DOWN}"
Const K_LEFT   = "{LEFT}"
Const K_RIGHT  = "{RIGHT}"
Const K_END    = "{END}"
Const K_PGUP   = "{PAGE UP}"
Const K_PGDN   = "{PAGE DOWN}"
Const K_INSERT = "{INSERT}"
Const K_DELETE = "{DELETE}"
Const K_HOME   = "{HOME}"
Const K_TAB    = "{TAB}"
Const K_BS     = "{BS}"
Const K_F1     = "{F1}"
Const K_F2     = "{F2}"
Const K_F3     = "{F3}"
Const K_F4     = "{F4}"
Const K_F5     = "{F5}"
Const K_F6     = "{F6}"
Const K_F7     = "{F7}"
Const K_F8     = "{F8}"
Const K_F9     = "{F9}"
Const K_F10    = "{F10}"
Const K_F11    = "{F11}"
Const K_F12    = "{F12}"
Const K_F13    = "{F13}"
Const K_F14    = "{F14}"
Const K_F15    = "{F15}"
Const K_F16    = "{F16}"
Const K_SHIFT  = "+"
Const K_CTRL   = "^"
Const K_ALT    = "%"


'-----------------------------------------------------------------------------
' Routines from WATTCTRL.DLL that are always included.
'-----------------------------------------------------------------------------
Declare Function WGetActWnd Lib "WATTCtrl.dll" (hWnd%)     As Integer
Declare Function WFndWnd    Lib "WATTCtrl.dll" (lpszName$, wFlags%) As Integer
Declare Function WFndWndC   Lib "WATTCtrl.dll" (lpszName$, lpszClass$, wFlags%) As Integer

Const FW_DEFAULT = &h0000
Const FW_ACTIVE  = &h0008
Const FW_ALL     = &h0000
Const FW_CASE    = &h0004
Const FW_NOCASE  = &h0000
Const FW_PART    = &h0002
Const FW_FULL    = &h0000
Const FW_FOCUS   = &h0001
Const FW_NOFOCUS = &h0000

Declare Function WError     Lib "WATTCtrl.dll" () As Integer
Declare Sub      WErrorSet  Lib "WATTCtrl.dll" (sErrorNum%)
Declare Sub      WErrorText Lib "WATTCtrl.dll" (lpszBuffer$)
Declare Function  ErrorText                    () As String

Const MAX_ERROR_LENGTH = 255

'---------------------------------------------------------------------
' ErrorText: Layered routine for WErrorText() of WATTCtrl.DLL.
'            Simulates a DLL String Function.
'---------------------------------------------------------------------
Function ErrorText() As String
Dim lpszBuffer As String
    lpszBuffer = String$(MAX_ERROR_LENGTH, " ")
    WErrorText lpszBuffer
    ErrorText = lpszBuffer
End Function

'---------------------------------------------------------------------
' Routines from WATTEvnt always needed, so the Layered routines
' "Key" and "Wait" can always be available.  The Declares for these
' WATTEvnt routines are commented out below in the WATTEvnt section.
'---------------------------------------------------------------------
Declare Function PlayKeys   Lib "WATTEvnt.DLL" (lpszPlayString$, cchString%, Flag%) As Integer
Declare Function SleepDelay Lib "WATTEvnt.DLL" (NumSeconds%) As Integer

'---------------------------------------------------------------------
' Key: Layered routine for PlayKeys() of WATTEvnt
'---------------------------------------------------------------------
Declare Sub Key(stKeys$)
Sub Key(stKeys$)
    r = PlayKeys(stKeys, Len(stKeys), FALSE)
End Sub

'---------------------------------------------------------------------
' Wait: Layered routine for SleepDelay() of WATTEvnt
'---------------------------------------------------------------------
Declare Sub Wait(sSeconds%)
Sub Wait(sSeconds%)
    r = SleepDelay(sSeconds)
End Sub


'*****************************************************************************
'*      DEFINES that control the inclusion of the remainder of WATT.INC
'*****************************************************************************
'$IFDEF WATT
    '$DEFINE WATTSCR
    '$DEFINE WATTDLGS
    '$DEFINE WATTEVNT
    '$DEFINE WATTCTRL
'$ENDIF

'$IFDEF WATTSCR
    '$DEFINE WATTSCR_DECL
    '$DEFINE WATTSCR_ERRS
'$ENDIF

'$IFDEF WATTDLGS
    '$DEFINE WATTDLGS_DECL
    '$DEFINE WATTDLGS_ERRS
'$ENDIF

'$IFDEF WATTEVNT
    '$DEFINE WATTEVNT_DECL
    '$DEFINE WATTEVNT_ERRS
    '$DEFINE WATTEVNT_MOUSE
'$ENDIF

'$IFDEF WATTCTRL
    '$DEFINE W_WINDOW
    '$DEFINE W_MENU
    '$DEFINE W_CONTROL
'$ENDIF

'$IFDEF W_CONTROL
    '$DEFINE W_BUTTON
    '$DEFINE W_CHECK
    '$DEFINE W_OPTION
    '$DEFINE W_EDIT
    '$DEFINE W_LIST
    '$DEFINE W_COMBO
'$ENDIF


'*****************************************************************************
'*                                                                           *
'* THE REST OF WATT.INC IS CONTROL BY VARIOUS $DEFINES AND WILL ONLY BE      *
'* INCLUDE BASED ON THE ABOVE $DEFINES.                                      *
'*                                                                           *
'*****************************************************************************


'$IFDEF WATTEVNT_DECL


'-----------------------------------------------------------------------------
' WATTEvnt.DLL:
'   Type, Const, and Function declarations for use with WATTEvnt
'-----------------------------------------------------------------------------
'*** Timer Structure
'
Type TimerEventStr
    delay        As Integer
    Event        As Integer
    lpszFileName As String * 13
    x1           As Integer
    y1           As Integer
    x2           As Integer
    y2           As Integer
    scrnumber    As Integer
    action       As Integer
    hide         As Integer
    EvhWnd       As Integer
    CompareType  As Integer
    sendesc      As Integer
End Type

' WATTEvnt.DLL Functions
'
' NOTE: TimerEvent: Use the PTR Function to get the address of a TimerEventStr.
'
Declare Function AppendKeys         Lib "WATTEvnt.DLL" (lpszPlayString$, cchString%, Flag%) As Integer
Declare Function GetEventError      Lib "WATTEvnt.DLL" () As Integer
Declare Function GetWattTimerData   Lib "WATTEvnt.DLL" (lpTimeStr As TimerEventStr) As Integer
Declare Function MouseEvent         Lib "WATTEvnt.DLL" (MouseE%, x%, y%, Flag%) As Integer
'**** PlayKeys() and SleepDelay() are always included ***
'* Declare Function PlayKeys           Lib "WATTEvnt.DLL" (lpszPlayString$, cchString%, Flag%) As Integer
'* Declare Function SleepDelay         Lib "WATTEvnt.DLL" (NumSeconds%) As Integer
Declare Function PlayKeyshWnd       Lib "WATTEvnt.DLL" (lpszPlayString$, cchString%, hWnd%) As Integer
Declare Function PlayKeysSpeed      Lib "WATTEvnt.DLL" (Speed&) As Integer
Declare Sub      SetGlobalEventhWnd Lib "WATTEvnt.DLL" (hWnd%)
Declare Sub      SetWaitFlag        Lib "WATTEvnt.DLL" (hWnd%)
Declare Function TimerEvent         Lib "WATTEvnt.DLL" (lpTimeStr As TimerEventStr) As Integer

'*** Timer Events
'
Const EV_NOTHING       = 0
Const EV_SCREENDUMP    = 1
Const EV_SCREENCOMP    = 2
Const EV_WINDOWDUMP    = 3
Const EV_WINDOWCOMP    = 4
Const NOEVENTSCHEDULED = 998
Const EVENTPENDING     = 999


'$ENDIF
'$IFDEF WATTEVNT_MOUSE


'*** Mouse Event Codes
'
Const WM_UMOUSEFIRST            =&h300
Const WM_LCLICK                 =&h300
Const WM_RCLICK                 =&h301
Const WM_MCLICK                 =&h302
Const WM_LDBLCLICK              =&h303
Const WM_RDBLCLICK              =&h304
Const WM_MDBLCLICK              =&h305
Const WM_LCLICKDRAG             =&h306
Const WM_RCLICKDRAG             =&h307
Const WM_MCLICKDRAG             =&h308
Const WM_UMOUSEMOVE             =&h309
Const WM_ALT_LCLICK             =&h30A
Const WM_ALT_RCLICK             =&h30B
Const WM_ALT_MCLICK             =&h30C
Const WM_CTRL_LCLICK            =&h30D
Const WM_CTRL_RCLICK            =&h30E
Const WM_CTRL_MCLICK            =&h30F
Const WM_SHIFT_LCLICK           =&h310
Const WM_SHIFT_RCLICK           =&h311
Const WM_SHIFT_MCLICK           =&h312
Const WM_CTRL_SHIFT_LCLICK      =&h313
Const WM_CTRL_SHIFT_RCLICK      =&h314
Const WM_CTRL_SHIFT_MCLICK      =&h315
Const WM_ALT_LCLICKDRAG         =&h316
Const WM_ALT_RCLICKDRAG         =&h317
Const WM_ALT_MCLICKDRAG         =&h318
Const WM_CTRL_LCLICKDRAG        =&h319
Const WM_CTRL_RCLICKDRAG        =&h31A
Const WM_CTRL_MCLICKDRAG        =&h31B
Const WM_SHIFT_LCLICKDRAG       =&h31C
Const WM_SHIFT_RCLICKDRAG       =&h31D
Const WM_SHIFT_MCLICKDRAG       =&h31E
Const WM_SHIFT_MOVE             =&h31F
Const WM_CTRL_MOVE              =&h320
Const WM_ALT_MOVE               =&h321
Const WM_CTRL_SHIFT_MOVE        =&h322
Const WM_LRCLICK                =&h323
Const WM_LMCLICK                =&h324
Const WM_RMCLICK                =&h325
Const WM_CTRL_LRCLICK           =&h326
Const WM_CTRL_LMCLICK           =&h327
Const WM_CTRL_RMCLICK           =&h328
Const WM_SHIFT_LRCLICK          =&h329
Const WM_SHIFT_LMCLICK          =&h32A
Const WM_SHIFT_RMCLICK          =&h32B
Const WM_ALT_LRCLICK            =&h32C
Const WM_ALT_LMCLICK            =&h32D
Const WM_ALT_RMCLICK            =&h32E
Const WM_CTRL_SHIFT_LRCLICK     =&h32F
Const WM_CTRL_SHIFT_LMCLICK     =&h330
Const WM_CTRL_SHIFT_RMCLICK     =&h331
Const WM_SHIFT_LDBLCLICK        =&h332
Const WM_SHIFT_RDBLCLICK        =&h333
Const WM_SHIFT_MDBLCLICK        =&h334
Const WM_SHIFT_LRDBLCLICK       =&h335
Const WM_SHIFT_LMDBLCLICK       =&h336
Const WM_SHIFT_RMDBLCLICK       =&h337
Const WM_CTRL_SHIFT_LCLICKDRAG  =&h338
Const WM_CTRL_SHIFT_RCLICKDRAG  =&h339
Const WM_CTRL_SHIFT_MCLICKDRAG  =&h33A
Const WM_CTRL_SHIFT_LRCLICKDRAG =&h33B
Const WM_CTRL_SHIFT_LMCLICKDRAG =&h33C
Const WM_CTRL_SHIFT_RMCLICKDRAG =&h33D
Const WM_ALT_SHIFT_LCLICKDRAG   =&h33E
Const WM_ALT_SHIFT_RCLICKDRAG   =&h33F
Const WM_ALT_SHIFT_MCLICKDRAG   =&h340
Const WM_ALT_SHIFT_LRCLICKDRAG  =&h341
Const WM_ALT_SHIFT_LMCLICKDRAG  =&h342
Const WM_ALT_SHIFT_RMCLICKDRAG  =&h343
Const WM_LBUP                   =&h344
Const WM_RBUP                   =&h345
Const WM_MBUP                   =&h346
Const WM_LRBUP                  =&h347
Const WM_LMBUP                  =&h348
Const WM_RMBUP                  =&h349
Const WM_LBDOWN                 =&h34A
Const WM_RBDOWN                 =&h34B
Const WM_MBDOWN                 =&h34C
Const WM_LRBDOWN                =&h34D
Const WM_LMBDOWN                =&h34E
Const WM_RMBDOWN                =&h34F
Const WM_LRCLICKDRAG            =&h350
Const WM_LMCLICKDRAG            =&h351
Const WM_RMCLICKDRAG            =&h352
Const WM_SHIFT_LRCLICKDRAG      =&h353
Const WM_SHIFT_LMCLICKDRAG      =&h354
Const WM_SHIFT_RMCLICKDRAG      =&h355
Const WM_CTRL_LRCLICKDRAG       =&h356
Const WM_CTRL_LMCLICKDRAG       =&h357
Const WM_CTRL_RMCLICKDRAG       =&h358
Const WM_ALT_LRCLICKDRAG        =&h359
Const WM_ALT_LMCLICKDRAG        =&h35A
Const WM_ALT_RMCLICKDRAG        =&h35B
Const WM_CTRL_ALT_LCLICKDRAG    =&h35C
Const WM_CTRL_ALT_RCLICKDRAG    =&h35D
Const WM_CTRL_ALT_MCLICKDRAG    =&h35E
Const WM_CTRL_ALT_LRCLICKDRAG   =&h35F
Const WM_CTRL_ALT_LMCLICKDRAG        =&h360
Const WM_CTRL_ALT_RMCLICKDRAG        =&h361
Const WM_SHIFT_CTRL_ALT_LCLICKDRAG   =&h362
Const WM_SHIFT_CTRL_ALT_RCLICKDRAG   =&h363
Const WM_SHIFT_CTRL_ALT_MCLICKDRAG   =&h364
Const WM_SHIFT_CTRL_ALT_LRCLICKDRAG  =&h365
Const WM_SHIFT_CTRL_ALT_LMCLICKDRAG  =&h366
Const WM_SHIFT_CTRL_ALT_RMCLICKDRAG  =&h367
Const WM_CTRL_ALT_MOVE               =&h368
Const WM_SHIFT_CTRL_ALT_MOVE         =&h369
Const WM_SHIFT_ALT_LCLICK            =&h36A
Const WM_CTRL_ALT_LCLICK             =&h36B
Const WM_SHIFT_CTRL_ALT_LCLICK       =&h36C
Const WM_SHIFT_ALT_RCLICK            =&h36D
Const WM_CTRL_ALT_RCLICK             =&h36E
Const WM_SHIFT_CTRL_ALT_RCLICK       =&h36F
Const WM_SHIFT_ALT_MCLICK            =&h370
Const WM_CTRL_ALT_MCLICK             =&h371
Const WM_SHIFT_CTRL_ALT_MCLICK       =&h372
Const WM_SHIFT_ALT_LRCLICK           =&h373
Const WM_CTRL_ALT_LRCLICK            =&h374
Const WM_SHIFT_CTRL_ALT_LRCLICK      =&h375
Const WM_SHIFT_ALT_LMCLICK           =&h376
Const WM_CTRL_ALT_LMCLICK            =&h377
Const WM_SHIFT_CTRL_ALT_LMCLICK      =&h378
Const WM_SHIFT_ALT_RMCLICK           =&h379
Const WM_CTRL_ALT_RMCLICK            =&h37A
Const WM_SHIFT_CTRL_ALT_RMCLICK      =&h37B
Const WM_SHIFT_ALT_MOVE              =&h37C
Const WM_UMOUSELAST                  =&h37C


'$ENDIF
'$IFDEF WATTEVNT_ERRS


'*** Error Messages for WATTEvnt
'
Const ERR_EVNT_STRTOOLONG       = 1
Const ERR_EVNT_KEYPARSE         = 2
Const ERR_EVNT_OUTOFMEM         = 3
Const ERR_EVNT_NOTVALIDMOUSE    = 4
Const ERR_EVNT_INVALIDX         = 5
Const ERR_EVNT_INVALIDY         = 6
Const ERR_EVNT_ALREADYINUSE     = 7
Const ERR_EVNT_NOTIMER          = 8
Const ERR_EVNT_ACTIVEAPP        = 9
Const ERR_EVNT_KILLTIMER_APP    = 10
Const ERR_EVNT_SETSLEEP         = 11
Const ERR_EVNT_TIMERALLSET      = 12
Const ERR_EVNT_COULDNTFINDMOUSE = 13


'$ENDIF
'$IFDEF WATTSCR_DECL


'-----------------------------------------------------------------------------
' WATTScr.DLL:
'       Type, Const, and Function declarations for use with WATTScr
'-----------------------------------------------------------------------------
Type wRect
    x1 As Integer
    y1 As Integer
    x2 As Integer
    y2 As Integer
End Type

Const SCRNAPPEND  = 0
Const SCRNREPLACE = 1
Const SCRNINSERT  = 2

'*** WATTSCR.DLL Routines
'
Declare Function fCompFiles      Lib "WATTScr.DLL" (lpszFileName1$, Scr1%, lpszFileName2$, Scr2%, CompareType%) As Integer
Declare Function fCompScreen     Lib "WATTScr.DLL" (lpszFileName$, lpRect As wRect, Scr1%, Hide%, Flag%) As Integer
Declare Function fCompWindow     Lib "WATTScr.DLL" (lpszFileName$, hWnd%, Scr1%, Hide%, Flag%) As Integer
Declare Function fDelScreen      Lib "WATTScr.DLL" (lpszFileName$, Scr%) As Integer
Declare Function fDumpFileToClip Lib "WATTScr.DLL" (lpszFileName$, Scr%) As Integer
Declare Function fDumpScreen     Lib "WATTScr.DLL" (lpszFileName$, lpRect As wRect, Action%, Scr1%, Flag%) As Integer
Declare Function fDumpSrnToClip  Lib "WATTScr.DLL" (lpRect As wRect, Hide%) As Integer
Declare Function fDumpWindow     Lib "WATTScr.DLL" (lpszFileName$, wHnd%, Action%, Scr1%, Flag%) As Integer
Declare Function fDumpWndToClip  Lib "WATTScr.DLL" (hWnd%, Hide%) As Integer
Declare Function fFileInfo       Lib "WATTScr.DLL" (lpszFileName$, Rectangle&, VideoMode%, ScreenNum%) As Integer
Declare Function fGetDLLVersion  Lib "WATTScr.DLL" (lpszFileName$) As Integer
Declare Function fGetMaxScreen   Lib "WATTScr.DLL" (lpszFileName$) As Integer
Declare Function fGetOS          Lib "WATTScr.DLL" (lpszFileName$) As Integer
Declare Function fSaveFileToDIB  Lib "WATTScr.DLL" (lpszFileName1$, Scr%, lpszFileName2$) As Integer
Declare Function fSaveSrnToDIB   Lib "WATTScr.DLL" (lpszFileName$, lpRect As wRect, Hide%) As Integer
Declare Function fSaveWndToDIB   Lib "WATTScr.DLL" (lpszFileName$, hWnd%, Hide%) As Integer
Declare Function fViewScreen     Lib "WATTScr.DLL" (lpszFileName$, hWnd%, Scr1%, Action%) As Integer


'$ENDIF
'$IFDEF WATTSCR_ERRS


'*** WATTScr.DLL Error Codes
'
Const ERR_SCR_NOERROR    = 0
Const ERR_SCR_FILEACCESS = 301
Const ERR_SCR_INVALIDFIL = 302
Const ERR_SCR_INVALSRNID = 303
Const ERR_SCR_INVALSRNMD = 304
Const ERR_SCR_OUTOMEMORY = 305
Const ERR_SCR_READSRNFIL = 306
Const ERR_SCR_RELMEMORY  = 307
Const ERR_SCR_CREATEDDB  = 308
Const ERR_SCR_RWSRNTABLE = 309
Const ERR_SCR_RWCOLTABLE = 310
Const ERR_SCR_WSRNIMAGE  = 311
Const ERR_SCR_WFILEHEAD  = 312
Const ERR_SCR_CREATEDIB  = 313
Const ERR_SCR_SCREENSIZE = 314
Const ERR_SCR_DISPSCREEN = 315
Const ERR_SCR_INVALIDACT = 316
Const ERR_SCR_IMAGEDIFF  = 317
Const ERR_SCR_SRNSIZEDIF = 318
Const ERR_SCR_FILEEXIST  = 319
Const ERR_SCR_CTEMPFILE  = 320
Const ERR_SCR_HIDEWIN    = 321
Const ERR_SCR_INVALWHAND = 322
Const ERR_SCR_OFILEFORM  = 323
Const ERR_SCR_SRNFILEFUL = 324
Const ERR_SCR_INVALSCALE = 325
Const ERR_SCR_OPENCB     = 326
Const ERR_SCR_EMPTYCB    = 327
Const ERR_SCR_COPYTOCB   = 328
Const ERR_SCR_CLOSECB    = 329
Const ERR_SCR_CREATEPAL  = 330


'$ENDIF
'$IFDEF WATTDLGS_DECL


'----------------------------------------------------------------------------
' WATTDlgs.DLL:
'       Type, Const, and Function declarations for use with WATTDlgs
'-----------------------------------------------------------------------------
Const cchCLASSMAC = 32
Const cchTEXTMAC  = 256
Const wVEREB    = 1

Type DCR
    xLeft  As Integer
    yMin   As Integer
    xRight As Integer
    yLast  As Integer
End Type

Type CtlDef
    rgText  As String * cchTEXTMAC
    rgClass As String * cchCLASSMAC
    nState  As Integer
    fFlags  As String * 1
    dcrect  As DCR
End Type

Declare Function AwaitSaveCompletion Lib "WATTDlgs.DLL" () As Integer
Declare Function ComparisonResults   Lib "WATTDlgs.DLL" () As Integer
Declare Function CmpWindow           Lib "WATTDlgs.DLL" (hWnd%, nDialog%, fIncludeParent%) As Integer
Declare Function CmpWindowActivate   Lib "WATTDlgs.DLL" (lpszOpenKeys$, lpszCloseKey$, nDialog%, fIncludeParent%) As Integer
Declare Function CmpWindowCaption    Lib "WATTDlgs.DLL" (lpszCap$, nDialog%, fIncludeParent%) As Integer
Declare Function CmpWindowDelayed    Lib "WATTDlgs.DLL" (nDelay%, nDialog%, fIncludeParent%, lpszCloseKeys$) As Integer
Declare Function DynAdd              Lib "WATTDlgs.DLL" (lpCtl As CtlDef) As Integer
Declare Function DynCreate           Lib "WATTDlgs.DLL" () As Integer
Declare Function DynDelete           Lib "WATTDlgs.DLL" (nCtlNum%) As Integer
Declare Sub      DynDestroy          Lib "WATTDlgs.DLL" ()
Declare Function DynFullDialog       Lib "WATTDlgs.DLL" (fFull%) As Integer
Declare Function DynReplace          Lib "WATTDlgs.DLL" (lpCtl As CtlDef, nCtlNum%) As Integer
Declare Function FindWindowCaption   Lib "WATTDlgs.DLL" (lpszCap$, hWndStart%) As Integer
Declare Function MaxDialogs          Lib "WATTDlgs.DLL" () As Integer
Declare Function SaveMenu            Lib "WATTDlgs.DLL" (hWnd%, nDialog%, lpszDesc$, fReplace%) As Integer
Declare Function SaveMenuActivate    Lib "WATTDlgs.DLL" (lpszOpenKeys$, lpszCloseKeys$, nDialog%, lpszDesc$, fReplace%) As Integer
Declare Function SaveMenuCaption     Lib "WATTDlgs.DLL" (lpszCap$, nDialog%, lpszDesc$, fReplace%) As Integer
Declare Function SaveMenuDelayed     Lib "WATTDlgs.DLL" (nDelay%, nDialog%, lpszDesc$, fReplace%, CloseKeys$) As Integer
Declare Function SaveWindow          Lib "WATTDlgs.DLL" (hWnd%, nDialog%, lpszDesc$, fReplace%, fIncludeParent%) As Integer
Declare Function SaveWindowActivate  Lib "WATTDlgs.DLL" (lpszOpenKeys$, lpszCloseKeys$, nDialog%, lpszDesc$, fReplace%, fIncludeParent%) As Integer
Declare Function SaveWindowCaption   Lib "WATTDlgs.DLL" (lpszCap%, nDialog%, lpszDesc$, fReplace%, fIncludeParent%) As Integer
Declare Function SaveWindowDelayed   Lib "WATTDlgs.DLL" (nDelay%, nDialog%, lpszDesc$, fReplace%, fIncludeParent%, lpszCloseKeys$) As Integer
Declare Function SetDialogFile       Lib "WATTDlgs.DLL" (lpszDialogName$) As Integer
Declare Function SetLogFile          Lib "WATTDlgs.DLL" (lpszLogName$) As Integer
Declare Function WDlgsInit           Lib "WATTDlgs.DLL" () As Integer


'$ENDIF
'$IFDEF WATTDLGS_ERRS


'*** Function return codes
'
Const ERR_DLGS_NOERR          =   0
Const ERR_DLGS_FUZZY          =  -1
Const ERR_DLGS_EXCESS         =  -2
Const ERR_DLGS_CTLNOTFOUND    =  -3
Const ERR_DLGS_NODLGFILE      = -10
Const ERR_DLGS_FILENOTFOUND   = -11
Const ERR_DLGS_BADWDLFILE     = -12
Const ERR_DLGS_LIBLOADERR     = -13
Const ERR_DLGS_SAVEERR        = -14
Const ERR_DLGS_DLGFILEERR     = -15
Const ERR_DLGS_TMPFILEERR     = -16
Const ERR_DLGS_VERSIONERR     = -17
Const ERR_DLGS_DLGFILEFULL    = -18
Const ERR_DLGS_OUTOFMEMORY    = -20
Const ERR_DLGS_BUFFERERR      = -21
Const ERR_DLGS_NOTIMER        = -22
Const ERR_DLGS_NODYNDIALOG    = -30
Const ERR_DLGS_INVALIDHWND    = -31
Const ERR_DLGS_BADCAPTION     = -32
Const ERR_DLGS_BADDLGNUM      = -33
Const ERR_DLGS_BADCTLINDEX    = -34
Const ERR_DLGS_BADCTLTYPE     = -35
Const ERR_DLGS_BADSAVEACTION  = -36
Const ERR_DLGS_APPSPECIFIC    = -37


'$ENDIF


'=====================================================================
' WATTCtrl.dll routines, types, & constants
'=====================================================================

'$IFDEF W_WINDOW

'*** Window size and position types
'
Type WNDPOS
    sLeft   As Integer
    sTop    As Integer
End Type

Type WNDSIZ
    sWidth  As Integer
    sHeight As Integer
End Type

Type WNDPOSSIZ
    sLeft   As Integer
    sTop    As Integer
    sWidth  As Integer
    sHeight As Integer
End Type

'*** Window Positioning and Sizing routines & contants
'
Declare Sub WMinWnd        Lib "WATTCtrl.dll" (hWnd%)
Declare Sub WMaxWnd        Lib "WATTCtrl.dll" (hWnd%)
Declare Sub WResWnd        Lib "WATTCtrl.dll" (hWnd%)
Declare Sub WSetWndPos     Lib "WATTCtrl.dll" (hWnd%, sLeft%, sTop%, fAdjust%)
Declare Sub WSetWndSiz     Lib "WATTCtrl.dll" (hWnd%, sWidth%, sHeight%, fAdjust%)
Declare Sub WSetWndPosSiz  Lib "WATTCtrl.dll" (hWnd%, sLeft%, sTop%, sWidth%, sHeight%, fAdjust%)
Declare Sub WGetWndPos     Lib "WATTCtrl.dll" (hWnd%, lpWndPos    As WNDPOS,    fRelative%)
Declare Sub WGetWndSiz     Lib "WATTCtrl.dll" (hWnd%, lpWndSiz    As WNDSIZ)
Declare Sub WGetWndPosSiz  Lib "WATTCtrl.dll" (hWnd%, lpWndPosSiz As WNDPOSSIZ, fRelative%)

Const ADJUST   = TRUE
Const REPLACE  = FALSE
Const RELATIVE = TRUE
Const ABSOLUTE = FALSE


'$ENDIF
'$IFDEF W_MENU


'*** Menu routines & constants
'
Declare Sub       WMenu        Lib "WATTCtrl.dll" (lpszName$)
Declare Function  WMenuExists  Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function  WMenuGrayed  Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function  WMenuChecked Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function  WMenuEnabled Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function  WMenuCount   Lib "WATTCtrl.dll" () As Integer
Declare Sub       WMenuText    Lib "WATTCtrl.dll" (index%, lpszBuffer$)
Declare Function   MenuText                       (index%) As String

Const MAX_MENU_TEXT = 128


'$ENDIF
'$IFDEF W_BUTTON OR W_EDIT OR W_LIST OR W_COMBO


'*** Global routine & constants used by all controls
'
Declare Sub WSetStaticClass Lib "WATTCtrl.dll" (lpszClassName$)
Const MAX_ITEM_LENGTH = 1024


'$ENDIF
'$IFDEF W_BUTTON


'*** Button routines
'
Declare Sub      WSetButtonClass Lib "WATTCtrl.dll" (lpszClassName$)
Declare Function WButtonExists   Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WButtonEnabled  Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WButtonFocus    Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Sub      WButtonClick    Lib "WATTCtrl.dll" (lpszName$)


'$ENDIF
'$IFDEF W_CHECK


' CheckBox routines
'
Declare Sub      WSetCheckClass Lib "WATTCtrl.dll" (lpszClassName$)
Declare Function WCheckExists   Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WCheckEnabled  Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WCheckFocus    Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WCheckState    Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Sub      WCheckClick    Lib "WATTCtrl.dll" (lpszName$)


'$ENDIF
'$IFDEF W_OPTION


'*** Option Button routines
'
Declare Sub      WSetOptionClass Lib "WATTCtrl.dll" (lpszClassName$)
Declare Function WOptionExists   Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WOptionEnabled  Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WOptionFocus    Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WOptionState    Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Sub      WOptionClick    Lib "WATTCtrl.dll" (lpszName$)


'$ENDIF
'$IFDEF W_EDIT


'*** Edit box routines
'
Declare Sub       WSetEditClass Lib "WATTCtrl.dll"  (lpszClassName$)
Declare Function  WEditExists   Lib "WATTCtrl.dll"  (lpszName$) As Integer
Declare Function  WEditLength   Lib "WATTCtrl.dll"  () As Integer
Declare Sub       WEditText     Lib "WATTCtrl.dll"  (lpszBuffer$)
Declare Function   EditText () As String


'$ENDIF
'$IFDEF W_LIST


'*** Listbox routines
'
Declare Sub      WSetListClass   Lib "WATTCtrl.dll" (lpszClassName$)
Declare Function WListExists     Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WListCount      Lib "WATTCtrl.dll" () As Integer
Declare Sub      WListText       Lib "WATTCtrl.dll" (lpszBuffer$)
Declare Function  ListText                          () As String
Declare Sub      WListItemText   Lib "WATTCtrl.dll" (sItem%, lpszBuffer$)
Declare Function  ListItemText                      (sItem%) As String
Declare Function WListItemExists Lib "WATTCtrl.dll" (lpszItem$) As Integer
Declare Sub      WListItemClk    Lib "WATTCtrl.dll" (lpszItem$)
Declare Sub      WListItemDblClk Lib "WATTCtrl.dll" (lpszItem$)


'$ENDIF
'$IFDEF W_COMBO


'*** Combobox routines
'
Declare Sub      WSetComboClass   Lib "WATTCtrl.dll" (lpszClassName$)
Declare Function WComboExists     Lib "WATTCtrl.dll" (lpszName$) As Integer
Declare Function WComboCount      Lib "WATTCtrl.dll" () As Integer
Declare Sub      WComboText       Lib "WATTCtrl.dll" (lpszBuffer$)
Declare Function  ComboText                          () As String
Declare Sub      WComboItemText   Lib "WATTCtrl.dll" (sItem%, lpszBuffer$)
Declare Function  ComboItemText                      (sItem%) As String
Declare Function WComboItemExists Lib "WATTCtrl.dll" (lpszItem$) As Integer
Declare Sub      WComboItemClk    Lib "WATTCtrl.dll" (lpszItem$)
Declare Sub      WComboItemDblClk Lib "WATTCtrl.dll" (lpszItem$)


'$ENDIF


'*********************************************************************
' The following routines, which are actually part of WATTCtrl, are
' here to simulate DLL string functions.  These routines are called,
' instead of their DLL counter parts.  A string is created large
' enough to hold the string returned from the DLL, and then the string
' is used as the return value from for the string function.
' The DLL routines have the same name as these local WATT routines,
' with the exception of an added "W" to the beginning of the name.
'*********************************************************************


'$IFDEF W_MENU


'---------------------------------------------------------------------
' MenuText: Layered routine for WMenuText()
'---------------------------------------------------------------------
Function MenuText(sIndex%) As String
Dim lpszBuffer As String
    lpszBuffer = String$(MAX_MENU_TEXT, " ")
    WMenuText sIndex, lpszBuffer
    MenuText = lpszBuffer
End Function


'$ENDIF
'$IFDEF W_EDIT


'---------------------------------------------------------------------
' EditText: Layered routine for WEditText()
'---------------------------------------------------------------------
Function EditText() As String
Dim lpszBuffer As String
    lpszBuffer = String$(MAX_ITEM_LENGTH, " ")
    WEditText lpszBuffer
    EditText = lpszBuffer
End Function


'$ENDIF
'$IFDEF W_LIST


'---------------------------------------------------------------------
' ListText: Layered routine for WListText()
'---------------------------------------------------------------------
Function ListText() As String
Dim lpszBuffer As String
    lpszBuffer = String$(MAX_ITEM_LENGTH, " ")
    WListText lpszBuffer
    ListText = lpszBuffer
End Function


'---------------------------------------------------------------------
' ListItemText: Layered routine for WListItemText()
'---------------------------------------------------------------------
Function ListItemText(sItem%) As String
Dim lpszBuffer As String
    lpszBuffer = String$(MAX_ITEM_LENGTH, " ")
    WListItemText sItem%, lpszBuffer
    ListItemText = lpszBuffer
End Function


'$ENDIF
'$IFDEF W_COMBO


'---------------------------------------------------------------------
' ComboText: Layered routine for WComboText()
'---------------------------------------------------------------------
Function ComboText() As String
Dim lpszBuffer As String
    lpszBuffer = String$(MAX_ITEM_LENGTH, " ")
    WComboText lpszBuffer
    ComboText = lpszBuffer
End Function


'---------------------------------------------------------------------
' ComboItemText: Layered routine for WComboItemText()
'---------------------------------------------------------------------
Function ComboItemText(sItem%) As String
Dim lpszBuffer As String
    lpszBuffer = String$(MAX_ITEM_LENGTH, " ")
    WComboItemText sItem, lpszBuffer
    ComboItemText = lpszBuffer
End Function


'$ENDIF
