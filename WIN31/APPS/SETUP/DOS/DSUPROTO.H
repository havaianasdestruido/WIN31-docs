/****************************************************************************

 DSUPROTO.H - contains external function declarations of DSU (Dos Setup) 
               files used by other files in DOS portion of setup for WIN 3.1
 
 Paul Kennedy
 Copyright (C) Microsoft, 1990
 October 1990

 Modification History:

 10/19/90 PK -- Massive code cleanup
 
****************************************************************************/

/****************************************************************************

 DSUUVCD.c
 
****************************************************************************/

extern void     CopyFilesToNet(char *);


/****************************************************************************
 
 DSUCOPY.c
 
****************************************************************************/

extern BOOL FAR PASCAL CopyStatus(int, int, LPSTR);
extern void fnCopyFiles(PSYSINFTYPE, unsigned *);
extern void InitGasGauge(int);
extern void fnRename(char*, char*, char*);

/****************************************************************************

 DSUAUTOI.c

****************************************************************************/

extern BOOL ValidateAIFile(PHOS);
extern BOOL InitializeAI(PHOS);
extern void ValidateAI(PHOS);
extern void CopyWinmaticAif(PHOS);


/****************************************************************************
 
 DSUDISP.c
 
****************************************************************************/

extern void fnHelp(HELPSCREENS, char**);
extern void fnPaintErrorText(LPTEXTLINE, char**, unsigned, char*, ...);
extern void fnDisplayStatus(char* ,char*);
extern void fnDrawStandardFooter(BYTE,char *,...);
extern int  fnChooseOption(LPTEXTLINE, char**, HELPSCREENS, char**, char*);
extern void fnDrawInfoText(LPTEXTLINE, char**, COLORGROUP*);
extern BYTE fnDisplayChoices(BYTE, BYTE, char**);
extern unsigned I24HardError(unsigned,unsigned);
extern void fnSaveScreen(void);
extern void fnRestoreScreen(void);


/****************************************************************************
 
 DSUUTIL.c
 
****************************************************************************/

extern void fnGrab_Arguments(char**, unsigned, PHOS);
extern void fnInitialize(void);
extern void CleanUp(BOOL);
extern void fnFinished(void);
extern void StartWindows(char *, char *);
extern BOOL SaveSetupState(void);
extern BOOL GetSetupState(void);
extern BOOL fnEditor(LPTEXTLINE, HELPSCREENS, char*, BOOL, BOOL, BOOL);
extern void fnPromptDisk(int, char *);
extern char *fnStralloc(unsigned);
extern PSTR fnTruncPath(PSTR);
extern void fnBuildCmdLine(char *, char *);
extern BOOL DosMkPath(char *);
extern BOOL fnCheckFreeSpace(char *, int, BOOL);
extern BOOL ChkValidDir(char*);
extern void fnGetInfSwitches(void);
extern void FAR PASCAL farstrcat(LPSTR, LPSTR);


/****************************************************************************
 
 DSUDTECT.c
 
****************************************************************************/

extern int GetNetID(unsigned long *);
extern int GetDisplayID(void);
extern int GetKeybID(void);
extern void PrepareForStdMode(void);


/****************************************************************************
 
 DSUMAINT.c
 
****************************************************************************/

extern BOOL fnUpdateSysIni(unsigned, SYSINFTYPE  *);
extern long fnGetWinver(char *);
extern void fnMaintain(void);
extern BOOL fnProcessNetSection(char *, char *);
extern BOOL fnUpdateUserFonts(char *);
extern void fnStripList(char *, char *);
extern BOOL fnExplainProcedure(LPTEXTLINE, HELPSCREENS, PHOS);
extern BOOL fnGetSysIniDescString(char *, char *);
extern BOOL fnGetOldAppFonts(PDISPLAYTYPE);

/****************************************************************************

 DSUSYS.c 
 
****************************************************************************/

