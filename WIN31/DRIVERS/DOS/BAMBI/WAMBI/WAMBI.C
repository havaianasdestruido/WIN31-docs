/****************************************************************************

    PROGRAM: Generic.c

    PURPOSE: Generic template for Windows applications

    FUNCTIONS:

	WinMain() - calls initialization function, processes message loop
	InitApplication() - initializes window data and registers window
	InitInstance() - saves instance handle and creates main window
	MainWndProc() - processes messages
	About() - processes messages for "About" dialog box

    COMMENTS:

        Windows can have several copies of your application running at the
        same time.  The variable hInst keeps track of which instance this
        application is so that processing will be to the correct window.

****************************************************************************/

#include "stdlib.h"
#include "windows.h"		    /* required for all Windows applications */
#include "wambi.h"		    /* specific to this program		     */

HANDLE hInst;			    /* current instance			     */

/****************************************************************************

    FUNCTION: WinMain(HANDLE, HANDLE, LPSTR, int)

    PURPOSE: calls initialization function, processes message loop

    COMMENTS:

        Windows recognizes this function by name as the initial entry point 
        for the program.  This function calls the application initialization 
        routine, if no other instance of the program is running, and always 
        calls the instance initialization routine.  It then executes a message 
        retrieval and dispatch loop that is the top-level control structure 
        for the remainder of execution.  The loop is terminated when a WM_QUIT 
        message is received, at which time this function exits the application 
        instance by returning the value passed by PostQuitMessage(). 

        If this function must abort before entering the message loop, it 
        returns the conventional value NULL.  

****************************************************************************/

int PASCAL WinMain(hInstance, hPrevInstance, lpCmdLine, nCmdShow)
HANDLE hInstance;			     /* current instance	     */
HANDLE hPrevInstance;			     /* previous instance	     */
LPSTR lpCmdLine;			     /* command line		     */
int nCmdShow;				     /* show-window type (open/icon) */
{
    MSG msg;				     /* message			     */

    if (!hPrevInstance)			 /* Other instances of app running? */
	if (!InitApplication(hInstance)) /* Initialize shared things */
	    return (FALSE);		 /* Exits if unable to initialize     */

    /* Perform initializations that apply to a specific instance */

    if (!InitInstance(hInstance, nCmdShow))
        return (FALSE);

    /* Acquire and dispatch messages until a WM_QUIT message is received. */

    while (GetMessage(&msg,	   /* message structure			     */
	    NULL,		   /* handle of window receiving the message */
	    NULL,		   /* lowest message to examine		     */
	    NULL))		   /* highest message to examine	     */
	{
	TranslateMessage(&msg);	   /* Translates virtual key codes	     */
	DispatchMessage(&msg);	   /* Dispatches message to window	     */
    }
    return (msg.wParam);	   /* Returns the value from PostQuitMessage */
}


/****************************************************************************

    FUNCTION: InitApplication(HANDLE)

    PURPOSE: Initializes window data and registers window class

    COMMENTS:

        This function is called at initialization time only if no other 
        instances of the application are running.  This function performs 
        initialization tasks that can be done once for any number of running 
        instances.  

        In this case, we initialize a window class by filling out a data 
        structure of type WNDCLASS and calling the Windows RegisterClass() 
        function.  Since all instances of this application use the same window 
        class, we only need to do this when the first instance is initialized.  


****************************************************************************/

BOOL InitApplication(hInstance)
HANDLE hInstance;			       /* current instance	     */
{
    WNDCLASS  wc;

    /* Fill in window class structure with parameters that describe the       */
    /* main window.                                                           */

    wc.style = NULL;                    /* Class style(s).                    */
    wc.lpfnWndProc = MainWndProc;       /* Function to retrieve messages for  */
                                        /* windows of this class.             */
    wc.cbClsExtra = 0;                  /* No per-class extra data.           */
    wc.cbWndExtra = 0;                  /* No per-window extra data.          */
    wc.hInstance = hInstance;           /* Application that owns the class.   */
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = GetStockObject(WHITE_BRUSH); 
    wc.lpszMenuName =  "GenericMenu";   /* Name of menu resource in .RC file. */
    wc.lpszClassName = "GenericWClass"; /* Name used in call to CreateWindow. */

    /* Register the window class and return success/failure code. */

    return (RegisterClass(&wc));

}


