/***************************************************************************

MODULE:


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:


***************************************************************************/

/* WS (MAIN)*/

long     PUBLIC InstWndProc(HWND, unsigned, WORD, LONG);
long     PUBLIC DeskWndProc(HWND, unsigned, WORD, LONG);
PSTR     PUBLIC wsLoadSz(int ids, PSTR pch, int iBufLen);
BOOL     PUBLIC wsYield(HWND);
BOOL     PUBLIC QueryExit(HWND);
BOOL     PUBLIC CheckSpecialKeys(LPMSG);

/* WSPRTUPD.C */

BOOL   FAR PASCAL wsUpdatePrtDrivers(void);
HANDLE FAR PASCAL wsGetSectionProfiles(PSTR szSection);

/* WSINIT   */

BOOL     PUBLIC AppQuit(void);
void     PUBLIC SizeWinHelp(BOOL);

/* WSUPART */

BOOL     EXPORT wsExpressPrinterDlg(HWND, WORD, WORD, DWORD);
BOOL     EXPORT wsCustomizeDlg(HWND, WORD, WORD, DWORD);
WORD     PUBLIC wsCustomize(HWND, WORD, HWND *, unsigned long *);
void     PUBLIC wsNumericFormat(PSTR, PSTR);
void     PUBLIC wsUpdateDlgText(HWND, WORD, WORD, int, HWND *);
void     PUBLIC wsGetSizeInfo(HWND, WORD, PSTR, PSTR);
DWORD    PUBLIC atol(LPSTR);

/* WSINST   */

BOOL     PUBLIC wsProgman(PSTR szInfSect, BOOL bDelCont, WORD wAction);
BOOL     PUBLIC wsInstallWindows(unsigned, char *, char *, DWORD);
void     PUBLIC ActivateMain(void);
BOOL     PUBLIC WinExecWait(LPSTR, int);
void     PUBLIC GenerateProgmanPath(PSTR filename, PSTR szPath);
BOOL     cdecl  wsExecWorker(PSTR, int,...);

/* WSMAINT  */

BOOL     EXPORT wsMaintainDlg(HWND, WORD, WORD, DWORD);
BOOL     EXPORT wsAddRemoveDlg(HWND, WORD, WORD, DWORD);

/* WSUUVCD  */

unsigned PUBLIC UserVerification(char *, char *, DWORD);
BOOL     EXPORT wsUserInfoDlg(HWND, WORD, WORD, DWORD);
BOOL     EXPORT wsUserNameDlg(HWND, WORD, WORD, DWORD);
int      EXPORT wsUsrInfVerifyDlg(HWND, WORD, WORD, DWORD);
int      EXPORT wsUsrNameVerifyDlg(HWND, WORD, WORD, DWORD);
BOOL     EXPORT wsCopyWarnDlg(HWND, WORD, WORD, DWORD);


/* WSSHELL  */

BOOL     PUBLIC wsBootShell(void);

/* WSHELP   */

VOID PUBLIC wsHelpTerm(HWND hwnd);
BOOL PUBLIC wsHelpInit(void);
VOID PUBLIC EnableExit(BOOL);
VOID PUBLIC EnableHelp(BOOL);
LONG EXPORT wsDefSetupDlgProc(HWND, WORD, WORD, LONG);

/* WSCOPY   */

BOOL     PUBLIC wsCopy(PSTR, BOOL, BOOL);
BOOL     PUBLIC wsCopySys(BOOL);
WORD     PUBLIC wsCopyStatus(int, int, LPSTR);
void     PUBLIC wsGetDependents(void);
void     PUBLIC wsCopySelectedOptions(DWORD dwOptions);
void     PUBLIC wsCopyOptions(unsigned, FILELIST, HWND);
VOID     PUBLIC GetFileList(HWND hDlg, int SectID, WORD wDlgBoxChecked, WORD LBID);
void     PUBLIC wsInstallOptionalComponents(NPCUSTOMINFO CustomInfo);
VOID     PUBLIC NukeCustomizeDlgs(NPCUSTOMINFO CustomInfo);
void     PUBLIC wsVirtualInstallOptionals(LHANDLE lhFileList, DWORD dwAIFlag, unsigned fOptions,
                                          NPCUSTOMINFO CustomInfo);
