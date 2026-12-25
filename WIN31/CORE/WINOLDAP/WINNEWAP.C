
/*---------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1991. All Rights Reserved.        ;
;---------------------------------------------------------------------------*/

/*----------------------------------------------------------------------;
; This is the entry point for WINOLDAP code.	This file contains the  ; 
; main windows code and the message handlers.				;
;									;
; The main code is responsible for the following actions:		;
;	1.  It creates a window to be used when the AP is iconic	;
; When Winoldap receives WM_WOA_START message, it			;
;	1. Initializes the switcher structure.				;	
;	2. Turns on the WoaHotKeyState in the switcher.			;
;	3. Make a dummy dos call to allow the switcher to switch	;
;									;
; Now three cases have to be handled :-					;
;									;
; 	1. User terminates the oldapp.					;
;	2. User switches to a windows app.				;
;	3. We are unable to launch/switch to user's app.		;
;									;
; If Oldapp has been terminated, we exit.				;
; If user switches to a windows app, we figure it out using the switch	;
; structure and launch that app.					;
; If we are unable to launch an app, we put up an error message and 	;
; exit from the app if it hasn't started yet.				;
; else we just put up an error message and yield.			;
;								        ;
; The windows messaging system for WINOLDAP is in effect only when we   ;
; switch back to windows and at this point the old app is ICONIC. So we ;
; need to just support a few of the WM_ messages.			;
;							                ;
; History:								;
;	   Mon Feb-25-1991	 -by-  Sandeep Sahasrabudhe	 	;
;	   Changed code for error handling, XMS swap optimizations.	;
;	   Sat Dec-29-1990	 -by-  Sandeep Sahasrabudhe		;
;	   Added code for error checking and changed wndproc's actions  ;
;	   on WM_WOA_START and WM_WOA_RESTART.				;
;          Mon 15-May-1989	 -by-  Amit Chatterjee [amitc].		;
;		     Created.						;
;----------------------------------------------------------------------*/

# include <windows.h>
# include <woaerr.inc>
# include <woaids.inc>
# include <dde.h>
# include <direct.h>
# include <errno.h>
# include  "str.h"

#ifdef	WINRUN
# include <shellapi.h>
#endif 
/*---------------------------------------------------------------------------;
; At this point define all the global variables in one structure block       ;
;---------------------------------------------------------------------------*/

extern	WORD pifMaxXmsK, pifMaxMem;

/* used in woapif.asm */

LPSTR	lpFileName ;	       	/* long pointer to path file name */
LPSTR	lpAppName;	   	/* long pointer to just the app name */
char	Drive[82];
char 	ExecFileName[80];			/* name of exe file */
char	GrabberName[80];			/* name of grabber */
char 	pifTitle[80];				/*title of pif */
char 	ParamBuf[80];				/* buffer holding parameters */
char 	TickBuf[32];		/* tick appended name */
char 	pifInitialDir[68];	/* startup directory for dosapp */
char	PreDosAppExecDir[68];
int	PreDosAppExecDrive;
char   	TempBuf [257];		/* error buffer or work buffer */
#ifdef	DEBUG
char	debugmsg[256];		/* messages to be output to AUX */
#endif
char   	LowMemMsg [64]	;	/* Generic Low Memory msg */
char	PrintScreenFileName[80];/* name of printscreenfile */
char	PasteFileName[80];	/* name of paste file */
char	SwapPath1[80];		/* swap path 1 */
char	SwapPath2[80];		/* alternate swap path */
char 	SwitchingMsg[80];	/* switching message */
char	NulParams[4];
MSG    	msg ;			/* windows message structure */
BYTE	WoaIconic ;	   	/* iconic state indicator */
BYTE   	WoaForceClosed ;		/* forcibly closed or not */
WORD	WoaError ;	      	/* error code from another instance */
BOOL	AppStarted ;	   	/* tells us whether app has started */
BOOL	AppActStarted = FALSE;	/* whether the app was ever switched to */
BOOL	AppDead;	   	/* tells us whether app  is dead */
HANDLE 	hPreviousInstance;	/* handle of previous instance */
HMENU  	hMenu ;			/* handle to the system menu */
BOOL   	ForceQuit ;		/* forced out by another instance */
HWND 	Scratch_Handle;		/* temporary handle */
WORD	Scratch;		/* Scratch selector */
BYTE	DosAppNumber;		/* index in the switcher */
char	PasteExtension;		/* index to be used as paste extension */
BYTE	C_SwitcherID;		/* current switcher ID */
BYTE	PrintExtension;		/* will have unique extension */
WORD	ScratchSel;		/* for >64k io */
WORD	ScratchSel2;
DWORD	switchinfoaddr;
DWORD	AppHotKey;
WORD	Send_To;		/* the window to send message to */
BYTE	ErrorType;		/* error code */
BYTE	ErrorSubType;		/* error subtype, if any */
HWND 	hWnd;			/* handle to the window of app*/
HANDLE  hGlobalInstance ;	/* handle of this instance */
WORD	gmhWnd;
WORD    Send_Error;
HWND	GlobalhWnd;
int	ddestatus = 0;
HWND	DDESrvHnds[MAX_DDESERV];
WORD	hAtomSrv,hAtomTop,hAtomIcItem,hAtomTtItem,hAtomWdItem;
int	NumSrv = 0;
HICON	myicon = NULL ;
char	SaveExeName[81];	/* we save exename here */ 
BOOL	CtrlEscPressed = FALSE;
DWORD	SetXmsSizeTo;
WORD	MinDiskSpaceReq;
char	SwitcherColor[3];
BYTE	SysIniFlags;
WORD	SaveLastMessageCode;
WORD	AppExitCode;
BYTE	nextaction=0;
#ifdef	WINRUN
WORD	wxnCmdShow;
char	wxexe[80];		/* exe name to shellexec */
char	wxcmdline[130];		/* exe name to shellexec */
char	shcurntdir[68];		/* current dir for shellexec */
#endif
WORD	lowheapsize;
WORD	highheapsel = 0;
BYTE	emm386 = 0;
WORD	xmsoptsize;

#define	DDEListenResponder	1	/* listening to responders */
#define	DDEListenResponse	2	/* listening to responses */
#define	DDETextReceived		4	/* description received thru DDE */
#define	DDEIconReceived		8	/* icon received thru DDE */
#define	DDEDirReceived		16	/* hot key received thru DDE */
#define	DDEOver			32	/* stop DDE */
#define	SetWindowTextDone	64	/* have set windowed text */
#define	SuspendOpenComm		1	/* suspend open comm ports */

#ifdef MINOLDAP
#define	WEC_MINOLDAP	0x50
#endif

/*---------------------------------------------------------------------------;
; define the nature of the called functions.				     ;
;---------------------------------------------------------------------------*/

/* In this file */
void ResetWindowsDir(char *dir, int drive);
void DeleteTempFiles(void);			/* later in this file */
void DelTempFile(void);				/* later in this file */
#ifdef	BUGFOUND
void GetIconName (char *) ; 		      	/* later in this file */
BOOL StringMatch (char *,char *,int) ;		/* later in this file */
#endif
void ModifyWinoldapMenu (HWND) ;		/* later in this file */
void UpdatePasteMenu (void) ;	         	/* later in the file */
void RetrieveParameters(LPSTR command_buf);	/* later in this file */
void ProcessPasteRequest (void) ;		/* later in the file */
void PasteError (int) ;				/* later in the file */
void DisplayError (HWND,unsigned) ;		/* handles error */
int  NEAR PASCAL GetPrintFileName(void);		/* gets print file name */
void  NEAR PASCAL GetPasteFileName(void);		/* gets paste file name */
WORD ProcessExitCode(WORD hwnd);		/* finds what happened in the switcher */
WORD ShellDDE(HWND hWnd, HANDLE hnd);
void FlushDDEMessage(void);
void InitDDEVar(DWORD lParam,HWND hWnd,WORD wParam);
void setTermDDE(WORD wParam);
void CopyStrNums(char *str1,char *str2,char *str3,BYTE num1,BYTE num2);
void AppendStr(char *dest,char *str1,char *str2,char *str3);
int  PaintIcon(HWND hWnd);
int  GetAndSetDir(char *pidir);
BOOL IsCommandCom(LPSTR exename);
WORD CopyCommandComPath(void);
BOOL CommandCom(LPSTR exename, LPSTR params);
void ExpandEnviron(LPSTR str, int len);
LPSTR SearchInBuffer(LPSTR s1, LPSTR s2);
void ModifyTempBuf(char *buf);
void GetColors(HWND hWnd);
LPSTR FixExecFileName(void);
int	SetGrabberName(void);
void PostTermMessage(void);
WORD NEAR PASCAL CallHookList(WORD OpCode);	/* away=1, back=0 */

/* In woawlist.c */
WORD FAR PASCAL GetListOfWindows (int i) ;   	/* WOAWLIST.C */
void mystrncpy(char far *s1, char far *s2, int len);

