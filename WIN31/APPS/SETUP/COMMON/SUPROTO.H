//
// suproto.h - Setup library function prototypes.
//

/* External functions from infparse.c */

extern PINF FAR PASCAL infLoadFile(int fh);
extern PINF FAR PASCAL infOpen(PSTR szInf);
extern void FAR PASCAL infClose(PINF pinf);
extern PINF FAR PASCAL infSetDefault(PINF pinf);
extern PINF FAR PASCAL infGetDefault(void);
extern PINF FAR PASCAL infFindSection(PINF pinf, PSTR szSection);
extern PINF FAR PASCAL infFindLastSection(PINF pinf, PSTR szSection);
extern BOOL FAR PASCAL infGetProfileString(PINF pinf,PSTR szSection,PSTR szItem,LPSTR szBuf,int iBufLen);
extern BOOL FAR PASCAL infParseField(PINF szData, int n, LPSTR szBuf, int iBufLen);
extern PINF FAR PASCAL infNextLine(PINF pinf);
extern int  FAR PASCAL infLineCount(PINF pinf);
extern BOOL FAR PASCAL infLookup(PSTR szInf, LPSTR szBuf, int iBufLen);
extern WORD FAR PASCAL FileCopy (LPSTR szSource, PSTR szDir, FPFNCOPY fpfnCopy, WORD fCopy);

#ifdef DOSONLY
extern void far *Myfmalloc(unsigned int );
extern void Myffree(void far *);
extern void far *Myfrealloc(void far *,unsigned int );
#endif

/* External functions from copy.c */

extern void FAR PASCAL fartonear(LPSTR, LPSTR);
extern int  FAR        DosCopy(PSTR, PSTR);
extern void FAR PASCAL catpath(LPSTR, LPSTR);
extern PSTR FAR PASCAL FileName(PSTR);
extern PSTR FAR PASCAL StripPathName(PSTR);
extern BOOL FAR PASCAL fnFindFile(char *);
extern BOOL FAR PASCAL FindAnyFile(char *);
extern BOOL FAR PASCAL FindNormalFile(char *);
extern BOOL FAR PASCAL PrivateDosCopy(char *, char *, BOOL);
extern BOOL            GetDiskPath(char , PSTR );

extern BOOL FAR PASCAL IsSpecialVerMismatch(PDOUBLE_VERINF );
extern BOOL FAR PASCAL ExpandFileName(PSTR szFile, PSTR szPath);

extern BOOL FAR PASCAL LoadVersion(LPSTR ,LPSTR *,DWORD *);
extern int  FAR PASCAL ExtractVerLanguages(LPSTR ,DWORD *);
extern BOOL FAR PASCAL ExtractVerField(LPSTR,LPSTR,DWORD , LPSTR,int);




/* functions from dos.asm */

extern void     FAR PASCAL BlockCopy(LPSTR, LPSTR, WORD);
extern int      FAR PASCAL DosFindFirst(LPFCB, LPSTR, WORD);
extern int      FAR PASCAL DosFindNext(LPFCB);
extern int      FAR PASCAL GetCurrentDrive(void);
extern int      FAR PASCAL SetCurrentDrive(int);
extern LONG     FAR PASCAL DosDiskFreeSpace(int);
extern int      FAR PASCAL DosCwd(LPSTR);
extern int      FAR PASCAL DosChDir(LPSTR);
extern int      FAR PASCAL DosMkDir(LPSTR);
extern int      FAR PASCAL DosValidDir(LPSTR szDir);
extern int      FAR PASCAL GetFixedDisks(int *);
extern int      FAR PASCAL GetCurrentVolume(LPSTR);
extern int      FAR PASCAL DosRemoveable(int);
extern int      FAR PASCAL DosExtError(void);
extern int      FAR PASCAL DosIsRemote(int);
extern int      FAR PASCAL MyReadWriteSector(void far *, int, int, int, int, int);
extern DWORD    FAR PASCAL DosMemory(void);
extern int      FAR PASCAL DosRename(LPSTR, LPSTR);
extern int      FAR PASCAL DosDelete(LPSTR);
extern BOOL     FAR PASCAL IsFileWritable(LPSTR);
extern int      FAR PASCAL DosSetFileNormal(LPSTR);
extern int      FAR PASCAL AddReadOnlyAttribute(LPSTR);
extern int      FAR PASCAL RemoveReadOnlyAttribute(LPSTR);
extern int      FAR PASCAL DosCreateFile(LPSTR);
extern WORD     FAR PASCAL DosVersion(void);
extern void     FAR PASCAL DosExit(WORD);
extern LPSTR    FAR PASCAL DosGetEnv(void);
extern DWORD    FAR PASCAL XmsVersion(void);
extern BOOL     FAR PASCAL XmsInstalled(void);
extern int      FAR PASCAL GetCodePage(void);
extern WORD     FAR PASCAL ExtendedMemory(void);
extern BOOL     FAR PASCAL fnGetFilePath(char*, char*);
extern unsigned FAR PASCAL GetBootDrive(void);
extern int      FAR PASCAL fnCarefullyOpenNewFile(LPSTR, BYTE);
extern BOOL     FAR PASCAL Check_VirtualMode(void);
extern BOOL     FAR PASCAL DosDosGetCanonicalDir(LPSTR,LPSTR);
extern BOOL     FAR PASCAL IsRamDrive(WORD);
extern unsigned FAR PASCAL GetDrvInfo(LPSTR);