extern BOOL fnIniEdit(PSTR, PSTR, int, PSTR);
extern BOOL fnUpdSysIniLine(char* ,char *, char far*, BOOL);
extern BOOL fnUpdateWinIniLine(char* ,char *, char far*, BOOL);
extern BOOL fnAutoexecProcess(void);
extern void fnConstructSysIniLine(char*, char*, char far*, BOOL);
extern void fnTypeStrings(char *szType, char *szSubType, KEYBOARDTYPE *pKeyb);
extern void fnSpecial_Processing(void);
extern BOOL fnUpdDisplay(PDISPLAYTYPE pDisp);
extern PINF FindDescriptionString(char *pszSect, char *pszDesc,
                                  unsigned uField);
extern PINF DredgeUpSourceInfFile(char *pszSect, char *pszDescProfile,
                                  unsigned uField);
extern OHANDLE UseDisplaysInfFile(PDISPLAYTYPE pDisplay);
extern BOOL fnUpdCodepage(PDISPLAYTYPE pDisp);
extern BOOL fnUpdLanguage(PLANGTYPE pLang);
extern BOOL fnUpdMachine(PMACHINETYPE pMachine);
extern BOOL fnUpdNetwork(PNETWORKTYPE pNet);
extern BOOL fnUpdMouse(PMOUSETYPE pMouse);
extern BOOL fnUpdKeyboard(KEYBOARDTYPE *pKeyb);
extern BOOL fnUpdSysIniLines(char *szLHS, char *szRHS, char *szDesc);
extern BOOL fnGetIniRHS(char *, char *, char *, char *);

/****************************************************************************
 
 DSUINF.c 

****************************************************************************/

extern BOOL     RestoreSourceInfFile(PINF pinfOld, PINF pinfNew);
extern PINF     fnFillSystemSysInf(PMACHINETYPE pMachine);
extern void     fnLookupSystemInfo(char**);
extern unsigned fnFillInfStruct(PSYSINFTYPE, PHOS);
extern void     fnGetInfStrings(PINF, char*, char*, char far*, unsigned, unsigned);
extern BOOL     fnUpdateDisplayFiles(char far *, PDISPLAYTYPE);
extern void     ReadOEMFontSettings(PDISPLAYTYPE pDisplay);
extern BOOL     fnUpdateCodepageFiles(char far *, PDISPLAYTYPE);
extern unsigned fnChooseAltMachine(PSYSINFTYPE, unsigned);
extern int      fnGetCodepage(char*);
extern void     fnGetMouseFiles(char *, PMOUSETYPE);
extern void     fnGetNetFiles(char *, PNETWORKTYPE);
extern unsigned fnChooseAltDevice(PSYSINFTYPE, char **, LPTEXTLINE, 
                                  HELPSCREENS, unsigned, char *, unsigned);


/****************************************************************************
 
 DSUUPGRD.c
 
****************************************************************************/

extern BOOL fnPrepUpgrade(char *);
extern void fnMakeFileList(char*, char (*)[FILEMAX]);
extern BOOL fnUpdate3x(char *szPath);
extern BOOL fnDoWeUpgradeFile(char *, char *, char *, char *);
extern BOOL TranslateOldNames(PSYSINFTYPE, unsigned, PINF);
extern void fnFinalActions(PHOS);
extern void fnFinalLanmanActions(void);

/****************************************************************************
 
 DSUOEM.C
 
****************************************************************************/

extern BOOL fnSelectThirdPartyDriver(unsigned, PSYSINFTYPE);
extern BOOL fnSelectOEMmachine(PSYSINFTYPE);


/****************************************************************************
 
 DSUTSR.C
 
****************************************************************************/

extern int DetectBadTSR(WORD uFlags);


/****************************************************************************
 
 DSUSRCH.c
 
****************************************************************************/

extern void fnTruncFN(PSTR);
extern BOOL fnIsPCWorldDemo(char *);
extern BOOL fnSearchForOldWin3(PSTR);