/* In new.asm */
void NEAR PASCAL SetSwitchFlag(void);
void NEAR PASCAL MakeDummyCall(void);
void NEAR PASCAL CopyGrbName(void);
#ifdef DEBUG
void NEAR PASCAL DebugOut(char far *s, BYTE len);
#endif
void NEAR PASCAL ZeroOutBlock(WORD segment, WORD size);
void NEAR PASCAL ZeroOutSp(WORD segment, DWORD size);
void NEAR PASCAL _C_ADD_PROGRAM(char far *s,BYTE len,char far *s1,BYTE len1,BYTE flg,WORD flags,WORD win_hwnd, DWORD a_hotkey);
void NEAR PASCAL _C_ADD_PARAMS(char far *s, BYTE len); 
void NEAR PASCAL Task_Finished(void);		
void NEAR PASCAL _C_DEL_XK_TASKS(void);		
int  FAR PASCAL CopyClipBoardData(void);
WORD NEAR PASCAL Get_Window_On_Top(WORD win_Hwnd); 
void InitializeWoaMagic(WORD hWnd);		
void NEAR PASCAL _C_FORCE_CLOSE(WORD hWnd);	
void NEAR PASCAL int3(void);
WORD NEAR PASCAL Started_App(WORD hWnd);	/* new.asm*/
void NEAR PASCAL SetCommandFlag(void);
void AddPasteOption(WORD hWnd);
int NEAR PASCAL GetSwitchInfoAddr(void);
void NEAR PASCAL GetSwitcherInfo(void);
void GetSysIniData(void);
void NEAR PASCAL StuffExitCode(WORD excode);
void NEAR PASCAL GetSelBaseAndCopy(WORD hWnd);
WORD NEAR PASCAL ShouldXmsOpt(void);
int NEAR PASCAL ExeInInitDir(LPSTR filename);
void AdjustInitialDir(char *dirname);

/* Windows calls */

void FAR EnableOEMLayer(void);			/* Windows call */
void FAR DisableOEMLayer(void); 		/* Windows call */
WORD  FAR PASCAL AllocSelector(WORD i);	 	/* WINDOWS call */
DWORD FAR PASCAL GlobalDosAlloc(DWORD numbytes);
WORD FAR PASCAL GlobalDosFree(WORD wselector);
BOOL FAR PASCAL GlobalUnlock(HANDLE hMEM);
int     WINAPI OpenComm(LPCSTR, UINT, UINT);
int     WINAPI CloseComm(int);
void FAR PASCAL SuspendOpenCommPorts(void);
void FAR PASCAL ReactivateOpenCommPorts(void);

/*
DWORD FAR PASCAL DoEnvironmentSubst(LPSTR sz, WORD cssz);
*/
/* In WOAPIF.asm */
int NEAR PASCAL GetPifData(LPSTR);		/* Woapif.asm */
WORD NEAR PASCAL GetCompletePathName(LPSTR);	/* woapif.asm */
WORD NEAR PASCAL GetCommandLine(void);		/* newpif.asm */

/* in WOAPASTE.ASM */
unsigned NEAR PASCAL SavePasteBuffer(char huge *bufptr,DWORD len);	/* saves paste buffer */
BOOL NEAR PASCAL AllowPaste(void);		/* allows paste ? */
VOID NEAR PASCAL CheckPasteBuffer();		/*checks paste buffer */
BYTE NEAR PASCAL TranslateColor(DWORD logicalcolor,WORD frgback);
 
/* in newfile.asm */
WORD FAR PASCAL FarDeleteFile(char far *s);
VOID FAR PASCAL FarSetNormalAttributes(char far *s);
WORD FAR PASCAL FarOpnFile(char far *s, BYTE accessmode);
WORD FAR PASCAL FarCloseFile(WORD handle);

/*-------------------------------------------------------------------------*/

long FAR PASCAL WndProc (HWND, unsigned, WORD, LONG) ;
int PASCAL WinMain (hInstance, hPrevInstance, lpszCmdLine, nCmdShow)
 HANDLE hInstance, hPrevInstance ;
 LPSTR  lpszCmdLine ;
 int    nCmdShow ;
{
 WNDCLASS    wndclass ;
 struct WOAglobals *s = &woaInstanceData ;
 int i,j, nOwnApp,ec ;
 LPSTR p ;

 /* Get the command line etc. first */
 RetrieveParameters(lpszCmdLine); 

 /* Find if switcher is present and also get proper selector to address
    switcher's data. In future, we would like it to be handled in C */
 /* First load the generic low memory message */

 LoadString (hInstance,IDS_ANY_LOW_MEM,(LPSTR) LowMemMsg, sizeof(LowMemMsg));
 if ((ec = GetSwitchInfoAddr()) == -1)	{
  ec = LoadString (hInstance,IDS_NO_SWITCHER,(LPSTR) TempBuf,MAXSTRING) ;
  MessageBox (NULL,ec ? (LPSTR) TempBuf : (LPSTR) LowMemMsg,
    lpFileName,MB_ICONEXCLAMATION | MB_TASKMODAL) ;
  goto	ExitWinoldap;
 }
 else if (ec == -2) {
  ec = LoadString(hInstance,IDS_WINOLDAP_ACTIVE,(LPSTR) TempBuf,MAXSTRING) ;
  MessageBox (NULL,ec ? (LPSTR) TempBuf : (LPSTR) LowMemMsg,
    lpFileName,MB_ICONEXCLAMATION | MB_TASKMODAL) ;
  goto	ExitWinoldap;
 } 
 if (checkwincom() != 0) {	/* some other app is using comm port */
  if (LoadString(hInstance,IDS_COMM_NOLOAD,TempBuf,MAXSTRING) != 0) 
   if (MessageBox(NULL,TempBuf,lpFileName,MB_ICONEXCLAMATION | MB_YESNO) != IDYES)
    goto ExitWinoldap;
   else 
    nextaction |= SuspendOpenComm;
 }
#ifdef	DEBUGG	  
	  wsprintf(debugmsg,"Winnewap: past switchinfo address \n");
	  DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif
 /* get all required data from the switcher */
 GetSwitcherInfo();
 
 PasteExtension = 255;
 PrintExtension = 254;
	
 ScratchSel = AllocSelector((WORD)0);	
 ScratchSel2 = AllocSelector((WORD)0);
		
 /* Save hInstance and hPrevInstance for use by error handlers */
	
 hGlobalInstance = hInstance ;
 hPreviousInstance = hPrevInstance;
 NulParams[0] = 0;
 NulParams[1] = 13;

 /* register the windows class if this is the first WOA instance 
    we will allocate an extra word in the class structure which will
    be used in real mode Windows and will tell us if any instance of
    Winoldap is using INT 15 extended memory. Once any instance does
    start using this, all other instances will fail INT 15 extended 
    memory calls  */

 if  (!hPrevInstance)	{
   wndclass.style         = CS_HREDRAW | CS_VREDRAW ;
   wndclass.lpfnWndProc   = WndProc ;
   wndclass.cbClsExtra    = 2 ;
   wndclass.cbWndExtra    = 0 ;
   wndclass.hInstance     = hInstance ;
   wndclass.hIcon         = NULL;
   wndclass.hCursor       = LoadCursor (NULL,IDC_ARROW) ;
   wndclass.hbrBackground = WHITE_BRUSH ;
   wndclass.lpszMenuName  = NULL ;
   wndclass.lpszClassName = (LPSTR) WoaClass ;

   if  (!RegisterClass (&wndclass))
     return FALSE ;
 }
 else
  GetInstanceData (hPrevInstance, (PSTR) &woaInstanceData,
   sizeof (woaInstanceData)) ;

 /* execfilename may have some environment variables */

 ExpandEnviron(ExecFileName, 79);
 /*
 DoEnvironmentSubst((LPSTR)ExecFileName, 79);
 */

 /* now do the pif file processing to handle any pif file details
 if the file cannot be found, do not proceed any further 
 GetPifData will give us parameters like piftitle, Parambuf */

 if  (!GetPifData (lpFileName))	{
   i = LoadString (hGlobalInstance,IDS_FILE_NOT_FOUND,(LPSTR) TempBuf,
                  MAXSTRING) ;
   MessageBox (hWnd,i ? (LPSTR) TempBuf : (LPSTR) LowMemMsg,
                FixExecFileName(),MB_ICONEXCLAMATION) ;
   goto ExitWinoldap ;
 }
 /* execfilename may have some environment variables */
 
 ExpandEnviron(ExecFileName, 79);
 ExpandEnviron(pifInitialDir, 67);
 AdjustInitialDir(pifInitialDir);
 #ifdef	DEBUG
	  wsprintf(debugmsg,"Winnewap: initial dir %s",(LPSTR)pifInitialDir);
	  DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));  
#endif
 /*
 DoEnvironmentSubst((LPSTR)ExecFileName, 79);
 */

 /* Now get system.ini switches */
 GetSysIniData();
 
 /* Now get the complete file name and if the file is not found
   put up the file not found message. If file is command.com,
   look in COMSPEC variable */

 if (IsCommandCom((LPSTR) ExecFileName))
  CopyCommandComPath();  	 
 if  (!GetCompletePathName ((LPSTR) &ExecFileName)) {
  if (!ExeInInitDir((LPSTR) ExecFileName)) {
   i = LoadString (hGlobalInstance,IDS_FILE_NOT_FOUND,(LPSTR) TempBuf,
                   MAXSTRING) ;
   MessageBox (hWnd,i ? (LPSTR) TempBuf : (LPSTR) LowMemMsg,
               FixExecFileName(),MB_ICONEXCLAMATION) ;
   goto ExitWinoldap ;
  }
 }
 mystrncpy(TickBuf,pifTitle,30);

 /* create a window for the app */
 
 hWnd = CreateWindow((LPSTR) WoaClass,
                     (LPSTR) NULL,
                     WS_OVERLAPPED | WS_SYSMENU | WS_MINIMIZEBOX,
                     0,0,
                     CW_USEDEFAULT, CW_USEDEFAULT,
                     NULL,NULL,
                     hInstance,
                     NULL) ;

 GlobalhWnd = hWnd;

 /*  If this is the first instance then set the extra word in the class
     structure to 0.  */

 if  (!hPrevInstance)
  SetClassWord (hWnd,0,0) ;

 InitializeWoaMagic(hWnd);

 /* Try to communicate with some shell to find out defaults which
    could override the PIF data. */

 /* shelldde breaks Powerpoint setup: (bitstream fontware installation) */
 if (!FindWindow("#2", "Setup")) {
 	ShellDDE(hWnd,hInstance);   
 	FlushDDEMessage();
 	FlushDDEMessage();
 	FlushDDEMessage();
}
 
 /*  till the point we load in the oldapp and swap out windows, show the
     oldapp window as an ICON retaining the focus. */

