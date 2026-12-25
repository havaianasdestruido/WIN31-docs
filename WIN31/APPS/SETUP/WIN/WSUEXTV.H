/***************************************************************************

MODULE:


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:


***************************************************************************/

extern HWND	hwndWS;
extern HWND	hwndHelp;
extern HWND	hwndDlg;
extern HWND	hwndExitButton;
extern HWND	hwndHelpButton;
extern HWND	hwndInst;
extern HWND	hwndFileCopy;

extern HANDLE	hInstWS;

extern BOOL	fFirstTime;
extern BOOL	fMono;
extern BOOL	fCancel;
extern BOOL	bIsNetSetup;
extern BOOL	bUpdateOldWindows;
extern BOOL	bIs386;
extern BOOL	bTweakMouse;
extern BOOL gbExitToDos;
extern BOOL gbDoConfigMods;
extern BOOL gbClonedSpartPar;
extern BOOL gbWin3to31;
extern BOOL gbFastDiskInstalled;
extern BOOL gbReplaceFlag; // Global gbReplaceFlag is set to TRUE if 
                           // existing drivers and files are
                           // to be replaced in maintain mode, 
                           // FALSE if drivers are not to be replaced.
                           // It's set in GetDriver function and checked 
                           // in the wsCopySingleStatus function.
extern int	dyChar;
extern WORD	capsScreen;
extern long glPassedOptions; // Partial install options passed from DOS part

extern char szSystem[];
extern char szNull[];
extern char szDisplay[];
extern char szMouse[];
extern char szKeytype[];
extern char szSystemIni[];
extern char szProgmanIni[];
extern char szCaption[];
extern char szEGASYS[20];	// #:EGA.SYS if we are doing an ega.sys hack
extern char szNetwork[];
extern char szK[];
extern char szHelpFile[];

extern char gszExeFile[];

extern char  gszAIUserName[];
extern char  gszAIOrgName[];

extern HANDLE ghPrintersToInstall;

extern BOOL gbDDEAllocFailed;
extern BOOL gbProgressCancel;

extern char **gppszGroupNames;
extern WORD gwNumGroups;

extern BYTE gInstallMode;
extern WORD wAutoInstFlag;

/*  I hate to leave these in but I really don't feel like changing the
 *  50 to 100 places in the code where they are used so they will remain.
 */
extern char  szSetupPath[MAXPATHLEN];
extern char  szDiskPath[MAXPATHLEN];

/*  These are the global handles that are managed by new object
 *  manager in common. glist.c ginf.c ginstal.c
 *  All of these variables are declared in wsinit.c
 */
extern LHANDLE glhPathList;
extern LHANDLE glhDescriptionList;
extern OHANDLE gohSrc;
extern OHANDLE gohDstRoot;
extern OHANDLE gohDstSystem;
