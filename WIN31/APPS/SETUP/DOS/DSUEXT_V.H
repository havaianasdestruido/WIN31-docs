/****************************************************************************

 DSUEXT_V.H - contains external declaration of global variables
                used by DOS portion of setup for WIN 3.1

 Paul Kennedy
 Copyright (C) Microsoft, 1990
 October 1990

 Modification History:

 10/19/90 PK -- Massive code cleanup

****************************************************************************/

extern SYSINFTYPE GI;
extern IDTYPE ID;

//
// Various Global Strings
//
extern char gszSetupExe[];
extern char szInfFile[];
extern char *npScreenBuff;
extern char szSetupPath[];
extern char szDiskPath[];
extern char *gszWinCom;
extern char *gszTempWinCom;
extern char *gszBootLog;
extern char *gszWinVer;
extern char *gszWinVerNotExe;
extern PINF gPinf;
extern TEXTLINE (far *gCurrentCSHelp)[MAXHELPLINES];
extern char *gszDeadOutFile;
extern char *gszDangerOutFile;

extern char gszTranslationSection[];
extern char gszOldWinDiskName[];
extern unsigned guOldWinDiskNameLen;

extern unsigned guOldWinVersion;

extern int giLastDOSHardError;

//
// Global Flags
//
extern BOOL gbIsNetAdministrator;
extern BOOL gbWeAreBeingExeced;
extern BOOL gbIsMaint;
extern BOOL bIsNetSetup;
extern BOOL gbRunDiagnosisTests;
extern BOOL gbStartWin;
extern BOOL gbIs386;
extern BOOL gbIsUpgrade;
extern BOOL gbPathSearch;
extern BOOL gbIsOEMInf;
extern BOOL gbDoMouseDrv;
extern BOOL gbUseMonoAttr;
extern BOOL gbNoMSDOSDetect;
extern BOOL gbWin3to31;
extern BOOL gbWinCurrentVerUpdate ;
extern BOOL gbClonedSpartPar;
extern BOOL gbTSRSearchFiles;
extern BYTE gInstallMode;
extern long glPassedOptions;
extern BOOL gbWaitForDiskChange;
extern BOOL gbNotUseEsc;
extern BOOL gbDiffLang;

#ifdef DEBUG
extern BOOL gbIgnoreZombie;
#endif

extern unsigned guUpgradeFlags;

//
// Global handles to objects and lists
//

extern LHANDLE glhPathList;
extern LHANDLE glhFileList;
extern LHANDLE glhInfList;
extern OHANDLE gohStartPath;
extern OHANDLE gohDiskPath;
extern OHANDLE gohSetupInf;
extern OHANDLE gohSetupPath;
extern OHANDLE gohSetupSystemPath;
extern OHANDLE gohSetupInfPath;

//
// Other Global Data
//
extern char *WOA_Prof_Strings[];

//
// Look up tables
//
extern char *szMachineType[];
extern char *DisplayType[];
extern char *MouseType[];
extern char *NetType[];
extern char *KeyboardType[];

PFNNETDETECT NetDetect[];

extern TEXTLINE Install_Type_Choice[];
extern HELPSCREENS OptionsHelp;
extern char *InstallationChoice[];
extern char *InstallChoices[] ;

/* Globaly used string pointers to non-translatable text */

extern char *GPSZSPECIAL_ADAPT_SECT;
extern char *GPSZSYS;
extern char *GPSZROOT;
extern char *GPSZSYSINI;
extern char *GPSZWININI;
extern char *GPSZHPMOUSE;
extern char *GPSZMOUSEHP;
extern char *GPSZMSMOUSE;
extern char *GPSZTRUE;
extern char *GPSZFALSE;
extern char *pszINFFILE;
extern char *pszADD_Y;
extern char *GPSZATMPROF;
extern char *GPSZATMFILE;
extern char *GPSZFLPROF;
extern char *GPSZFLFILE;
extern char *GPSZWINDISKNAME;

extern char  *GPSZKEYB_SECT_INI;
extern char  *GPSZBOOT_DESC_INI;
extern char  *GPSZKEYTYPE_SECT;
extern char  *GPSZKEYBOARD_TABLES_SECT;
extern char  *GPSZSYSTEM_SECT;
extern char  *GPSZDISPLAY_SECT;
extern char  *GPSZUSER_FONTS_SECT;
extern char  *GPSZCODEPAGE_SECT;
extern char  *GPSZSYSTEM_SECT_INI;

//
// Color definitions
//
extern COLORGROUP     HelpColors;
extern COLORGROUP     StdColors;
extern COLORGROUP     BrightColors;
extern SA rgsa[];

//
// video mode
//
extern BYTE Vmode;      /* dsuscrn.asm - old video mode */
extern BYTE Rows;       /* dsuscrn.asm - number of lines */
extern WORD CursorInf;  /* dsuscrn.asm - cursor size */