ShowWindow (hWnd, SW_SHOWMINIMIZED) ;
ForceQuit = FALSE ;
#ifndef MINOLDAP
AddPasteOption(hWnd);		/* add paste option */
#endif
/* earlier it was SW_NORMAL, changed to SW_SHOWMAXIMIZED because
   windows apps seem to behave similarly in case of all three */

 if  (!(nCmdShow == SW_SHOWNORMAL ||  nCmdShow == SW_SHOW 
	|| nCmdShow == SW_SHOWMAXIMIZED))
  AppStarted = FALSE ;
 else	{
  AppStarted = TRUE ;
  AppDead = FALSE;
  /* We allow killing the app anyway. So shouldn't disable the option 
     Disable the 'CLOSE' option in the menu */
  /* ModifyWinoldapMenu(hWnd);*/ 
  Yield () ;  			/* kernel can complete 'LoadModule' call */
  PostMessage (hWnd,WM_WOA_START,NULL,(long) NULL) ; /* start app */
 }

 /* the GET-DISPATCH loop below will start things up by 
    getting WM_WOA_START, 
 */
 while (!ForceQuit && GetMessage (&msg, NULL, 0, 0))	{
#ifdef	DEBUGG
	  wsprintf(debugmsg,"Winnewap: dispatching %d",msg.wParam);
	  DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));  
#endif
  SaveLastMessageCode = msg.wParam;
  TranslateMessage (&msg) ;
  DispatchMessage (&msg) ;
 }
#ifdef	DEBUGG
	  wsprintf(debugmsg,"Winnewap: returning %d",SaveLastMessageCode);
	  DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif
 return SaveLastMessageCode;

ExitWinoldap:;

}

