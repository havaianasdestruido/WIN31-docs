
//	-	-	-	-	-	-	-	-	-

//	MEGASTUB.C:  i.e. TEST.C munged to copy the megasort interface

//	-	-	-	-	-	-	-	-	-

#define H_LLFILE
#define NOMINMAX
#define H_SORT
#define H_STR
#include <help.h>

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <io.h>
#include <sys\types.h>
#include <sys\stat.h>
#include <string.h>
#include <errno.h>

#ifndef SLOW
#define STRTAB
#endif
#include "sort.h"

//	-	-	-	-	-	-	-	-	-

/*
#define fTrue	 1
#define fFalse	 0

#define	PRIVATE	static
#define	NEAR	near

//	-	-	-	-	-	-	-	-	-

#define	CDECL	cdecl
#define	PASCAL	pascal

typedef	unsigned char	BYTE;
typedef	unsigned short	WORD;
typedef	unsigned long	DWORD;
typedef	short	BOOL;
typedef WORD	RC;
typedef unsigned char far *SZ;
*/

//	-	-	-	-	-	-	-	-	-

#ifdef	STRTAB
extern unsigned char cdecl mpchordNorm[];
extern unsigned char cdecl mpchordScan[];
unsigned char cdecl mpchordIdentity[] = {
  	  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,
 	 10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
 	 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
 	 30, 31, 32, 33, 34, 35, 36, 37, 38, 39,
 	 40, 41, 42, 43, 44, 45, 46, 47, 48, 49,
 	 50, 51, 52, 53, 54, 55, 56, 57, 58, 59,
 	 60, 61, 62, 63, 64, 65, 66, 67, 68, 69,
 	 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
 	 80, 81, 82, 83, 84, 85, 86, 87, 88, 89,
 	 90, 91, 92, 93, 94, 95, 96, 97, 98, 99,
	100,101,102,103,104,105,106,107,108,109,
	110,111,112,113,114,115,116,117,118,119,
	120,121,122,123,124,125,126,127,128,129,
	130,131,132,133,134,135,136,137,138,139,
	140,141,142,143,144,145,146,147,148,149,
	150,151,152,153,154,155,156,157,158,159,
	160,161,162,163,164,165,166,167,168,169,
	170,171,172,173,174,175,176,177,178,179,
	180,181,182,183,184,185,186,187,188,189,
	190,191,192,193,194,195,196,197,198,199,
	200,201,202,203,204,205,206,207,208,209,
	210,211,212,213,214,215,216,217,218,219,
	220,221,222,223,224,225,226,227,228,229,
	230,231,232,233,234,235,236,237,238,239,
	240,241,242,243,244,245,246,247,248,249,
	250,251,252,253,254,255
};

#else	//!STRTAB
int	CDECL NCmp(
	char **	a,
	char **	b)
{
	return strcmp(*a, *b);
}

int	CDECL NCmpi(
	char **	a,
	char **	b)
{
	return WCmpiSz(*a, *b);
}

int	CDECL NCmpiScan(
	char **	a,
	char **	b)
{
	return WCmpiScandSz(*a, *b);
}

#endif // defined (STRTAB)

static FILE *pfOut;

PRIVATE	short NEAR PASCAL RcMapErrno(
	void)
{
	switch (errno) {
	case EEXIST:
		return rcEXISTS;
	case ENOENT:
		return rcNO_EXISTS;
	case EINVAL:
		return rcINVALID;
	case EBADF:
		return rcBAD_HANDLE;
	case EACCES:
		return rcNO_PERMISSION;
	case ENOSPC:
		return rcDISK_FULL;
	case EMFILE:
		return rcNO_FILE_HANDLES;
	}
	return rcFAILURE;
}

BOOL PASCAL FEnum(
	void *	pRec,
	void *	pUser)
{
	if (fputs((char *)pRec, pfOut) == 0)
		return fTrue;
	else
		{
		nSortError = rcDISK_FULL;
		return fFalse;
		}
}

RC PASCAL RcSortFm(
	FM	fmInFile,
	FM	fmOutFile,
	KT	kt)
{
	BYTE	auc[cbMAX_REC_SIZE];
	void *	pspb;
	FILE	*pf;
	RC	rcSort = 1;
	int	fid;
	SZ	szInFile;
	SZ	szOutFile;
	int	cb;
	RC	rc;
#ifdef	STRTAB
	char *  rgbStrTab;
#else
	int	(CDECL * pfnNSortCmp)(
		const void *,
		const void *));
#endif


#ifdef	STRTAB
	if (kt == KT_SZI)
		rgbStrTab = mpchordNorm;
	else if (kt == KT_SZISCAND)
		rgbStrTab = mpchordScan;
	else
		rgbStrTab = mpchordIdentity;

	if ((pspb = PInitSort(rgbStrTab)) == NULL) {
#else
	if (kt == KT_SZI)
		pfnNSortCmp = NCmpi;
	else if (kt == KT_SZISCAN)
		pfnNSortCmp = NCmpiScan;
	else
		pfnNSortCmp = NCmp;

	if ((pspb = PInitSort(pfnNSortCmp)) == NULL) {
#endif
		return RcSortError();
	}

	szInFile = (SZ)malloc((size_t) cb = CbPartsFm(fmInFile, partAll));
	(void)SzPartsFm(fmInFile, szInFile, cb, partAll);
	szOutFile = (SZ)malloc((size_t) cb = CbPartsFm(fmOutFile, partAll));
	(void)SzPartsFm(fmOutFile, szOutFile, cb, partAll);

	if ((fid = open(szInFile, O_RDONLY|O_TEXT)) == -1) {
		VEndSort(pspb);
		rc = RcMapErrno();
		goto so_long;
	}
	if ((pf = fdopen(fid, "rt")) == NULL) {
		VEndSort(pspb);
		rc = rcOUT_OF_MEMORY;
		goto so_long;
	}
	for (;;) {
		short	nLen;

		if (fgets(auc, cbMAX_REC_SIZE - 4, pf) != auc)
			break;
		if ((nLen = strlen(auc)) > 0)	// Should never fail.
			if (auc[nLen - 1] != '\n') {
				strcat(auc, "\n");
				nLen++;
			}
		if (!FSortRec(pspb, nLen + 1, auc)) {
			fclose(pf);
			VEndSort(pspb);
			rc = RcSortError();
			goto so_long;
		}
	}
	fclose(pf);

	if ((fid = open(szOutFile, O_WRONLY|O_TEXT|O_CREAT, S_IREAD|S_IWRITE)) == -1) {
		VEndSort(pspb);
		rc = RcMapErrno();
		goto so_long;
	}
	if ((pfOut = fdopen(fid, "wt")) == NULL) {
		VEndSort(pspb);
		close( fid );
		unlink( szOutFile );
		rc = rcOUT_OF_MEMORY;
		goto so_long;
	}
	if (FEnumSortedRecs(pspb, FEnum, NULL, fFalse)) {
		VEndSort(pspb);
		if (fclose(pfOut)) {
			rc = RcMapErrno();
			unlink(szOutFile);
		} else
			rc = 0;
		goto so_long;
	}
	VEndSort(pspb);
	fclose( pfOut );
	unlink( szOutFile );
	rc = RcSortError();

so_long:
	free(szInFile);
	free(szOutFile);
	return rc;
}