//
//  External text ( windows ) that reside in DSUTEXT1.C or DSUTEXT2.C
//
extern TEXTLINE UnknownErrMsg[];
extern TEXTLINE WriteErrMsg[];
extern TEXTLINE VersionFailed[];
extern TEXTLINE Win286Only[];
extern TEXTLINE InfOpenFailure[];
extern TEXTLINE InfLoadFailure[];
extern TEXTLINE OEMInfCopyFailed[];
extern TEXTLINE OEMInfOpenFailure[];
extern TEXTLINE NoMatchingDesc[];
extern TEXTLINE NoCleanInstall[];
extern TEXTLINE ErrDestReadOnly[];
extern TEXTLINE CopyNotComplete[];
extern TEXTLINE SetupIniWriteProtect[];
extern TEXTLINE CantModifyShellDll[];
extern TEXTLINE No2xUpgrade[];
extern TEXTLINE IncompatibleXMS[];
extern TEXTLINE HimemExecFailed[];
extern TEXTLINE SysIniReadOnlyErr[];
extern TEXTLINE WinComReadOnlyErr[];
extern TEXTLINE CorruptInf[];
extern TEXTLINE CorruptFile[];
extern TEXTLINE CorruptOEMInf[];
extern TEXTLINE EmptyOEMInf[];
extern TEXTLINE WinComErr[];
extern TEXTLINE LowDiskMemory[];
extern TEXTLINE LowDiskMemoryShort[];
extern TEXTLINE FreeSpaceFailure[];
extern TEXTLINE OemInfNotFound[];
extern TEXTLINE CopyErrMsg[];
extern TEXTLINE StrallocFailed[];
extern TEXTLINE FarAllocFailed[];
extern TEXTLINE InvalidDest[];
extern TEXTLINE InvalidResurrection[];
extern TEXTLINE MakeDirFailed[];
extern TEXTLINE ChangeDirFailed[];
extern TEXTLINE UpgradeFailed[];
extern TEXTLINE UpdProblems[];
extern TEXTLINE SysIniErr[];
extern TEXTLINE WindowsRunning[];
extern TEXTLINE OS2Running[];
extern TEXTLINE OemDisplayNoFonts[];
extern TEXTLINE OldWinDest[];
extern TEXTLINE DiffLanguage[];
extern TEXTLINE OemFileMissing[];
extern TEXTLINE WaitForCopy[];
extern TEXTLINE WaitForMaint[];
extern TEXTLINE WindowsNotInstalled[];
extern TEXTLINE MaintExit[];
extern TEXTLINE MakeDirErr[];
extern TEXTLINE DiskError[];
extern TEXTLINE CodepageMismatch[];
extern TEXTLINE CommandLineTooLong[];
extern TEXTLINE WDCtrlFatalError[];
extern TEXTLINE WDCtrlBadSoftwareError[];
extern TEXTLINE WaitForSearch[];
extern TEXTLINE WaitForDetect[];
extern TEXTLINE NetError[];
extern TEXTLINE ErrAccessDenied[];
extern TEXTLINE DiskWriteError[];
extern TEXTLINE ReadSetupInfFail[];
extern TEXTLINE ModifyConfigErr[];
extern TEXTLINE ModifyConfigROErr[];
extern TEXTLINE ModifyConfigOK[];
extern TEXTLINE ModifyConfigAltOK[];
extern TEXTLINE FailedToOpenBootLog[];
extern TEXTLINE CorruptBootLog[];
extern TEXTLINE StoppedDuringWinSetup[];
extern TEXTLINE LoadFailure[];
extern TEXTLINE OldQEMMWarning[];
extern TEXTLINE OldQMAXWarning[];
extern TEXTLINE InitFailure[];
extern TEXTLINE AutoexecErr[];
extern TEXTLINE FixedDiskNeeded[];
extern TEXTLINE OemFileNotFoundErr[];
extern TEXTLINE PromptDisk[];
extern TEXTLINE PromptDiskExpress[];
extern TEXTLINE PromptOEMDisk[];
extern TEXTLINE WriteConfig[];
extern TEXTLINE Welcome[];
extern TEXTLINE DoWeOverWriteUpgrade[];
extern TEXTLINE DoWeOverWriteMaint[];
extern TEXTLINE NetAdminWelcome[];
extern TEXTLINE NetUserInfo1[];
extern TEXTLINE NetUserInfo2[];
extern TEXTLINE GetNetDirectory[];
extern TEXTLINE UserInfoVerify1[];
extern TEXTLINE UserInfoVerify2[];
extern TEXTLINE NetCopyingFiles[];
extern TEXTLINE NetVerifyingDisk[];
extern TEXTLINE NetAdminComplete[];
extern TEXTLINE PromptNetAdminVfy[];
extern TEXTLINE WaitPersonalization[];
extern TEXTLINE SystemInformation[];
extern TEXTLINE GetInstallationPath[];
extern TEXTLINE UpdInstallationPath[];
extern TEXTLINE ZombiePrompt[];
extern TEXTLINE Device_Choice[];
extern TEXTLINE MaintScreen[];
extern TEXTLINE OEMDriverChoice[];
extern TEXTLINE Net_Computer_Choice[];
extern TEXTLINE Codepage_Choice_Screen[];
extern TEXTLINE DoDeadTSR[];
extern TEXTLINE DoDangerTSR[];
extern TEXTLINE CorruptInfVer[];
extern TEXTLINE InvalidWinMatic[];

