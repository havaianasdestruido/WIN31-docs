/* lfn.h -
 *
 *  declaration of lfn aware functions
 */

#ifdef LFN

#define CCHMAXFILE	260		    // max size of a long name

#define FILE_83_CI	0
#define FILE_83_CS	1
#define FILE_LONG	2

#define LFN_ERROR_SUCCESS	0
#define LFN_ERROR_OOM		8

/* we need to add an extra field to distinguish DOS vs. LFNs
 */
typedef struct _lfndta
  {
    BOOL fLong;
    HANDLE hMem;
    BYTE rgbReserved[21];
    BYTE Attrib;
    WORD Time;
    WORD Date;
    DWORD Length;
    BYTE szName[CCHMAXFILE];
  } LFNDTA, FAR * LPLFNDTA, * PLFNDTA;

void FAR PASCAL LFNInit( void );
void FAR PASCAL InvalidateVolTypes( void );

WORD FAR PASCAL GetNameType(LPSTR);
BOOL FAR PASCAL IsLFN(PSTR pName);
BOOL FAR PASCAL IsLFNDrive(WORD);

WORD FAR PASCAL WFFindFirst(LPLFNDTA,LPSTR,WORD);
WORD FAR PASCAL WFFindNext(LPLFNDTA);
WORD FAR PASCAL WFFindClose(LPLFNDTA);

WORD FAR PASCAL WFMKDir(PSTR);
WORD FAR PASCAL WFRMDir(PSTR);
WORD FAR PASCAL WFRemove(PSTR);
WORD FAR PASCAL WFMove(PSTR,PSTR);
WORD FAR PASCAL WFCopy(PSTR,PSTR);
WORD FAR PASCAL WFGetAttr(PSTR);
WORD FAR PASCAL WFSetAttr(PSTR,WORD);
BOOL FAR PASCAL WFIsDir(PSTR);
BOOL FAR PASCAL LFNMergePath(PSTR,PSTR);

BOOL FAR PASCAL IsLFNSelected(void);

#else

// DOS lfn crap

/* dos crap */

#define LFNDTA		DOSDTA 
#define PLFNDTA		PDOSDTA
#define LPLFNDTA	LPDOSDTA

#define WFFindFirst(dta, str, w)	DosFindFirst(dta, str, w)
#define WFFindNext(dta)			DosFindNext(dta)
#define WFFindClose(dta)
#define LFNInit()
#define InvalidateVolTypes()
#define GetNameType(path)		FILE_83_CI
#define IsLFN(foo)			FALSE
#define WFMKDir(lp)			MKDir(lp)
#define WFRMDir(lp)			RMDir(lp)
#define WFRemove(lp)			FileRemove(lp)
#define WFMove(from,to) 		FileMove(from,to)
#define WFCopy(from,to) 		FileCopy(from,to)
#define WFGetAttr(lp)			GetFileAttributes(lp)
#define WFSetAttr(lp,w) 		SetFileAttributes(lp,w)
#define WFIsDir(lp)			IsDirectory(lp)

#endif