//
// External functions from suuvcd.c
//

extern unsigned FAR PASCAL IsOriginalSetupIni(int, char *, char *, BOOL);
extern BOOL     FAR PASCAL MungeSetupIni(char *, int *, char *, char *);
extern BOOL     FAR PASCAL MungeShellDll(char *, char *, char *);
extern void     FAR PASCAL StripSpaces(char *);
extern char     FAR PASCAL AsciitoSix(char);
extern char     FAR PASCAL SixtoAscii(unsigned char);


/* External functions from config.c and configu.c
   These are also used within common itself. */

/* These functions used only in DOS half. */
extern LPSTR fnLoadFile(PSTR,unsigned,unsigned *);
extern LPSTR fnCopyBuf(LPSTR, LPSTR, unsigned);
extern int   fnLinelenl(LPSTR);
extern int   fnWriteFile(LPSTR szBuffer, int fh);
extern LPSTR fnMystrstr(LPSTR, LPSTR);
extern int   XlateAnsi850Str(char *);

/* These functions used only in WIN half. */
extern void  FAR PASCAL fnTweekMouse(PSTR,PSTR);
extern LPSTR FAR PASCAL Insert(LPSTR, LPSTR);

/* These functions used in both DOS and WIN half. */
extern int   FAR PASCAL strncmpinf(PSTR, LPSTR, int);
extern LPSTR FAR PASCAL fnNextConfigLine(LPSTR);
extern BOOL  FAR PASCAL ConfigFindRemove(LPSTR, PSTR, BOOL);
extern BOOL  FAR PASCAL ModifyConfigSys(PSTR, int);
extern void  FAR PASCAL ModifyDeviceEntry(PSTR, PSTR, PSTR, PSTR, WORD);

extern BOOL FAR PASCAL OpenBootFiles(void);
#ifndef DOSONLY
extern void FAR PASCAL CheckCompatibility(void);
extern void FAR PASCAL ModifyAutoexec(BOOL,FPFNERR);
#endif
extern int  FAR PASCAL UpdateBootFile(PSTR, BOOL, BOOL);
extern BOOL FAR PASCAL IsConfigDirty(void);
extern BOOL FAR PASCAL IsAutoexecDirty(void);
extern void FAR PASCAL ConfigIsDirty(void);
extern int  FAR PASCAL GetUnusedName(char *, char *);
extern void FAR PASCAL FreeAutoexecBuffer(void);
extern void FAR PASCAL FreeConfigBuffer(void);
extern BOOL FAR PASCAL QMaxError(void);

/* External functions from exe.c */

extern BOOL FAR PASCAL GetExeInfo(PSTR szFile, VOID *pBuf, int nBuf, WORD fInfo);

/* External functions from lstr.c - only supplied for DOS Setup */

#ifndef WM_USER
   extern int   lstrlen(LPSTR lpsz);
   extern LPSTR lstrcpy(LPSTR lpszDest, LPSTR lpszSource);
   extern LPSTR lstrcat(LPSTR lpszFirst, LPSTR lpszSecond);
   extern int   lstrcmp(LPSTR lpszFirst, LPSTR lpszSecond);
   extern int   lstrcmpi(LPSTR lpszFirst, LPSTR lpszSecond);
#endif

extern LPSTR lstrstri(LPSTR lpszSrcStr, LPSTR lpszSearchStr);
extern int   lstrcmpni(LPSTR lpszFirst, LPSTR lpszSecond, int nCount);
extern LPSTR lstrchr(LPSTR lpsz, char ch);
extern LPSTR MyLstrcpyn(LPSTR lpszDest, LPSTR lpszSource, int nCount);
extern LPSTR lmemcpy(LPSTR lpDest, LPSTR lpSource, int nCount);
extern LPSTR lmemcpyb(LPSTR lpDest, LPSTR lpSource, int nCount);
extern int   lmemcmp(LPSTR lpDest, LPSTR lpSource, int nCount);

extern void *memsearch(void *pString, void *lpBase, int nCount, int width,
                      BOOL ( *fnComp)(void *,void *));
