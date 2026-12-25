/*---------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------;
; GetListOfWindows:																		     ;
;																									  ;
; This module builds up information about all visible and enabled windows    ;
; in the system. If such a segment is already existing, it would rebuild     ;
; it from scratch, but will maintain the same handle to the segment.         ;
;							                                                        ;
; History:	                                                                 ;
;           Tue June-20-1989   -by-   Amit Chatterjee [amitc]                ;
;           Created.	(Added the History legend)								        ;
;---------------------------------------------------------------------------*/

/*	INCLUDE Files 					*/

# include <windows.h>
# include <woaerr.inc>
# include <woaids.inc>

/*	Constant declarations 				*/
 
#define	MAX_NUM_PROGRAMS	16
#define	MAX_TITLE	31
#define MAX_PROGRAM_LENGTH	80

/*	Varibles declared elsewhere			*/
#ifdef	DEBUG
char	debugmsg[256];
#endif
extern	char	szKeyboard[];		/* keyboard string 		*/
extern	char	szOEMKeyScan[];		/* oemkeyscan string 		*/
extern  HWND	hWnd ;			/* handle of this instance 	*/
extern  BOOL	AppStarted ;		/* app started or not 		*/
extern	char	TempBuf[];

struct WinInfo	{

	DWORD	HotKey;			  	  /* Hotkey		     */
	BYTE	WinApp;				  /* whether Windows app     */ 
	WORD	WinHwnd;			  /* the window handle.	     */
	char	App_Name[MAX_PROGRAM_LENGTH];     /* name of pgm.	     */
	char	App_Title[MAX_TITLE];	  	  /* title in switcher screen*/
};


/*	variables 					*/

struct WinInfo	Pgm_List[MAX_NUM_PROGRAMS];
int  num_pgms,num_wpgms;
int  shell_active = 0;				/* should activate shell ? */
int  index = 0;	
extern	HANDLE hGlobalInstance;

/* declare any local functions called by this routine */

/* declare WINDOWS function calls			*/

BOOL FAR PASCAL IsWinoldapTask (HWND);		/* Imported from KERNEL */


/* declare functions defined in newutils.asm 		*/

WORD NEAR PASCAL IsWindowFresh(WORD hWindow);
#ifdef DEBUG
void NEAR PASCAL DebugOut(char far *s, BYTE strlen);
#endif
void NEAR PASCAL _C_ADD_ALL_ENTRIES(void);	/* adds all entries */
WORD NEAR PASCAL _C_GET_LIST_LENGTH(void);	/* get list length */
void NEAR PASCAL ReorderTaskList(void);
void NEAR PASCAL int3(void);

/*-----------------------------------------------------------------------*/
 		
#ifndef MINOLDAP
WORD FAR PASCAL GetListOfWindows (restart) 
int	restart;
{

 HANDLE 	hNextWnd,tempWnd;
 int		gbdata;
  
 shell_active = num_pgms = num_wpgms = index = 0;

 /* get the list length */

  num_pgms = _C_GET_LIST_LENGTH();	 
  num_pgms++;			/* take care of base ff */

#ifdef DEBUGG
	wsprintf(debugmsg,"NewwList: Number of switcher entries: %d",num_pgms);
	DebugOut(debugmsg,lstrlen((char far *)debugmsg));
#endif
 if (num_pgms == MAX_NUM_PROGRAMS) 
	return(ER_NO_FREE_ENTRY);

 /* 
	we should fill only MAX_NUM_PROGRAM - num_pgms - 1
    	window entries in the switcher. 
    	If there are more windows, they will be given the title 
		...more windows apps...
    	In this case, the shell entry in the switcher
    	will be used as a dummy entry. 
 */
 num_wpgms = MAX_NUM_PROGRAMS - num_pgms;
 if (restart == 0)	/* for restart, we don't need to do this */
  num_wpgms--;
 #ifdef DEBUGG
	wsprintf(debugmsg,"NewwList: Maximum windows entries: %d",num_wpgms);
	DebugOut(debugmsg,lstrlen((char far *)debugmsg));
#endif
 
 /* get into a loop, processing all window handles */

for (hNextWnd = GetNextQueueWindow (hWnd,1); 
	 hNextWnd != hWnd ;
	 hNextWnd = GetNextQueueWindow (hNextWnd,1))
 {
	 /* If this is an oldapp and it has been added already to 
            the switcher's task list, then only hot key must have
            undergone a change */

    if  ((IsWinoldapTask (GetWindowTask(hNextWnd))) && (!IsWindowFresh(hNextWnd)) )	{

     Pgm_List[index].HotKey  = SendMessage (hNextWnd,WM_GETHOTKEY,0,0L);
     Pgm_List[index].WinApp  = 0;
     Pgm_List[index].WinHwnd = hNextWnd;
     index++;	
#ifdef	DEBUGG
	wsprintf(debugmsg,"Newwlist: Oldapp's info modified");
	DebugOut(debugmsg,lstrlen((char far *)debugmsg));
#endif
     continue;

    }

    if (shell_active == 1)
	continue;

    /* this is a windows app, we can add this entry if 
       num_wpgms is not zero. If num_wpgms is zero, we set 
       shell_active to 1.
    */

    if (num_wpgms == 0)	{
	shell_active = 1;	/* we have to activate the shell entry. */
	LoadString (hGlobalInstance,IDS_MORE_WIN_APPS,(LPSTR)TempBuf,30);
	AnsiToOem(TempBuf,TempBuf);
#ifdef	DEBUGG
	wsprintf(debugmsg,"Newwlist: setting ... More Windows ...");
	DebugOut(debugmsg,lstrlen((char far *)debugmsg));
#endif
	continue;
    }

    /* If a window has a title/ it has a parent, we add this entry. */
    
    if (!GetWindowText(hNextWnd,(LPSTR)Pgm_List[index].App_Title,MAX_TITLE-1))
     if (tempWnd = GetWindow(hNextWnd,GW_OWNER))
      (GetWindowText(tempWnd,(LPSTR)Pgm_List[index].App_Title,MAX_TITLE-1));
     else
      continue;

    /* we can add this windows entry. */

    num_wpgms--;		/* note addition of windows pgm */

    Pgm_List[index].HotKey  = SendMessage (hNextWnd,WM_GETHOTKEY,0,0L);
    Pgm_List[index].WinApp  = 1;	    
    Pgm_List[index].WinHwnd = hNextWnd;	

    /*convert the title to have OEM characters */

    AnsiToOem((LPSTR)Pgm_List[index].App_Title,(LPSTR)Pgm_List[index].App_Title);
#ifdef	DEBUGG
	wsprintf(debugmsg,"Newwlist: Adding Windows entry: %s",(char far *)Pgm_List[index].App_Title);
	DebugOut(debugmsg,lstrlen((char far *)debugmsg));
#endif
    index++;

 }

 /* Now we have to add the entries. */
	
 _C_ADD_ALL_ENTRIES();
 ReorderTaskList();
 return ((WORD) 0) ;

}
#endif /* !MINOLDAP */

WORD NEAR PASCAL GetOemChar(chr)
WORD chr;
{

FARPROC	lpfnOEMKeyScan ;		/* address of OEMKeyScan */
HANDLE  hKeyboardModule ;	   	/* handle to keyboard mosule */

 /* get the function address of OEMKeyScan */


 hKeyboardModule = GetModuleHandle ((LPSTR) szKeyboard ) ;
 lpfnOEMKeyScan = GetProcAddress (hKeyboardModule,(LPSTR) szOEMKeyScan) ;

 return (WORD) ((* lpfnOEMKeyScan) (LOBYTE(chr))) ;

}

