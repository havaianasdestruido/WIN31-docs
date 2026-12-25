/*
 *  shell.h
 *
 *  Header file for shell association database management functions
 */


//****************************************************************************
// THIS INFORMATION IS PUBLIC

/* return codes from Registration functions
 */

#define ERROR_SUCCESS		  0
#define ERROR_BADDB		  1
#define ERROR_BADKEY		  2
#define ERROR_CANTOPEN		  3
#define ERROR_CANTREAD		  4
#define ERROR_CANTWRITE 	  5
#define ERROR_OUTOFMEMORY	  6
#define ERROR_INVALID_PARAMETER   7
#define ERROR_ACCESS_DENIED       8

#define REG_SZ			1	    // string type

#define HKEY_CLASSES_ROOT	1

/* necessary typedef's.  Everything in this API is 32-bit. ha!
 */

typedef DWORD HKEY;
typedef HKEY FAR * PHKEY;

/* API exports from the library
 */

LONG FAR PASCAL RegOpenKey(HKEY,LPSTR,PHKEY);
LONG FAR PASCAL RegCreateKey(HKEY,LPSTR,PHKEY);
LONG FAR PASCAL RegCloseKey(HKEY);
LONG FAR PASCAL RegDeleteKey(HKEY,LPSTR);
LONG FAR PASCAL RegSetValue(HKEY,LPSTR,DWORD,LPSTR,DWORD);
LONG FAR PASCAL RegQueryValue(HKEY,LPSTR,LPSTR,LONG FAR *);
LONG FAR PASCAL RegEnumKey(HKEY,DWORD,LPSTR,DWORD);

typedef struct _dropfilestruct {				/* ;Internal */
    WORD pFiles;			// offset of file list	/* ;Internal */
    POINT pt;				// drop point		/* ;Internal */
    BOOL fNC;				// is it on NC area	/* ;Internal */
} DROPFILESTRUCT, FAR * LPDROPFILESTRUCT;			/* ;Internal */

WORD FAR PASCAL DragQueryFile(HANDLE,WORD,LPSTR,WORD);
BOOL FAR PASCAL DragQueryPoint(HANDLE,LPPOINT);
void FAR PASCAL DragFinish(HANDLE);
void FAR PASCAL DragAcceptFiles(HWND,BOOL);

HICON  FAR PASCAL ExtractIcon(HANDLE hInst, LPSTR lpszExeFileName, WORD nIconIndex);

/* error values for ShellExecute() beyond the regular WinExec() codes */
#define SE_ERR_SHARE		 	26
#define SE_ERR_ASSOCINCOMPLETE 		27
#define SE_ERR_DDETIMEOUT 		28
#define SE_ERR_DDEFAIL   		29
#define SE_ERR_DDEBUSY   		30
#define SE_ERR_NOASSOC   		31

HANDLE FAR PASCAL ShellExecute(HWND hwnd, LPSTR lpOperation, LPSTR lpFile, LPSTR lpParameters, LPSTR lpDirectory, WORD  wShowCmd);
HANDLE FAR PASCAL FindExecutable(LPSTR lpFile, LPSTR lpDirectory, LPSTR lpResult);
				 
int   FAR PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon); 	/* ;Internal */
HICON FAR PASCAL ExtractAssociatedIcon(HANDLE hInst, LPSTR lpIconPath, LPWORD lpiIcon);	/* ;Internal */

DWORD FAR PASCAL DoEnvironmentSubst(LPSTR szString, WORD cbString);			/* ;Internal */

BOOL FAR PASCAL RegisterShellHook(HWND, BOOL);						/* ;Internal */