extern long Get_Bambi_Hits(void);
extern long Get_Bambi_Misses(void);
extern int  Get_Bambi_Dirty_Elements(void);
extern void Commit_Cache(void);
extern char Cache_A_Drive(int func,int drive);
extern void EmulateDiskError(void);

POINT DriveLocations[26];
BYTE  DriveUnits[26];

/****************************************************************************

    FUNCTION:  InitInstance(HANDLE, int)

    PURPOSE:  Saves instance handle and creates main window

    COMMENTS:

        This function is called at initialization time for every instance of 
        this application.  This function performs initialization tasks that 
        cannot be shared by multiple instances.  

        In this case, we save the instance handle in a static variable and 
        create and display the main program window.  
        
****************************************************************************/

BOOL InitInstance(hInstance, nCmdShow)
    HANDLE          hInstance;          /* Current instance identifier.       */
    int             nCmdShow;           /* Param for first ShowWindow() call. */
{
   HWND  hWnd;               /* Main window handle.                */
	HWND	hWndChecks[26*2];
	int	thisdrive;
	char	thisstate;
	int	x,y;

    /* Save the instance handle in static variable, which will be used in  */
    /* many subsequence calls from this application to Windows.            */

    hInst = hInstance;

    /* Create a main window for this application instance.  */

    hWnd = CreateWindow(
        "GenericWClass",                /* See RegisterClass() call.          */
        "Bambi Disk Accelerator",   /* Text for window title bar.         */
        WS_OVERLAPPEDWINDOW,            /* Window style.                      */
        CW_USEDEFAULT,                  /* Default horizontal position.       */
        CW_USEDEFAULT,                  /* Default vertical position.         */
        300,                  /* Default width.                     */
        260,                  /* Default height.                    */
        NULL,                           /* Overlapped windows have no parent. */
        NULL,                           /* Use the window class menu.         */
        hInstance,                      /* This instance owns this window.    */
        NULL                            /* Pointer not needed.                */
    );

    /* If window could not be created, return "failure" */

    if (!hWnd)
        return (FALSE);
	
	 thisdrive = 0;
	 for(x=0;x < 26;x++)
	 {
		DriveLocations[thisdrive].x = -1;
		DriveLocations[thisdrive].y = -1;
		if((thisstate=Cache_A_Drive(0,x)) != -1)
		{
			DriveLocations[thisdrive].x = thisdrive * 50 + 100;
			DriveLocations[thisdrive].y = 40;
		   DriveUnits[thisdrive] = x;
			for(y=0;y < 2; y++)
			{

    			hWndChecks[y*26+x] = CreateWindow(
        			"button",                
	        		NULL,   								 
		       	BS_CHECKBOX|WS_CHILD|WS_VISIBLE,            
	   	      DriveLocations[thisdrive].x,                  
					DriveLocations[thisdrive].y+y*20,	   			
        			20,                  
	        		20,                  
   	     		hWnd,                           
      	  		y*26+x,			/* identifier is x */ 
        			hInstance,                      
        			NULL                            
		   		);

			}
		 	if(!(thisstate & 0x80))
		  		  SendMessage(hWndChecks[x],BM_SETCHECK,1,0L);
			if(!(thisstate & 0x40))
				SendMessage(hWndChecks[26+x],BM_SETCHECK,1,0L);

			++thisdrive;
		}
	 }
	 SetTimer(hWnd,0,1000,NULL);
    /* Make the window visible; update its client area; and return "success" */

    ShowWindow(hWnd, nCmdShow);  /* Show the window                        */
    UpdateWindow(hWnd);          /* Sends WM_PAINT message                 */

    return (TRUE);               /* Returns the value from PostQuitMessage */


}

