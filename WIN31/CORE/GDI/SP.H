typedef WORD HJCB;

#define HToJCB(h)	(h >> 1)
#define JCBToH(j)	(j << 1)

#define FASTCALL _fastcall

typedef DWORD (FAR *DWORDFARPROC)();


extern DWORD (FAR PASCAL *GetCurTime)(void);
extern DWORD (FAR PASCAL *SendMsg)(HWND, WORD, WORD, DWORD);
extern int   (FAR PASCAL *MsgBox)(HWND, LPSTR, LPSTR, WORD);
extern int   (FAR PASCAL *PostMsg)(HWND, WORD, WORD, DWORD);
extern int   (FAR PASCAL *WNetOpen)(LPSTR, LPSTR, WORD, WORD FAR *);
extern int   (FAR PASCAL *WNetClose)(WORD, LPSTR, LPSTR);
extern int   (FAR PASCAL *GetFilePortName)(LPSTR);
extern int   (FAR PASCAL *WriteCom)(int, LPSTR, int);
extern int   (FAR PASCAL *OpenCom)(LPSTR, WORD, WORD);
extern int   (FAR PASCAL *CloseCom)(WORD);
extern int   (FAR PASCAL *GetComState)(WORD, DCB FAR *);
extern int   (FAR PASCAL *SetComState)(DCB FAR *);
extern int   (FAR PASCAL *FlushCom)(WORD, WORD);
extern int   (FAR PASCAL *EscapeComFunction)(WORD, WORD);
extern int   (FAR PASCAL *GetComError)(WORD, COMSTAT FAR *);
#ifdef DEBUG
extern int   (FAR cdecl  *wsp)(LPSTR, LPSTR, ...);
#endif
extern JCBQ ports[];
extern unsigned long DiskAvail;
extern HWND	hwndSpooler;
extern short	listedportcnt;
extern BOOL	bUseSpooler;
extern BOOL	bSpoolNetPorts;
extern BOOL 	bPrintWithDosCalls;
extern long	dnsTimeout;
extern long	txTimeout;
extern char TempDrive;
extern int CommError;

#define	CODESEG		_based(_segname("_CODE"))

extern char szNil[];
extern char szUser[];
extern char szDevices[];
extern char szWindows[];
extern char szDNS[];
extern char szTX[];
extern char szPorts[];
extern char szFile[];
extern char szUntitled[];
extern char szSpl[];
extern char szTemp[];
extern char szSpooler[];
extern char szYes[];
extern char szNo[];
extern char szSpoolerTag[];
extern char CODESEG szErrorGeneral[];
extern char CODESEG szErrorOOP[];
extern char CODESEG szErrorDNS[];
extern char CODESEG szErrorTX[];

void  far pascal GetPortTimeouts(JCBQ * port);
short API EndSpoolPage(HANDLE hJCB);
short API StartSpoolPage(HANDLE hJCB);
HWND  NEAR PASCAL LoadSpooler(void);
void  NEAR PASCAL FreeAll(HANDLE hJCB, JCB far *jcb);
void  NEAR PASCAL lstrncpy(LPSTR dst, LPSTR src, int n);
short NEAR PASCAL WriteFile(JCB FAR *lpJcb, PAGE FAR *lpPg, LPSTR lpStr, short n);
void  NEAR PASCAL FlushFile(JCB FAR *lpJcb);
BOOL  NEAR FASTCALL IsValidJCB(HANDLE hJCB);
int   NEAR PASCAL SendToFile(JCB FAR *lpJcb, short fn, LPSTR lpStr, short cch);

void  FAR PASCAL copy_port_name(LPSTR ptr, LPSTR dst);
BOOL  FAR PASCAL IsCharDevice(WORD handle);
int   FAR PASCAL SetupPortTable(short init);
short FAR PASCAL OutOfDiskHandler(HANDLE, LPSTR, short, short);
short FAR PASCAL FindAllPorts(void);
void  FAR PASCAL FindPrinterNames(LPSTR buf);
short FAR PASCAL FindAllPorts(void);
short FAR PASCAL FindPort(short, short);
int   FAR PASCAL OpenPort(LPSTR lpsz);
BOOL  FAR PASCAL ClosePort(PORT *port);
void  FAR PASCAL ResetPort(PORT *port);
int   FAR PASCAL WritePort(PORT *port, LPSTR lpsz, unsigned cch);

ATOM far PASCAL GDIFindAtom(LPSTR);
ATOM far PASCAL GDIAddAtom(LPSTR);
ATOM far PASCAL GDIDeleteAtom(ATOM);
WORD far PASCAL GDIGetAtomName(ATOM, LPSTR, int);
int  FAR PASCAL atoi(LPSTR lpnum);
short FAR PASCAL GiveMeThePrinterAtom(HDC hDC);	// in prntctl.c