long FAR PASCAL WndProc (hWnd, iMessage, wParam, lParam) 
 HWND     hWnd ;
 unsigned iMessage ;
 WORD     wParam ;
 LONG     lParam ;
{
 HDC   hDC ;
 unsigned ErrorCode ;

 switch (iMessage) {
   case WM_DDE_ACK:
     if (LOWORD(lParam) == hAtomSrv) {	/* response to INITIATE */
	/* we add this to our list iff we are listening to responders */
	if (ddestatus & DDEListenResponder)	{
	 DDESrvHnds[NumSrv++] = wParam;
	}
	else
	 PostMessage(wParam, WM_DDE_TERMINATE, hWnd, 0L);
     }
     break;

   case WM_DDE_TERMINATE:
     setTermDDE(wParam);
     break;

   case WM_DDE_DATA:
    /* we initialize only if we are listening */
     if (ddestatus & DDEListenResponse)  
      InitDDEVar(lParam,hWnd,wParam);
     break;

   case WM_PAINT:
     PaintIcon(hWnd);
     break;

   case WM_DESTROY:
     PostQuitMessage (0) ;
     AppDead = TRUE;
     break ;

   case WM_QUERYOPEN: 
     /*  if the app has not started yet (because it was loaded as 
        an ICON, we should start it up now, or else we must resume
     	it.  */
     if  (! AppStarted) {
      AppStarted = TRUE ;       /* start up the app for the first time */
      /* We allow closing the app anyway */
      /*  ModifyWinoldapMenu (hWnd) ; */
      /* now post a message to load the winoldap manager and execute it */
      PostMessage (hWnd,WM_WOA_START,NULL,(long) NULL) ;
      Yield () ; 		      /* let things settle down a bit */
     }   
     else
/*---------------------------------------------------------------------------;
; It's time to restart the old app. We need to reset a flag to say that the  ;
; ICON is being restored. However the WM_QUERYOPEN message might have come   ;
; directly bypassing the message queue, where as the flag we want to reset   ;
; is being monitored in a getmessage-dispathmessage loop. So we will post    ;
; a message here which will restart the flag rather than reseting it directly;
;---------------------------------------------------------------------------*/

      PostMessage (hWnd,WM_WOA_RESTART,NULL,(long) NULL) ;
      break ;

   case WM_WOA_START:

 /*------------------------------------------------------------------;
 ; now call the main assembly language routine which does the job of ;
 ; running the oldap and would return once the oldapp exits. Till    ;
 ; that point it will have control even when we switch back to       ;
 ; windows.							     ;
 ;------------------------------------------------------------------*/
      WoaForceClosed = 0 ;			/* Initialize */
#ifndef MINOLDAP
      if ((WoaError = GetListOfWindows(0)) != 0) {
        DisplayError(hWnd,WoaError);
	PostMessage(hWnd, WM_WOA_END, (WORD)WoaError, 0L);
	break;
      }
#endif
      ExpandEnviron(TickBuf, 30);
      /*
      DoEnvironmentSubst((LPSTR)TickBuf,30);
      DoEnvironmentSubst((LPSTR)pifInitialDir, 67);
      */
      AnsiUpper(pifInitialDir);
      AnsiToOem(TickBuf,TickBuf);
      if (GetAndSetDir(pifInitialDir) == -1)	{
	_C_DEL_XK_TASKS();
	DisplayError(hWnd,ER_BAD_INIT_DIR);
	PostMessage(hWnd,WM_WOA_END,(WORD)ER_BAD_INIT_DIR,0L);
	break;
      }
#ifndef MINOLDAP
      if (SetGrabberName() == -1) {
	_C_DEL_XK_TASKS();
	DisplayError(hWnd,ER_GRABBER_LOAD);
  	PostMessage(hWnd,WM_WOA_END,(WORD)ER_GRABBER_LOAD,0L);
  	break;
      }
     if (CallHookList(1) != 0) {
	_C_DEL_XK_TASKS();
	CallHookList(0);
	ErrorCode = ER_SWITCH_DISBLD1;
	PostMessage(hWnd, WM_WOA_ERROR, (WORD) ErrorCode, (DWORD) NULL);
	break;
     }
      GetColors(hWnd);
      /* get the hot key for this app */
      AppHotKey = DefWindowProc(hWnd,WM_GETHOTKEY,0,0L);
#endif

#ifdef DEBUG
	  wsprintf(debugmsg,"Winnewap: Adding title: %s",TickBuf);
	  DebugOut(debugmsg, (BYTE)lstrlen(debugmsg));
#endif
      _C_ADD_PROGRAM(TickBuf,lstrlen(TickBuf),ExecFileName,lstrlen(ExecFileName),0,2,hWnd,AppHotKey);
      GetCommandLine();		/* get the command line */
      ExpandEnviron(ParamBuf, 79);
      /*
      DoEnvironmentSubst((LPSTR)ParamBuf, 79);
      */
      if (CommandCom(ExecFileName,ParamBuf))
	      SetCommandFlag(); /* for Type Exit to close this Dos Prompt */
     _C_ADD_PARAMS(ParamBuf,lstrlen(ParamBuf));  
#ifndef MINOLDAP

      if (nextaction & SuspendOpenComm)
       SuspendOpenCommPorts(); 
      SetSwitchFlag();		/* set WoaHotKeyState */
      DisableOEMLayer();
      MakeDummyCall();		/* make get keyboard status call */
#else
	if (!ExitWindows((DWORD)WEC_MINOLDAP,0)) {
#ifdef	DEBUG
	   wsprintf(debugmsg,"Minoldap: Cannot exit windows");
	   DebugOut(debugmsg,lstrlen(debugmsg));
#endif
	   break;	
	}
#endif
#ifndef MINOLDAP
	/* @@@@ this huge piece of code that's really not reqd */
#ifdef	DEBUGG
	  wsprintf(debugmsg,"Winnewap: Back from switch");
	  DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif
	  EnableOEMLayer();		/* Enable OEM layer. */
	  if (nextaction & SuspendOpenComm) {
	   nextaction = nextaction - SuspendOpenComm;
	   ReactivateOpenCommPorts(); 
	  }
	  ResetWindowsDir(PreDosAppExecDir, PreDosAppExecDrive);
	  ProcessExitCode(hWnd);	/* Process ExitCode. */
	  CopyClipBoardData();
	  _C_DEL_XK_TASKS();
	  CallHookList(0);		/* switching back */
#ifdef	WINRUN
	  if (nextaction & 16) {
           nextaction = nextaction & 239;	/* mask off WINRUN */
	   StuffExitCode(ShellExecute(0,wxexe,wxcmdline,shcurntdir,wxnCmdShow ? 0:1));
	  }
#endif
          if ((Scratch_Handle != -1) && (Scratch_Handle != hWnd)) {
	     if (IsIconic(Scratch_Handle)) 
	       ShowWindow(Scratch_Handle, SW_SHOWNORMAL);
	     else 
	      SetWindowPos(Scratch_Handle,(WORD)0,(WORD)0, (WORD)0,(WORD)0, (WORD) 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
	  }
          break ;

	case WM_WOA_END:
	  AppDead = TRUE;
	  DestroyWindow(hWnd);
	  break ;							  

	case WM_WOA_RESTART:
	  if (checkwincom() != 0) {/*some other app is using comm port*/
	   if (LoadString(hGlobalInstance,IDS_COMM_NO_RESTART,TempBuf,MAXSTRING) != 0) 
            if (MessageBox(NULL,TempBuf,TickBuf,MB_ICONEXCLAMATION | MB_YESNO)!=IDYES)
	    break;
	    nextaction |= SuspendOpenComm;
	  }
     	  if (CallHookList(1) != 0) {
	     CallHookList(0);
	     ErrorCode = ER_SWITCH_DISBLD2;
	     PostMessage(hWnd, WM_WOA_ERROR, (WORD) ErrorCode, (DWORD) NULL);
	     break;
          }
	  GetListOfWindows(1);
	  GetColors(hWnd);
	  _C_ADD_PARAMS((char far *)NulParams,(BYTE)2);  
	  Get_Window_On_Top(hWnd);
	  SetSwitchFlag();		/* set WoaHotKeyState */
	  GetAndSetDir(pifInitialDir);
	  if (nextaction & SuspendOpenComm)
	   SuspendOpenCommPorts(); 
	  DisableOEMLayer();
	  MakeDummyCall();
	  EnableOEMLayer();
	  if (nextaction & SuspendOpenComm) {
	    nextaction = nextaction - SuspendOpenComm;
	    ReactivateOpenCommPorts(); 
	  }
	  ResetWindowsDir(PreDosAppExecDir, PreDosAppExecDrive);
	  ProcessExitCode(hWnd);	/* Process Exit codes. */
	  CopyClipBoardData();
	  CallHookList(0);
	  _C_DEL_XK_TASKS();
#ifdef	WINRUN
	  if (nextaction & 16) {
           nextaction = nextaction & 239;	/* mask off WINRUN */
	   StuffExitCode(ShellExecute(0,wxexe,wxcmdline,shcurntdir,wxnCmdShow ? 0:1));
	  }
#endif
          if ((Scratch_Handle != -1) && (Scratch_Handle != hWnd)) {
	     if (IsIconic(Scratch_Handle)) 
	       ShowWindow(Scratch_Handle, SW_SHOWNORMAL);
	     else 
	      SetWindowPos(Scratch_Handle, (WORD)0, (WORD)0,(WORD)0, (WORD)0,(WORD)0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
	  }
#ifdef	DEBUGG
	  wsprintf(debugmsg,"Winnewap: getting out");
	  DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif
	  break ;

	  case WM_QUERYENDSESSION:

	    /* session cannot be closed if old app is active, fail this 
	     if AppStarted is TRUE */

          if  (AppStarted)
              {
	          if (LoadString (hGlobalInstance,IDS_OLDAPP_EXIT_1,
		      (LPSTR) TempBuf,MAXSTRING))
		     MessageBox (hWnd,(LPSTR) TempBuf,(LPSTR) TickBuf,
                              MB_ICONEXCLAMATION) ;
                  return (0) ;
              }
          return (1) ;
	case WM_QUERYDRAGICON:
	    return myicon;

	/* @@@@ this huge piece of code that's really not reqd */
#endif /* !MINOLDAP */

	case WM_WOA_ERROR:

	    /* some other instance has wants to activate this instance with
	       an error code which is in wParam */
	  		
	  WoaError = wParam ;

	   /* The concept of unrecoverable errors is introduced */
	   /* If an unrecoverable error has occured call _C_FORCE_CLOSE */

	  DisplayError(hWnd,WoaError);
	  if ((WoaError == ER_WND_SWAP_OUT) && (AppActStarted  == TRUE))
	  	break;
	  if ((WoaError == ER_ASYNC_PENDING) && (AppActStarted  == TRUE))
	  	break;

	  if (WoaError != ER_SWITCH_DISBLD2)	{
		 _C_FORCE_CLOSE(hWnd);
	  	DelTempFile();
	  	PostMessage(hWnd,WM_WOA_END,(WORD)WoaError,(LONG)NULL);
	  }
	  break ;

	case WM_CLOSE:

	  /* If the old app is not dead & has been started, you may
	   * force close it (from TASKMAN). So findout if user really
	   * want's to close it. 
	  */

	  /* if the app hasn't been started WM_CLOSE has to allow this
	   * guy to close so we just send off the message to
	   * DefWindowProc.  
	  */

	  if (!AppStarted)
	     goto DefWndProc;

          if (!AppDead)
            {
                /* window cannot be closed if old app is active, fail this */
		if (LoadString (hGlobalInstance,IDS_OLDAPP_EXIT_2,
		     (LPSTR) TempBuf, MAXSTRING) && MessageBox (hWnd,
		     (LPSTR) TempBuf,(LPSTR) TickBuf, MB_ICONEXCLAMATION |
		     MB_OKCANCEL) == IDOK)
                {
                     
		     _C_FORCE_CLOSE(hWnd);
		     DelTempFile();
	 	     PostMessage(hWnd,WM_WOA_END,NULL ,(long) NULL);
		     AppDead = TRUE;		/* premature ? */
                     WoaForceClosed = 1 ;
                     return (1) ;
                }

                else 	{
			return (0) ;
		}
            }

	/* app is dead or has not been started, so let default proc
	 * destroy it 
	 */
	    break ;

	case WM_SYSCOMMAND:
			 
#ifndef MINOLDAP
	 /* update the state of the Paste menu item, enable or disabel */
	  UpdatePasteMenu () ;

	 /* if paste is requested, copy out the paste buffer and save 
	    it in a file */
	 if  (wParam == SC_PASTE)	
	   ProcessPasteRequest () ;
#endif
	 /* fall through to the default window proc */

         default:
DefWndProc:
               return DefWindowProc (hWnd, iMessage, wParam, lParam) ;
          
	  }
     return 0L ;
   
}

void AdjustInitialDir(dir)
char *dir;
{
 if (*dir) {
  while (*dir++);
  dir-=2;
  if ((*dir == '\\') && (*(dir - 1) != ':'))
   *dir = '\0';
 }
}

int NEAR PASCAL ExeInInitDir(filename)
LPSTR filename;
{
 int hfile;
 
 wsprintf(TempBuf,"%s\\%s",(LPSTR)pifInitialDir,(LPSTR) filename);
 if ((hfile = _lopen((LPSTR)TempBuf,OF_READ)) == -1)
  return(0);
 else {
  _lclose(hfile);
  lstrcpy(filename,TempBuf);
  return(1);
 }
}

#ifdef	BUGFOUND
/*---------------------------------------------------------------------------;
;  GetIconName:																				  ;
;                                                                            ;
; Gets upto three characters of the ICON name form the applications title and;
; then looks into the array for icon names for a matching name which has the ;
; same tick name and a tickcount not less than it's own. If the condition is ;
; met, it updates the tickcount to be one more.										  ;
;---------------------------------------------------------------------------*/

void GetIconName (pAppTitle)

char * pAppTitle ;							/* NULL terminated title of the app */

{
	 struct WOAglobals *s = &woaInstanceData ;
	 char *p ;
	 int i ;
	 int nNewApp = s->nNumApps ;

    /* intialize the tickcount for this app. (the last one in the list) */
	 s->LoadedIcons [nNewApp].nIconTickCount  = 
	 s->LoadedIcons [nNewApp].nIconNameLength = 0 ;

	 /* load upto 3 characters from the app name for the icon name and
	    zero terminate it */

	 p = s->LoadedIcons [nNewApp].szIconBasicName ;
    for (i = 0 ; i < BASICICONNAMELENGTH ; i++)
	     { 
		      if  (*pAppTitle == '.' || *pAppTitle == '\0')
				    *p++ = '\0' ;
				else
				    {
	                 *p++ = *pAppTitle++ ;
				        s->LoadedIcons [nNewApp].nIconNameLength++ ;
					 }
		  }

	 /* now update the tick count if another instance of the app has been loaded */
	 for (i = 0 ; i < nNewApp ; i++)
		  /* update tick count for matching names */
		  if (   (StringMatch (s->LoadedIcons[i].szIconBasicName, 
			                    s->LoadedIcons[nNewApp].szIconBasicName, 
			                    BASICICONNAMELENGTH))
				&& (s->LoadedIcons[i].nIconTickCount >=
				    s->LoadedIcons[nNewApp].nIconTickCount))

				s->LoadedIcons[nNewApp].nIconTickCount =
				s->LoadedIcons[i].nIconTickCount + 1 ;

	  /* now increment the number of apps for the next instance */
	  s->nNumApps += 1	;
}


/*---------------------------------------------------------------------------;
; StringMatch:																					  ;
;              given near pointers to two strings and the length of the      ;
;              strings, this routine returns TRUE if the strings match       ;
;              else it returns false.												     ;
;---------------------------------------------------------------------------*/

BOOL StringMatch (s,t,n)

char *s, *t ;
int  n ;

{
    for ( ; n > 0 ; n--)
	     if  (*s++ != *t++)
		      break ;
	 if  (n)
	     return (FALSE)  ;
	 else
	     return (TRUE) ;

}
#endif

#ifndef MINOLDAP
/*-------------------------------------------------------------------------;
; AddPasteOption:
; This routine enables the paste option.
;
;-------------------------------------------------------------------------*/

void AddPasteOption(hWnd)
HWND hWnd;
{
 hMenu = GetSystemMenu (hWnd,FALSE) ;
 LoadString (hGlobalInstance,IDS_PASTE_IN_MENU,(LPSTR) TempBuf,MAXSTRING) ;
 ChangeMenu (hMenu,SC_CLOSE,(LPSTR) TempBuf,SC_PASTE,MF_INSERT) ;
 ChangeMenu (hMenu,SC_CLOSE,0l,0,MF_INSERT) ;
}
/*--------------------------------------------------------------------------;
; ModifyWinoldapMenu:    					            ;
;	                                                                    ;
; This routine disables the 'CLOSE' option in the system menu 		    ;
;--------------------------------------------------------------------------*/

void ModifyWinoldapMenu (hWnd) 

HWND	hWnd ;
{
   /* now gray the CLOSE option and add the paste option to the menu */
   hMenu = GetSystemMenu (hWnd,FALSE) ;
   EnableMenuItem (hMenu,SC_CLOSE,MF_BYCOMMAND|MF_GRAYED) ;
}

/*---------------------------------------------------------------------------;
; UpdatePasteMenu:																			  ;
;																									  ;
; This routine enables or disables the paste menu item in the system menu de-;
; -pending on whether data in text format is available in the clipboard or   ;
; no.																								  ;
; 'Paste' will not be activated if data is not available in text format or   ;
; the 'modifies keyboard' pif bit is set.												  ;
;---------------------------------------------------------------------------*/

void UpdatePasteMenu ()

{
    if  ((IsClipboardFormatAvailable (CF_OEMTEXT) ||
	      IsClipboardFormatAvailable (CF_TEXT)) && AllowPaste ())
	     EnableMenuItem (hMenu,SC_PASTE,MF_ENABLED) ;
	 else
	     EnableMenuItem (hMenu,SC_PASTE,MF_GRAYED) ;

}
/*---------------------------------------------------------------------------;
; define some text strings for use by 'ProcessPasteRequest' routine.		     ;
;---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------;
; 	ProcessPasteRequest:													                 ;
;																									  ;
;  Gets data out of the clipboard in text format, and allocates a global     ;
;  buffer which is twice the size of the buffer and calls a routine to conve-;
;  -rt the data into key code,scan code sequence and saves the data in a file;
;  Should any error occur, an appropriate message box is put up, otherwise   ;
;  WoaIconic flag is reset to indicate that the old app should be reactivated;
;---------------------------------------------------------------------------*/

void ProcessPasteRequest ()

{
 HANDLE hPasteBuf1 ; 		/* block returned by clip board */
 HANDLE hPasteBuf2 ;		/* block to copy data out to */
 DWORD  dwPasteBufSize ;	/* size of the paste buffer */
 char huge *ptr1 ;	        /* pointer to first buffer */
 char huge *ptr2 ;      	/* pointer to the second buffer */
 char huge *ptr2save	;       /* save ptr2 here */
 DWORD i ;		        /* 'for' loop control variable */
 FARPROC lpfnOEMKeyScan ;	/* address of OEMKeyScan */
 HANDLE hKeyboardModule ;       /* handle to keyboard mosule */
 BYTE	bScanCode ;	        /* scan code for a character */

 /* open the clipboard , exit if it can't be opened */
 if  (!OpenClipboard (hWnd))  {
     PasteError (1) ;		   /* error # 1, open failure */
     goto ProcessPasteRequestRet ;
 }

 /* get the data out from the clip board, display error if failure */
 if  (!(hPasteBuf1 = GetClipboardData (CF_OEMTEXT)))
  if  (!(hPasteBuf1 = GetClipboardData (CF_TEXT))) {
         PasteError (2) ;	/* error # 1, no clipboard data */
	 goto ProcessPasteRequestRet ;
  }

 /* get the size of the paste buffer */
 dwPasteBufSize = GlobalSize (hPasteBuf1) ;

 /* allocate a global buffer of twice the size */
 if  (!(hPasteBuf2 = GlobalAlloc (GMEM_FIXED,2*dwPasteBufSize))) {
     PasteError (3) ;	      /* error # 2, no memory for buffer */
     goto ProcessPasteRequestRet ;
 }

 /* now translate each character into a scan code, key code sequence and
    store it in the second buffer */

 ptr1 = (char huge *) GlobalLock (hPasteBuf1) ;
 ptr2 = ptr2save = (char huge *) GlobalLock (hPasteBuf2) ;

 /* get the function address of OEMKeyScan */
 hKeyboardModule = GetModuleHandle ((LPSTR) szKeyboard ) ;
 lpfnOEMKeyScan = GetProcAddress (hKeyboardModule,(LPSTR) szOEMKeyScan) ;

 /* dwPasteBufSize is just the size of the segment, the end of the data is
    marked by a NULL character. */
 for (i = 0 ; i < dwPasteBufSize ; i++) {
  if  (!*ptr1) {
   dwPasteBufSize = i ;
   break ;
  }
  *ptr2++ = *ptr1 ;
  bScanCode = LOBYTE ((* lpfnOEMKeyScan) (*ptr1++)) ;

  /* if the scan code is returned as 0xff it should be turned into 0 */
  *ptr2++ = (bScanCode == 0xff) ? (char) 0x00 : (char) bScanCode ;
 }

 /* now save the data in a file */
 GetPasteFileName();  
 if  (!SavePasteBuffer (ptr2save,(DWORD)2*dwPasteBufSize)) 
     PasteError (4) ;		/* error # 3, save in a file fails */

 /* realese the buffers */

 GlobalUnlock (hPasteBuf1) ;
 GlobalUnlock (hPasteBuf2) ;
 GlobalFree (hPasteBuf2) ;

 /* restart the application by resetting WoaIconic */
 WoaIconic = 0 ;
 PostMessage (hWnd,WM_QUERYOPEN,NULL,(long) NULL) ;

ProcessPasteRequestRet:
	
 /* release clipboard for use by other applications */
 CloseClipboard () ;
}

/*---------------------------------------------------------------------------;
PasteError:																						  ;
;																									  ;
; Displays message box for probable paste error conditions defined above.    ;
;---------------------------------------------------------------------------*/

void PasteError (ErrorCode)

int ErrorCode ;								/* error number */

{

   int ec;

	switch (ErrorCode) /* should have made this easier to map! */

	{
		 case 1:   ec = IDS_PASTE_ERR_1;   break ;

		 case 2:   ec = IDS_PASTE_ERR_2;   break ;

		 case 3:   ec = IDS_PASTE_ERR_3;   break ;

		 case 4:   ec = IDS_PASTE_ERR_4;   break ;

		 default:
		 	  return ;
	}

	ec = LoadString(hGlobalInstance,ec,(LPSTR) TempBuf,MAXSTRING);

	MessageBox (hWnd,ec ? (LPSTR) TempBuf : (LPSTR) LowMemMsg,NULL,
	   MB_ICONEXCLAMATION) ;

}

#endif /* !MINOLDAP */


/*---------------------------------------------------------------------------;
; RetrieveParameters:		        				     ;
;									     ;
; parses the command line pointed to by lpzCmdLine and does the following:   ;
;  	. replaces the last LF by NULL and sets up pointers to the path      ;
;          name and the application name,			             ;
;       . copies the parameters to the command into the global ParamBuf      ;
;          filling in the first poistion in the buffer with a count and the  ;
;          next one with a space before copying in the rest of the params.   ;
;---------------------------------------------------------------------------*/

void RetrieveParameters (lpszBuffer)
LPSTR  lpszBuffer;	/* windows command line buffer */
{
 LPSTR p = lpszBuffer ;   	/* temp pointer for traversal */
 LPSTR t = (LPSTR) ParamBuf;	/* points to parameter buffer */
 int   count ;	   		/* number of characters in params */

 /* copy the parameters filling in the count in the first position */

 *t++ = 0;
 for (; *t++ = *p++; (*ParamBuf)++);

 /* back up over the null and append a carriage return */
 t-- ;
 *t = 0x0d ;

 /* now p points to the complete file name */
 lpFileName = p ;

 /* traverse forward, noting the position of the last '\', 
    till LF is reached */

 t = p ;
 while (*p != 0x0a)	{
#ifdef	DBCS
  if  (*p == '\\')
   t = AnsiNext(p);
  p = AnsiNext(p);
#else
  if  (*p == '\\')
   t = p+1 ;
  p++ ;
#endif
 }
	  
 /* t points to the actual application name and p to the LF */
 lpAppName = t ;

 /* turn the LF into NULL */
 *p = '\0' ;

}
/*--------------------------------------------------------------*/
/*---------------------------------------------------------------------------;
; handles errors returned by old app manager. The error codes are defined for;
; asm files in 'woaerr.inc'															     ;
;---------------------------------------------------------------------------*/

void DisplayError (hWnd,ErrorCode)

HWND hWnd ;
unsigned ErrorCode ;

{
	int ec;
	char size[3];
	
	switch (ErrorCode) /* should have made this easier to map */

	{

		 case ER_GRABBER_LOAD:	  ec = IDS_GRABBER_LOAD;  break;

		 case ER_NO_MEMORY:	  ec = IDS_NO_MEMORY;	  break;

		 case ER_RELOCATE:	  ec = IDS_RELOCATE;	  break;

		 case ER_LIST_SWAP:	  ec = IDS_LIST_SWAP;	  break ;

		 case ER_NO_LIST_MEMORY:  ec = IDS_NO_LIST_MEMORY; break;

		 case ER_WND_SWAP_OUT:	  ec = IDS_WND_SWAP_OUT;  break ;

		 case ER_APP_SWAP_OUT:	  ec = IDS_APP_SWAP_OUT;  break ;

		 case ER_APP_SWAP_IN:	  ec = IDS_APP_SWAP_IN;   break ;

		 case ER_LOW_MEMORY:	  ec = IDS_LOW_MEMORY;	  break ;

		 case ER_NO_XMS_DRV:	  ec = IDS_NO_XMS_DRV;	  break ;

		 case ER_LOW_XMS_MEM:	  ec = IDS_LOW_XMS_MEM;   break ;

		 case ER_WINOLDAP_ACTIVE: ec = IDS_WINOLDAP_ACTIVE; break;

		 case ER_BAD_INIT_DIR:    ec = IDS_BAD_INIT_DIR; break ;

		 case ER_NO_FREE_ENTRY:	  ec = IDS_NO_FREE_ENTRY; break;

		 case ER_SWITCH_DISBLD1:  ec = IDS_SWITCH_DISBLD1; break;

		 case ER_SWITCH_DISBLD2:  ec = IDS_SWITCH_DISBLD2; break;

		 case ER_EXEC_FAIL_02:	  ec = IDS_EXEC_FAIL_02; break;

		 case ER_EXEC_FAIL_03:	  ec = IDS_EXEC_FAIL_03; break;

		 case ER_EXEC_FAIL_05:	  ec = IDS_EXEC_FAIL_05; break;

		 case ER_EXEC_FAIL_08:	  ec = IDS_EXEC_FAIL_08; break;

		 case ER_EXEC_FAIL_0A:	  ec = IDS_EXEC_FAIL_0A; break;

		 case ER_EXEC_FAIL_0B:	  ec = IDS_EXEC_FAIL_0B; break;

		 case ER_EXEC_FAIL_XX:	  ec = IDS_EXEC_FAIL_XX; break;

		 case ER_ASYNC_PENDING:	  ec = IDS_ASYNC_PENDING; break;
		 
		 default:
		 	  return ;

	}

	ec = LoadString (hGlobalInstance,ec,(LPSTR) TempBuf,MAXSTRING) ;
	/* now is the time to modify TempBuf if ErrorCode is
	   ER_WND_SWAP_OUT */
	if (ErrorCode == ER_WND_SWAP_OUT)
	  ModifyTempBuf(TempBuf);	
  	MessageBox (hWnd,ec ? (LPSTR) TempBuf : (LPSTR) LowMemMsg,
	              (LPSTR) TickBuf,MB_ICONEXCLAMATION) ;
	if (ErrorCode == ER_ASYNC_PENDING) { 
	 ec = GetPrivateProfileInt((LPSTR)szStandard,(LPSTR)szNetheap,0,(LPSTR)sysini);
	 wsprintf(size,"%d",ec+2);
	 WritePrivateProfileString((LPSTR)szStandard,(LPSTR)szNetheap,(LPSTR)size,(LPSTR)sysini);
	}
}

int SetGrabberName()
{
	
 GetPrivateProfileString((LPSTR)boot,(LPSTR)szgrabber,(LPSTR)DefGrabber,(LPSTR)GrabberName,80,(LPSTR)sysini);
 if (!GetCompletePathName((LPSTR)GrabberName))
   return(-1);
 CopyGrbName();
 return(0); 
}

/* ----------------------------------------------------------------*/
/* ModifyTempBuf: modifies buf so that info about the swapdisks and
   desired swap space is given to the user.
*/

void ModifyTempBuf(buf)
char *buf;
{
#ifdef	DBCS
 while (*buf != 'X') buf= AnsiNext(buf);
#else
 while (*buf++ != 'X');
 buf--;
#endif
 AnsiUpper((LPSTR)SwapPath1);
 AnsiUpper((LPSTR)SwapPath2);
 *buf = ' ';
 buf+=14;
 if (*SwapPath1 != *SwapPath2) {
  wsprintf(buf,"%c %s %c",*SwapPath1,(char far *) ORStr, *SwapPath2);
  buf = buf + lstrlen(buf);
  *buf = ' ';
 }
 else { /* both are same */
  buf +=6;
  *buf = *SwapPath1; 
 }

#ifdef	DBCS
 while (*buf != ':') buf = AnsiNext(buf);
 buf = AnsiNext(AnsiNext(buf));
#else
 while (*buf++ != ':');
 buf++;
#endif
 wsprintf(buf,"%d K", MinDiskSpaceReq);
 buf=buf+lstrlen(buf);
 *buf = ' ';
}

/*------------------------------------------------------------*/
/*

void DeleteTempFile()

   deletes file such as swappath<concat>~woaC_SwitcherID<concat>Dosappnumber.

*/

void DelTempFile()

{
   int	handle;
   BYTE Correct_ID;

   Correct_ID = C_SwitcherID * 16;
   CopyStrNums(PrintScreenFileName,SwapPath1,WoaPrefix,Correct_ID,DosAppNumber);
   AnsiLower((LPSTR) PrintScreenFileName);
   FarSetNormalAttributes((char far *)PrintScreenFileName);
   if ((handle = FarOpnFile(PrintScreenFileName,(BYTE)0)) == -1)	{
	CopyStrNums(PrintScreenFileName,SwapPath2,WoaPrefix,Correct_ID,DosAppNumber);
        FarSetNormalAttributes((char far *)PrintScreenFileName);
	handle = FarOpnFile(PrintScreenFileName,(BYTE)0);
   }
   if (handle != -1)	{
	FarCloseFile(handle);
	FarDeleteFile((char far *)PrintScreenFileName);
   }
   else	{
#ifdef	DEBUGG
	  wsprintf(debugmsg,"DelTempFile: %s : error %d",(char far *) PrintScreenFileName,handle);
	  DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif	     	
   }
}

void CopyStrNums(str1,str2,str3,num1,num2)
char *str1,*str2,*str3;
BYTE num1,num2;
{
	char	temp[11];

	lstrcpy(str1,str2);
	lstrcat(str1,str3);
	if (num2 > 15)
	 wsprintf(temp,"%2x%2x%s",num1,num2,(char far *)tempstr);
	else
	 wsprintf(temp,"%2x%1x%1x%s",num1,0,num2,(char far *)tempstr);
	lstrcat(str1,temp);
}

/*
int	GetPrintFileName()
	returnvalue:
		= 0	if printfile doesn't exist
		= 1	if it does. Also PrintFileName is properly set
*/
int NEAR PASCAL GetPrintFileName()
{
 int	handle;

 wsprintf(PrintScreenFileName,"%s%s%s",(char far *)SwapPath2,(char far *)WoaPrefix,(char far *)PrSFSuffix);
 if ((handle = FarOpnFile(PrintScreenFileName,0)) == -1)
 	return(0);
 FarCloseFile(handle);
 return(1);
}

#ifndef MINOLDAP
/* void GetPasteFileName() */

void NEAR PASCAL GetPasteFileName()
{
 wsprintf(PasteFileName,"%s%s%s",(char far *)SwapPath2,(char far *)WoaPrefix,(char far *)PaSFSuffix);
}
#endif /* !MINOLDAP */

WORD ProcessExitCode(hWnd)
WORD hWnd;
{
	unsigned ErrorCode;

	if (highheapsel != 0)
	 GlobalFree(highheapsel);

	/* first find out what happened */

	Task_Finished();

	if (Send_To != -1) {	/* App exited */
	  PostMessage(Send_To,WM_WOA_END,AppExitCode ,(long) NULL);
 	  CtrlEscPressed  = FALSE;
 	  Scratch_Handle = -1;	/* the top means nothing */
 	}
	else {
	 /* No task has finished execution, we have 
	    look for error codes for some app
	 */
	 if (CtrlEscPressed)	{ /* CTRL +ESC */
		CtrlEscPressed = FALSE;
		PostMessage(hWnd, WM_SYSCOMMAND, SC_TASKLIST, 0L);
		Scratch_Handle = -1;	/* the top means nothing */
		return((WORD)0);
	 }
#ifdef WINRUN
	 if (nextaction & 16) { /* Win RUN */
	        Scratch_Handle = - 1;
	        return((WORD)0);
	 }
#endif
	 if ((Send_Error == -1) || (!Started_App(hWnd)))	{
	    /* don't know whom to send error, current app not started. */
	    /* must be our app. */
	    Send_Error = hWnd;	
	    if (ErrorType == ER_SUSPEND_FAILS)	{/* couldn't start app. */
#ifdef	DEBUGG
	  wsprintf(debugmsg,"Values: Send_error %d,Errotype = %d,started = %d",Send_Error,ErrorType,AppActStarted);
	  DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif	     	
	     if (!AppActStarted)
		ErrorType = ER_SWITCH_DISBLD1;
	     else
		ErrorType = ER_SWITCH_DISBLD2;
	    }
	 }
	 else	{
	    AppActStarted = TRUE;	/* app started */
	 }
	 if (ErrorType != 0)	{

	 /* there is some error */

	 ErrorCode = ErrorType;

	 /* ER_EXEC_FAILS is rather generic, be more specific. */

	 if (ErrorType == ER_EXEC_FAILS)	{

	   switch(ErrorSubType)	{
		case 2: ErrorCode = ER_EXEC_FAIL_02; break;

		case 3: ErrorCode = ER_EXEC_FAIL_03; break;

		case 5: ErrorCode = ER_EXEC_FAIL_05; break;

		case 8: ErrorCode = ER_EXEC_FAIL_08; break;

		case 10: ErrorCode = ER_EXEC_FAIL_0A; break;

		case 11: ErrorCode = ER_EXEC_FAIL_0B; break;

		default: ErrorCode = ER_EXEC_FAIL_XX; break;
	   }
	 }
	 /* There was an error, top means nothing */
	 Scratch_Handle = -1;
#ifdef	DEBUGG
	  wsprintf(debugmsg,"Sending error code %d",ErrorCode);
	  DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif	     	
	 if ((Send_Error == 0) && (ErrorCode == ER_ASYNC_PENDING))
	  Send_Error = hWnd;
 	 PostMessage(Send_Error,WM_WOA_ERROR,(WORD) ErrorCode,(long) NULL);
	 return((WORD) 1);
	}
	}
return((WORD) 0);
}

/* FlushDDEMessage:
	Peeks for dde messages
*/
void FlushDDEMessage()
{
  if (PeekMessage(&msg,GlobalhWnd,WM_DDE_FIRST,WM_DDE_LAST,PM_REMOVE) != 0) {
	  TranslateMessage(&msg);
	  DispatchMessage(&msg);
  }
  Yield();
}

/* ShellDDE:

	Makes an attempt to converse with the shell to find out icon,
	title, Hotkey.
*/


WORD ShellDDE(hWnd,thisInstance)
HWND	hWnd;
HANDLE  thisInstance;
{
	int	i;
	DWORD	abc = 0;
	DWORD	IcItem = 0,TtItem = 0,WdItem = 0;

	/* Initialize */

	hAtomSrv = hAtomTop = hAtomIcItem = hAtomTtItem = hAtomWdItem = 0;

	for(i=0;i<MAX_DDESERV;i++);
	 DDESrvHnds[i] = 0;	

	/* If we cannot add the atom for server, we should use defaults. */

	hAtomSrv    = GlobalAddAtom((LPSTR) DDESrvNm);
 	hAtomTop    = GlobalAddAtom((LPSTR) DDETopic);
	hAtomIcItem = GlobalAddAtom((LPSTR) DDEIcItem);
	hAtomTtItem = GlobalAddAtom((LPSTR) DDETtItem);
	hAtomWdItem = GlobalAddAtom((LPSTR) DDEWdItem);

	if ((hAtomSrv == 0) || (hAtomTop == 0) || (hAtomIcItem == 0) || (hAtomTtItem == 0) || (hAtomWdItem == 0)) {
	  myicon = LoadIcon (thisInstance, MAKEINTRESOURCE(1)) ; 
	}
	else {	   
	 abc = (DWORD) hAtomTop;
	 abc = abc << 16;
	 abc = abc + (DWORD) hAtomSrv;
	 ddestatus = DDEListenResponder;
#ifdef DEBUGDDE
	wsprintf(debugmsg,"DDE: BroadCast WM_DDE_INITIATE\n");
  	DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif	 
	 SendMessage(-1, WM_DDE_INITIATE, hWnd, abc);

	/* We have to allow the shells to respond. We will not 
	   listen to any DDE servers after a yield */

	 Yield();		// allow to settle 
	 ddestatus = 0;		/* stop listening to responders */
#ifdef DEBUGDDE
	wsprintf(debugmsg,"DDE: Stop Listening to new responders\n"); 
  	DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif	 	 
	 if (NumSrv == 0)
	  myicon = LoadIcon (thisInstance, MAKEINTRESOURCE(1)) ; 
	 else	{
	  IcItem = (DWORD) hAtomIcItem;
	  IcItem = (IcItem << 16) + (DWORD) thisInstance;
	  TtItem = (DWORD) hAtomTtItem;
	  TtItem = (TtItem << 16) + (DWORD) thisInstance;
	  WdItem = (DWORD) hAtomWdItem;
	  WdItem = (WdItem << 16) + (DWORD) thisInstance;
	  ddestatus = DDEListenResponse;
	  for(i=0;i<NumSrv;i++)	{
	   PostMessage(DDESrvHnds[i],WM_DDE_REQUEST,GlobalhWnd,IcItem);
	   PostMessage(DDESrvHnds[i],WM_DDE_REQUEST,GlobalhWnd,TtItem);
	   PostMessage(DDESrvHnds[i],WM_DDE_REQUEST,GlobalhWnd,WdItem);
	   Yield();  		
	  } 
	 }
	}
return(0);
}

void InitDDEVar(lParam,hWnd,wParam)
DWORD lParam;
HWND  hWnd;
WORD  wParam;
{
    struct hDataICON far *LckIco;
    struct hDataWkDir far *LckDir;
    struct hDataTitle far *LckTitle;

    WORD Flags = 0;

	if (HIWORD(lParam) == hAtomIcItem) {	//responder for icon
	 if (LOWORD(lParam) > DATATHRESHOLD){ // data is avail
	  if ((LckIco = (struct hDataICON far *) GlobalLock(LOWORD(lParam))) != NULL) {

	   if (HIWORD(LckIco->hDlpANDBits) == 0) {
		LckIco->hDlpANDBits = (DWORD)LckIco->hDlpANDBits + (DWORD)LckIco;
	   }
	   if (HIWORD(LckIco->hDlpXORBits) == 0) {
		LckIco->hDlpXORBits = (DWORD)LckIco->hDlpXORBits + (DWORD)LckIco;
	   }
	   if ((myicon = CreateIcon(hGlobalInstance,LckIco->hDnWidth,LckIco->hDnHeight,LckIco->hDnPlanes,LckIco->hDnBitsPixel,(LPSTR)LckIco->hDlpANDBits,(LPSTR)LckIco->hDlpXORBits)) != NULL) {
#ifdef DEBUGDDE
	wsprintf(debugmsg,"DDE: received ICON\n"); 
  	DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif	 	 
		ddestatus = ddestatus | DDEIconReceived;
		InvalidateRect(hWnd,NULL,TRUE);
	   }
	   Flags = LckIco->hDFlags;
	   GlobalUnlock(LOWORD(lParam));
	  }
	 }	
	}
	if (HIWORD(lParam) == hAtomTtItem) {	//responder for title
	 if (LOWORD(lParam) > DATATHRESHOLD){   //data is available
	  if ((LckTitle = (struct hDataTitle far *) GlobalLock(LOWORD(lParam))) != NULL) {
	   if (LckTitle->hDTtlTxt != '\0') {
	    mystrncpy(TickBuf,&(LckTitle->hDTtlTxt),30);
	    TickBuf[30] = '\0';
	    }
#ifdef DEBUGDDE
	wsprintf(debugmsg,"DDE: Received Text\n"); 
  	DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif	 	 
	   ddestatus = ddestatus | DDETextReceived;
	   SetWindowText(hWnd,TickBuf);
	   Flags = LckTitle->hDFlags;	
	   GlobalUnlock(LOWORD(lParam));
	  }
	 }	
	}
	if (HIWORD(lParam) == hAtomWdItem) {	//responder for title
	 if (LOWORD(lParam) > DATATHRESHOLD){   //data is available
	  if ((LckDir = (struct hDataWkDir far *) GlobalLock(LOWORD(lParam))) != NULL) {
	   if (LckDir->hDWkDir != '\0') {	
	    ddestatus = ddestatus | DDEDirReceived;
	    mystrncpy(pifInitialDir,&(LckDir->hDWkDir),67);
	    pifInitialDir[67] = '\0';
	   }
	   Flags = LckDir->hDFlags;
	   GlobalUnlock(LOWORD(lParam));
	  }
	 }	
	}
	if (Flags & fRelease)
	 GlobalFree(LOWORD(lParam));	
	if (Flags & fAckReq) {
	 lParam = (lParam >> 16) << 16;
	 PostMessage(wParam, WM_DDE_ACK, hWnd, lParam);
	}
}

void PostTermMessage()
{
	int	i;
	for (i = 0; i< NumSrv; i++)
	  if (DDESrvHnds[i] != 0)
	    PostMessage(DDESrvHnds[i],WM_DDE_TERMINATE,GlobalhWnd,0L);
}

void setTermDDE(wParam)
WORD wParam;
{
	int i = 0;
	for(;i<NumSrv;i++)
	 if (DDESrvHnds[i] == wParam)	{
	  DDESrvHnds[i] = 0;
	  break;
	 }

}

void mystrncpy(s1,s2,len)
char far *s1;
char far *s2;
int	len;
{
	for(;(len-- > 0) && (*s1++ = *s2++);)
	*s1 = '\0';		// if we run out of len.
}

#ifndef MINOLDAP
void GetColors(hWnd)
HWND hWnd;
{
 HDC	hDC;
 char	*SwitcherColorPtr = SwitcherColor;
 
 hDC = GetDC (hWnd) ;
 *SwitcherColorPtr++ = 
   TranslateColor (GetNearestColor(hDC,GetSysColor(COLOR_BACKGROUND)),0);
 *SwitcherColorPtr++ = 
   TranslateColor (GetNearestColor(hDC,GetSysColor(COLOR_CAPTIONTEXT)),1);
 *SwitcherColorPtr++ = 
   TranslateColor (GetNearestColor(hDC,GetSysColor(COLOR_ACTIVECAPTION)),0);
 ReleaseDC (hWnd,hDC) ;

}
#endif /* ! MINOLDAP */

int PaintIcon(hWnd)
HWND hWnd;
{
	HDC		hDC;
	PAINTSTRUCT 	ps;

	if (ddestatus & DDEListenResponse) {
	 ddestatus = ddestatus - DDEListenResponse;
#ifdef DEBUGDDE
	wsprintf(debugmsg,"DDE: Stop Listening to response\n"); 
  	DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif
	 PostTermMessage();
	}
	if (!(ddestatus & DDETextReceived)) {
	 SetWindowText(hWnd,pifTitle);
	 ddestatus = ddestatus | DDETextReceived;
	}
	if (myicon == NULL)
	 myicon = LoadIcon (hGlobalInstance, MAKEINTRESOURCE(1)) ; 
	hDC = BeginPaint(hWnd, &ps);
	DefWindowProc(hWnd, WM_ICONERASEBKGND,hDC,0);
	DrawIcon(hDC,0,0,myicon);
	EndPaint(hWnd, &ps);
	return(0);
}

void ResetWindowsDir(dir, drive)
char *dir;
int drive;
{
	_chdrive(drive);
	chdir(dir);
}

LPSTR FixExecFileName()
{
#ifdef	DBCS
 if ((!IsDBCSLeadByte(ExecFileName[0])) && (ExecFileName[1] == ':'))
#else	
 if (ExecFileName[1] == ':')
#endif
  return((LPSTR) ExecFileName);
 Drive[0] = (char) _getdrive() + 'A' - 1;
 Drive[1] = ':';
 lstrcpy(Drive+2,ExecFileName);
 return((LPSTR) Drive);
}

int GetAndSetDir(pidir)
char *pidir;
{
	int	result;
	char	DosAppDrive;

	PreDosAppExecDrive = _getdrive();
	getcwd(PreDosAppExecDir, 67);	/* save current directory */
	if (*pidir == 0)
	 return(0);			/* no need to set */
#ifdef	DBCS
	if ((!IsDBCSLeadByte(*pidir)) && (*(pidir+1) == ':')) {
#else
	if (*(pidir+1) == ':')	{	/* drive specified */
#endif
	 DosAppDrive = *pidir;
	 DosAppDrive -= 'A';		/* convert  to num */
	 DosAppDrive++;			/* Proper base */
	 if (_chdrive((int)DosAppDrive))
	  return(-1);
	 if (*(pidir+2)) {	 /* directory specified */
	  if (chdir(pidir+2)) {
	   _chdrive(PreDosAppExecDrive);
	   return(-1);
	  }
	 }
	 else			/* default directory */
	  return(0); 
	}
 	if (chdir(pidir)) {
	 _chdrive(PreDosAppExecDrive);
	 return(-1);
	}
#ifdef DEBUGG
	wsprintf(debugmsg,"Changed drive,directory to %d, %s",DosAppDrive,(char far *)pifInitialDir);
  	DebugOut((char far *)debugmsg, (BYTE)lstrlen((char far *)debugmsg));
#endif	 
	return(0);	  
}

BOOL IsCommandCom(exename)
LPSTR exename;
{
	if (lstrcmpi(exename,shell) != 0)
	 return(FALSE);
	return(TRUE);
}

BOOL NoSlashE(params)
LPSTR params;
{
 BYTE i;
 i = *params;
 if ((i + 9) >  80)
  return(FALSE);			/* no space for commenv */
 for (params++;i>0;i--) 
  if (*params++ == '\/')
   if ((*params == 'e') || (*params == 'E'))
    return(FALSE);
 return(TRUE);
}

BOOL CommandCom(exename, params)
LPSTR exename, params;
{
	LPSTR p,q,r;
	
	char	save;
	BYTE	paramlen;
	int	envsize,len;
	char	tparams[10];

#ifdef	DBCS
	p = AnsiPrev(exename,exename + lstrlen(exename));
	while (p!=exename && *p != '\\') p=AnsiPrev(exename,p);
	if (p != exename)
	 p = AnsiNext(p);	/* start of command */
#else
	p = exename + lstrlen(exename) - 1;
	while (p!=exename && *p != '\\') p--;
	if (p!= exename)
	 p++;
#endif
	if (lstrcmpi(p, shell) != 0)
	 return(FALSE);
	if (NoSlashE(params)) {
	envsize = GetPrivateProfileInt(nonWindowsApp, commenvsize, 0, (LPSTR)sysini);
	if (envsize != 0)	{
	 wsprintf(tparams,"/e:%d ", envsize);
	 len=lstrlen((char far *)tparams);
#ifdef	DBCS
	 p = AnsiNext(params+*params);	/* points to start of reverse copy */
	 if (p == params) p++;		/* if *params == NULL advance by 1? */
#else
	 p = params + *params + 1;
#endif
	 q = p + len;			/* end of copy area */
	 while (p > params)
	   *q-- = *p--;			/* copy */
	 p = tparams + len - 1;		/* point to end. */
	 while (p >= tparams)
	   *q-- = *p--;  
	 *params = *params + len;
	}
	}
	/* it is command.com, now we look for /c in parameters */
#ifdef	DBCS
	for (p = params; *p; p = AnsiNext(p)) {
	 /* search for / */
	 while (*p && *p != '\/') p = AnsiNext(p);
	 if (*p) {
	   p=AnsiNext(p);	/* is this c */
	   if ((*p == 'c') || (*p == 'C'))
	    return(FALSE);
	   p=AnsiPrev(params,p); 
	 }
	 else
	  break;
#else
	for (p = params; *p; p++) {
	 /* search for / */
	 while (*p && *p != '\/') p++;
	 if (*p) {
	   p++;
	   if ((*p == 'c') || (*p == 'C'))	/* is this c */
	    return(FALSE);
	   p--;
	 }
	 else
	  break;
#endif
	}
	return(TRUE);
}

void NEAR PASCAL ZeroOutBelow1MB()
{
	int	numAllocatedHandles;
	WORD	ListHandles[10];
	DWORD	num_bytes;
	int	i;
	DWORD	tHandle;

	num_bytes = 64000;
	numAllocatedHandles = 0;

	for(i=0;i<9;i++)	{
	  tHandle = GlobalDosAlloc(num_bytes);
	  if (tHandle != NULL) {
	     ListHandles[numAllocatedHandles] = (int) tHandle;
	     numAllocatedHandles++;
	     ZeroOutBlock((int)tHandle,(int) num_bytes);
	     num_bytes = num_bytes *2;	
	  }
	  num_bytes = num_bytes / 2;
	}
	for (i=0;i<numAllocatedHandles;i++)	{
	 GlobalDosFree(ListHandles[i]);
	}

}

void GetSysIniData()
{
	int	asyncsw;
	asyncsw =  GetPrivateProfileInt(nonWindowsApp, netasyncSwitch, 0, (LPSTR)sysini);
	if (asyncsw == 1)
	 SysIniFlags = SysIniFlags | ASYNCSWITCHOK;	 
}

void NEAR PASCAL Ctryoptimize()
{
	WORD	hwnd[10];
	int	i=0;
	DWORD	size;
	DWORD	desiredsize;

	highheapsel = 0;
	xmsoptsize = ShouldXmsOpt();	/*find out size of largest XMS user*/
	if (!emm386) {
	 desiredsize = 16 * (DWORD)lowheapsize + 1000;
	 highheapsel = GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT,desiredsize);
	 if (highheapsel == 0)	{
	  size = GlobalCompact(0);	/* compact, get free mem */
	  if (size >= desiredsize)
	   highheapsel = GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT,desiredsize);
	 } 
	}
	GetSelBaseAndCopy(highheapsel);
	if (xmsoptsize != 0)  {
	 for(i=0;(size > 256) && i<10;i++)	{
	  size = GlobalCompact(0);
	  hwnd[i]=GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, size);
	 }
	 for(i--;i>=0;i--)
	  GlobalFree(hwnd[i]);
	}
	if (highheapsel == 0)
         ZeroOutBelow1MB();
}

/* Don't worry about DBCS from here */
/* buf is the DOS environment, form :
	var1=val1\0var2=val2\0\0
   SearchInBuffer returns the ptr to the value if var exists in environment
   else, returns NULL.
*/

LPSTR SearchInBuffer(buf, str)
LPSTR buf, str;
{
	LPSTR p,q,r;
	int   len;

	for(p=buf;*p;p++) {
	 q=p;
	 while (*q++ != '=');	/* search for = */
	 q--;
	 *q = '\0';
	 if (!lstrcmpi(str,p)) {	/* same strings */
	  *q = '=';			/* replace */	  
	  q++;
	  return(q);
	 }	 
	 *q = '=';			/* replace */
	 for(;*q;q++);
	 p=q;
	}
	return((LPSTR)NULL);	
}

void ExpandEnviron(src,len)
LPSTR src;
int   len;
{
	char buffer[256];
	LPSTR p,q,r,env,s;

	env = GetDOSEnvironment();
	/* loop till either end of str or len == 0 */
	for (p=src,q=(LPSTR)buffer;(*p) && (len > 0);p++,q++)	{
	 if (*p != '%') {
	  *q = *p;
	  len--;			/* copied one char */
	  continue;
	 }
	 for (s=p+1 ; *s  ; s++)		/* is there corresponding % */
	  if (*s == '%')
	   break;
	 if (*s) {			/* yes */
	  *s = '\0';			/* NULL terminate */
	  r = SearchInBuffer(env, p+1);	/* search for the string */	 
	  if (r) {			/* found string, copy it at q */
	   while ((*q++ = *r++) && (len-- > 0));
	   q-=2;			/* go back */
	   p = s;			/* skip string */
	  }
	  else {			/* couldn't find it */
	   *s = '%';			/* replace original */
	   *q++= *p++;			/* copy first % */
	   len--;			
	   for(;(*p != '%') && (len > 0); *q++ = *p++,len--); /* copy str */
	   p--;q--;
	  }
	 }
	 else	{			/* No matching %, copy and break */
	  while ((*q++ = *p++) && (len-- > 0));
	  break;
	 }
	}	 
	*q = '\0';
	q= buffer; p = src;
	/* *(q+len) = '\0'; */ 
	while (*p++ = *q++);		/* copy */
}
#define IE_OPEN -2

char CommPortName[]="COM1";
WORD IsCommOpen()
{
  register int i;

  if ((i =OpenComm(CommPortName,0,0)) >= 0)  /* successful open */
   CloseComm(i);
  if (i	== IE_OPEN)
   return(1);
  return(0);
}

WORD CheckWinCom()
{
  int i;
  WORD j = 0;
  CommPortName[3]='1';
  for (i = 1; (i<=4)&&(j==0);CommPortName[3]='1'+i++)
   j= j + IsCommOpen();
  return(j);
}