char	Cache_Hit_String[] = "Cache Hits";
char  Cache_Miss_String[] = "Cache Misses";
char	Cache_Dirty_String[] = "Uncommited Blocks";
char  Cache_Reads_String[] = "Cache Reads";
char	Cache_Writes_String[] = "Cache Writes";

void Update_Stats(HWND hWnd)
{
		HDC	hDC;
		RECT	gaugeRect;
		int	iDCsave;
		HBRUSH hitBrush;
		long	hits;
		long misses;
		int	dirty;
		static	char tempstr[256];
		int i;

#define MAXGAUGE 230

		hDC = GetWindowDC(hWnd);
		if(hDC)
		{
			iDCsave = SaveDC(hDC);

			ltoa(hits=Get_Bambi_Hits(),tempstr,10);
			TextOut(hDC,200,150,tempstr,strlen(tempstr));

			ltoa(misses=Get_Bambi_Misses(),tempstr,10);
			TextOut(hDC,200,170,tempstr,strlen(tempstr));

			ltoa(dirty=Get_Bambi_Dirty_Elements(),tempstr,10);
			TextOut(hDC,200,190,tempstr,strlen(tempstr));

			gaugeRect.top = 220;
			gaugeRect.left = 10;
			gaugeRect.bottom = 236;
			gaugeRect.right = 10+MAXGAUGE;

			gaugeRect.right = 10 + (int) ((MAXGAUGE*hits)/(hits+misses+1));
		   hitBrush = CreateSolidBrush(RGB(0,0,255));
			FillRect(hDC,&gaugeRect,hitBrush);

			gaugeRect.right = 10+MAXGAUGE;
			FrameRect(hDC,&gaugeRect,GetStockObject(BLACK_BRUSH));
            
			RestoreDC(hDC,iDCsave);
         DeleteObject(hitBrush);

			ReleaseDC(hWnd,hDC);
		}
}

void UpdateWindowTemplate(HWND hWnd)
{
		HDC	hDC;
		RECT	gaugeRect;
		int	iDCsave;
		long	hits;
		long misses;
		int	dirty;
		static	char tempstr[256];
		HBITMAP hFloppy;
		HBITMAP hHdrive;
		HBITMAP thisicon;
		int i;

		hDC = GetWindowDC(hWnd);
		if(hDC)
		{
			iDCsave = SaveDC(hDC);

			hFloppy = LoadIcon(hInst,"Floppy");
		   hHdrive = LoadIcon(hInst,"HDrive");
			for(i=0;i<26;i++)
			{
				if(DriveLocations[i].x == -1)
					break;
				if(GetDriveType(i) == DRIVE_REMOVABLE)
					thisicon = hFloppy;
				else
					thisicon = hHdrive;
				DrawIcon(hDC,DriveLocations[i].x,DriveLocations[i].y+20,thisicon);
				tempstr[0] = DriveUnits[i]+'A';
				TextOut(hDC,DriveLocations[i].x+29,DriveLocations[i].y+20,tempstr,1);
			}
			TextOut(hDC,10,DriveLocations[i].y+85,Cache_Reads_String,strlen(Cache_Reads_String));
			TextOut(hDC,10,DriveLocations[i].y+105,Cache_Writes_String,strlen(Cache_Writes_String));
  
			TextOut(hDC,10,150,Cache_Hit_String,strlen(Cache_Hit_String));

			TextOut(hDC,10,170,Cache_Miss_String,strlen(Cache_Miss_String));

			TextOut(hDC,10,190,Cache_Dirty_String,strlen(Cache_Dirty_String));

			RestoreDC(hDC,iDCsave);

			ReleaseDC(hWnd,hDC);
		}
		Update_Stats(hWnd);
	
}


/****************************************************************************

    FUNCTION: MainWndProc(HWND, unsigned, WORD, LONG)

    PURPOSE:  Processes messages

    MESSAGES:

	WM_COMMAND    - application menu (About dialog box)
	WM_DESTROY    - destroy window

    COMMENTS:

	To process the IDM_ABOUT message, call MakeProcInstance() to get the
	current instance address of the About() function.  Then call Dialog
	box which will create the box according to the information in your
	generic.rc file and turn control over to the About() function.	When
	it returns, free the intance address.

****************************************************************************/