/****************************************************************************

 ZOMBIE.C
 
****************************************************************************/

extern BOOL DestIsZombie(char *szZombiePath);
extern BOOL PromptForResurrection(char *szZombiePath);
extern int  ExplainZombie(char *szZombiePath);


/****************************************************************************
 
 DSUEXEC.asm
 
****************************************************************************/

extern FAR PASCAL DosExec(char*, char*, BOOL, char, char, int);


/****************************************************************************

 DSUMOUSE.asm
 
****************************************************************************/

extern int GetMouseID(void);


/****************************************************************************

 DSUNET.asm
 
****************************************************************************/

extern int ArcnetCardPresent(void);


/****************************************************************************

 DSUNET.asm
 
****************************************************************************/

extern int ArcnetCardPresent(void);


/****************************************************************************
 
 DSUHWTST.asm
 
****************************************************************************/

extern unsigned   fnGetProcessor(void);
extern int        VideoAdapter(void);
extern int        detect8514(void);
extern int        V7VGA(void);
extern int        EGAmemory(void);
extern BOOL       ChipTechVGA(void);
extern int        GetMachineID(void);
extern int        GetKeybID_Bytes(char[],BYTE);
extern BOOL       IsTsengLabsVGA(void);
extern BOOL       IsHP_EX_Bios(void);
extern BOOL       fnLocate_PS2adapter(int);
extern BOOL       fnIsMicroChannel(void);
extern unsigned   fnMouseDriverVer(void);
extern BOOL       fnHP_DIN(void);
extern unsigned   MotherBoardVideoSubsytem(void);
extern unsigned   GetPS2AdapterID(unsigned);
extern BOOL       IsCompaqAVGA(void);
extern BOOL       IsCDROMDriverInstalled(void);
extern BOOL       fnIsEnhancedKeyb(void);
extern void       DiskInsertBeep(void);
extern unsigned   fnIsWindowsRunning(void);

extern WORD	 XmsAllocate(WORD);
extern WORD	 XmsFree(WORD);
extern WORD	 XmsMove(WORD,DWORD,WORD,DWORD,DWORD);
extern WORD	 XmsLargestBlock(void);

extern BOOL	 IsVirtualMode(void);

/****************************************************************************
 
 DSUINST.asm
 
****************************************************************************/

extern void     fnSetHandlers(void);
extern void     fnRestoreHandlers(void);
extern unsigned fnMyGetc(void);
extern unsigned fnMyLookc(void);
extern void     fnFlushKeys(void);


/****************************************************************************
 
 DSUSCRN.asm
 
****************************************************************************/

extern void     FillArc(BYTE, BYTE, BYTE, BYTE, BYTE, unsigned);
extern void     SaveArc(BYTE, BYTE, BYTE, BYTE, LPSTR);
extern void     RestoreArc(BYTE, BYTE, BYTE, BYTE, LPSTR);
extern void     FInitScreenInternal(BOOL);
extern void     fnWriteln(char*);
extern void     PutAxAyCh(BYTE, BYTE, BYTE, unsigned);
extern void     TextOutAbs(BYTE,BYTE,LPSTR,unsigned short,unsigned short);
extern void     fnPutCursor(BYTE, BYTE);
extern void     EnableHardwareCursor(BYTE);
extern void     fnScroll(BYTE, BYTE, BYTE, BYTE, BYTE, BYTE);
extern void     fnRestoreVideoMode(void);
extern void     fnSaveVideoMode(void);


/****************************************************************************

 DSUCEMM.asm
 
****************************************************************************/

extern void fnEnableCEMM_MEMM(void);


/****************************************************************************

 DSUFASTD.asm
 
****************************************************************************/

extern int far GetHardDiskType(BOOL *);

/****************************************************************************

 DSUNET.asm ???
 
****************************************************************************/

unsigned long DetectMSNet(),
	      DetectLanman(),
	      DetectNovell(),
	      DetectBanyan(),
	      DetectIBMPCLP();