void     PUBLIC wsVirtualInstallCore(LPLOG_ENTRY *plplog);
void 	   PUBLIC wsUpdateExistingFiles(void);
BOOL     PUBLIC wsAddFileObject(PSTR szFile,WORD wFG, WORD wFlags,
                                OHANDLE ohDst, OHANDLE ohDesc, PINF pinf);
BOOL     PUBLIC wsPhysicalFileInstall(int iDlgID, PSTR szProButtonText);
BOOL     PUBLIC fnTranslateName(PINF , PSTR);

/* WSFONT   */

void     PUBLIC wsAddFonts(int xDisp,int yDisp,int iSectID, WORD wFT, WORD wFF,
                           LPLOG_ENTRY *plplog, BOOL bAddNew);
void     PUBLIC wsAddTTFonts(void);
void     PUBLIC AddOldAppFonts(PSTR szGrabber, LPLOG_ENTRY *plplog, WORD wFF);
BOOL     PUBLIC DisplayEquFont(PSTR szAspect, int *x, int *y, int *xf, int *yf);
void     PUBLIC wsCleanUpFonts(void);

/* WSDLG    */

int      FAR    fDialog(int, HWND, FARPROC);
int      FAR    fDialogWithlParam(int, HWND, FARPROC, DWORD);
BOOL     PUBLIC AppAbout(HWND, unsigned, WORD, LONG);
BOOL     PUBLIC wsDiskDlg(HWND, unsigned, WORD, LONG);
BOOL     PUBLIC wsErrorDlg(HWND, unsigned, WORD, LONG);
BOOL     PUBLIC wsExitDlg(HWND, unsigned, WORD, LONG);
BOOL     EXPORT wsVersionConflictDlg(HWND, unsigned, WORD, LONG);
void     PUBLIC wsDlgInit(HWND hDlg);
WORD     PUBLIC wsCopyError(int, LPSTR);
WORD     PUBLIC wsInsertDisk(int, LPSTR);
void     PUBLIC wsStartWait(void);
void     PUBLIC wsEndWait(void);
int      PUBLIC QueryRadioButton(HWND, int, int);
BOOL     EXPORT wsOptionsDlg(HWND, unsigned, WORD, LONG);
BOOL     EXPORT wsRunTutorialDlg(HWND , unsigned , WORD , long );


/* WSSYS    */

BOOL     PUBLIC wsConfigSysDlg(HWND, unsigned, WORD, LONG);
BOOL     PUBLIC ModifyBootFiles(HWND, DWORD);


/* WSSET    */

BOOL     PUBLIC wsChangeSettingsDlg(HWND, unsigned, WORD, LONG);
PINF     PUBLIC GetDriver(PSTR, WORD, PSTR, PSTR, BOOL *, LPLOG_ENTRY *, WORD);
PSTR     PUBLIC GetDriverName(PSTR szDriver, PSTR szBuf);
BOOL     EXPORT wsConflictDlg(HWND, unsigned, WORD, LONG);
HANDLE   PUBLIC wsStringToLHandle(LPSTR szString);
void     PUBLIC GetDisplayDriverNames(HWND hCB, PSTR szSection, HANDLE hInfFileName);
void     PUBLIC GetDriverNames(HWND hCB, PSTR szSection, int field, HANDLE hInfFileName);

/* WSOEM    */

BOOL     PUBLIC wsChooseOEMDriver(HWND ,WORD ,PSTR);


/* WSUAPPS  */

void     PUBLIC wsInstallApps(HWND, char *, BOOL);
void     PUBLIC DBCS_Truncate(LPSTR, WORD);

/* WSUAUTOI */

BOOL     PUBLIC InitializeAutoInstMode(DWORD *);

/* OEMINF.c */

LPSTR FAR PASCAL MakeUniqueFilename(LPSTR , LPSTR ,LPSTR );


/* PRO */

VOID PUBLIC wsDestroyStatus(void);
VOID PUBLIC wsDisplayStatus(WORD wDlgID);
VOID PUBLIC wsUpdateStatusWnd(LPSTR szProfile);

/**** Misc. ******/

int      PUBLIC      atoi(PSTR);
LPSTR    PUBLIC      lgetenv(LPSTR);
LONG     PUBLIC      ldiv(LONG, LONG);
BOOL     FAR         ErrMsg (LPSTR, ...);
void     FAR cdecl   DlgPrintf (HWND, int, PSTR, ...);
BOOL	 PUBLIC      FontLoaded(LPSTR lpFileName);
BOOL	 FAR PASCAL  IsSquished(int);