long FAR PASCAL MainWndProc(hWnd, message, wParam, lParam)
HWND hWnd;				  /* window handle		     */
unsigned message;			  /* type of message		     */
WORD wParam;				  /* additional information	     */
LONG lParam;				  /* additional information	     */
{
    FARPROC lpProcAbout;		  /* pointer to the "About" function */
	 PAINTSTRUCT ps;
	 int thisstate;
	 char thisunit;

    switch (message) {
		case WM_TIMER:
			Update_Stats(hWnd);
			//UpdateWindow(hWnd);
			break;
		
		case WM_PAINT:

	 		BeginPaint(hWnd,&ps);
			UpdateWindowTemplate(hWnd);
	    	EndPaint(hWnd,&ps);
	    	return 0L;

	case WM_COMMAND:	   /* message: command from application menu */

		if(wParam < 26) /* a check box */
	   {
		  		  thisstate = SendMessage(LOWORD(lParam),BM_GETCHECK,0,0L);
				  thisunit = Cache_A_Drive(thisstate>0?2:1,wParam);
				  if(thisunit != -1)
				  {	
		  		  		SendMessage(LOWORD(lParam),BM_SETCHECK,thisunit&0x80?0:1,0L);
			     }
	   }
		else
		if(wParam < 2*26) /* a check box */
	   {

		  		  thisstate = SendMessage(LOWORD(lParam),BM_GETCHECK,0,0L);
				  thisunit = Cache_A_Drive(thisstate>0?4:3,wParam-26);
				  if(thisunit != -1)
				  {	
		  		  		SendMessage(LOWORD(lParam),BM_SETCHECK,thisunit&0x40?0:1,0L);
			     }
	   }

		switch(wParam)
		{
			case IDM_COMMIT:
				Commit_Cache();
				break;
		  	case IDM_ABOUT:

	
				lpProcAbout = MakeProcInstance(About, hInst);

			DialogBox(hInst,		 /* current instance	     */
		    	"AboutBox",			 /* resource to use	     */
		    	hWnd,			 /* parent handle	     */
		    	lpProcAbout);		 /* About() instance address */

			FreeProcInstance(lpProcAbout);
			break;
			default:
				return (DefWindowProc(hWnd, message, wParam, lParam));
		}
		break;
	case WM_DESTROY:		  /* message: window being destroyed */
	    PostQuitMessage(0);
	    break;

	default:			  /* Passes it on if unproccessed    */
	    return (DefWindowProc(hWnd, message, wParam, lParam));
    }
    return (NULL);
}


/****************************************************************************

    FUNCTION: About(HWND, unsigned, WORD, LONG)

    PURPOSE:  Processes messages for "About" dialog box

    MESSAGES:

	WM_INITDIALOG - initialize dialog box
	WM_COMMAND    - Input received

    COMMENTS:

	No initialization is needed for this particular dialog box, but TRUE
	must be returned to Windows.

	Wait for user to click on "Ok" button, then close the dialog box.

****************************************************************************/

BOOL FAR PASCAL About(hDlg, message, wParam, lParam)
HWND hDlg;                                /* window handle of the dialog box */
unsigned message;                         /* type of message                 */
WORD wParam;                              /* message-specific information    */
LONG lParam;
{
    switch (message) {
	case WM_INITDIALOG:		   /* message: initialize dialog box */
	    return (TRUE);

	case WM_COMMAND:		      /* message: received a command */
	    if (wParam == IDOK                /* "OK" box selected?	     */
                || wParam == IDCANCEL) {      /* System menu close command? */
		EndDialog(hDlg, TRUE);	      /* Exits the dialog box	     */
		return (TRUE);
	    }
	    break;
    }
    return (FALSE);			      /* Didn't process a message    */
}