extern TEXTLINE NetworkIncompatible[];
extern TEXTLINE NetworkUpgrade[];
extern TEXTLINE WinNetUpgrade[];
extern TEXTLINE CPNotUpdatedErr[];
extern TEXTLINE GetTSRErr[];
extern TEXTLINE BootingWin[];

/*  External text ( Help windows ) that reside in SUTEXT.C */

extern HELPSCREENS PathHelp;
extern HELPSCREENS NetPathHelp;
extern HELPSCREENS WelcomeHelp;
extern HELPSCREENS ZombieHelp;
extern HELPSCREENS Net_Computer_Help;
extern HELPSCREENS CodepageHelp;
extern HELPSCREENS NetWelcomeHelp;
extern HELPSCREENS DeviceHelp;
extern HELPSCREENS MaintModeHelp;
extern HELPSCREENS SystemInfHelp;
extern HELPSCREENS WriteConfigHelp;
extern HELPSCREENS PromptDiskHelp;
extern HELPSCREENS SysAdminPromptDiskHelp;
extern HELPSCREENS SysAdminUserInfoHelp;
extern HELPSCREENS SysAdminUserInfoVerifyHelp;
extern HELPSCREENS OEMDeviceHelp;
extern HELPSCREENS OEM2XDeviceHelp;
extern HELPSCREENS MaintDeviceHelp;
extern HELPSCREENS MaintMouseHelp;
extern HELPSCREENS FT_Mouse_Help;
extern HELPSCREENS Whatever2;
extern HELPSCREENS OldWinHelp;

extern char *Computer_choice[];
extern char *Mouse_choice[];
extern char *Display_choice[];
extern char *Keyb_choice[];
extern char *Lang_choice[];
extern char *Codepage_choice[];
extern char *Net_choice[];
extern char *Dll_choice[];
extern char *ConfigSys_choices[];

// Gas Gauge Window
extern char GG_Window[][GG_WIN_LENGTH];

/* External translatable text from SUTEXT.C */

extern char *GPSZ_GENERIC_MACHINE;
extern char DialogFooterLine[];
extern char DialogWindowTop[];
extern char DialogWindowMiddle[];
extern char DialogWindowBottom[];
extern char Modeless[];
extern char ErrFooterLine[];
extern char ErrWindowTop[];
extern char ErrWindowMiddle[];
extern char ErrWindowBottom[];
extern VER_ERR_TAG VerErrTable[];


extern char *OptBrackets;
extern char *HelpOpt;
extern char *EscOpt;
extern char *EnterOpt;
extern char *CtoContinue;
extern char *EnterToExit;
extern char *RecoverOpt;
extern char *NoRecoverOpt;
extern char *ExpressOpt;
extern char *CustomOpt;
extern char *ExitOpt;
extern char *RebootOpt;
extern char *CngConfig;
extern char *CngBak;
extern char *EnterHelpOpt;
extern char *HelpEscOpt;
extern char *PrevHelpOpt;
extern char *HelpBanner;
extern char *Banner;
extern char *Parsley;
extern char *No_Net_Installed;
extern char *szListMatches;
extern char *szStartupStatus;
extern char *szAcceptconfig;
extern char *szUpgradeStatus;
extern char *szDiskReadStatus;
extern char *szPleaseWait;
extern char *szExecHimemStatus;
extern char *szMovePreamble;
extern char *szDeletePreamble;
extern char *szCopyPreamble;
extern char *szCopyingFiles;
extern char *OEM_Description;
extern char *OEM_Net_Description;
extern char *OEM_Lang_Description;
extern char *szMoreDown;
extern char *szMoreUp;
extern char *ExistingOpt;
extern char *ReplaceOpt;
extern char *HelpBanner;
extern char *szSearchTSRs;
extern char *szInAutoExec;
extern char *szInConfigSys;
extern char *szRunning;
extern char *szBytes;
extern char *szUnknown;
extern char *szMultiple;
extern char *szFileVerFormat;
extern char *szFileSizeTmFormat;
extern char *szCurrent;
extern char *szProposed;


extern char choiceItem;
extern char choicePtr;
extern char menuStart;
extern char editStart;
extern char Titleline;
extern char varText;
extern char varline;
extern char StrIns;
extern char editLeft;
extern char editRight;
extern char OptPointer;
extern char SepChar;
extern char ContinueChar;
extern char CustomChar;

extern char *OEM_DisplayDriver;
extern char *OEM_MouseDriver;
extern char *OEM_KeybDriver;
extern char *OEM_LangDriver;
extern char *OEM_NetDriver;
extern char *OEM_KeybDLL;
extern char *OEM_Machine;
