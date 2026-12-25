
//	-	-	-	-	-	-	-	-	-

//	SORT.C

//	-	-	-	-	-	-	-	-	-

#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <sys\types.h>
#include <sys\stat.h>
#include "sort.h"

//	-	-	-	-	-	-	-	-	-

#define	TRUE	1
#define	FALSE	0

#define	PRIVATE	static
#define	NEAR	near

//	-	-	-	-	-	-	-	-	-

#define	CDECL	cdecl
#define	PASCAL	pascal

typedef	unsigned char	BYTE;
typedef	unsigned short	WORD;
typedef	unsigned long	DWORD;
typedef	short	BOOL;

typedef	WORD	CB;
typedef	DWORD	LCB;
typedef	WORD	CPB;
typedef	DWORD	LFO;
typedef	short	CMB;
typedef	BYTE *	PB;
typedef	short	CPMB;

//	-	-	-	-	-	-	-	-	-

short nSortError;

//	-	-	-	-	-	-	-	-	-

#define	cbDB_SIZE	((CB)8000)

typedef	struct	DataBlock {
	BYTE	argbData[cbDB_SIZE];
	struct	DataBlock *
		pdbNext;
}	DB,
	* PDB;

//	-	-	-	-	-	-	-	-	-

#define	cpbMAX_SORT_PTRS	12000
#define	cpbMIN_SORT_PTRS	4500
#define	cpbINCREMENT	500

typedef	struct	MemInfo {
	PDB	pdbRoot;		// Pointer to the first data block.
					//  This is only valid until the merge
					//  block has been flushed to disk, at
					//  which point this chain is cleared
					//  out and this field is set to NULL.
	PB *	rgpbElements;		// Pointer to an array of pointers to
					//  data block memory.  Each of these
					//  pointers points to an element.
	CPB	cpbElements;		// Number of elements in the above
					//  array ("rgpbElements").
	CPB	cpbMaxElements;		// Number of elements that can be in
					//  "rgpbElements".
	CPB	ipbCur;			// Index of "current" element of
					//  "rgpbElements", which will be used
					//  during the merge phase.
	CB	ibDbIndex;		// Index into current data block.
}	MI,
	* PMI;

//	-	-	-	-	-	-	-	-	-

#define	cbMIN_IBUF_SIZE	1024

#define	cbIBUF_SIZE	(cbMIN_IBUF_SIZE + cbMAX_REC_SIZE + sizeof(CB))

typedef	struct	DiskInfo {
	PB	rgbIBuf;		// During a file-based merge, the
					//  input buffer.
	CB	cbIBuf;			// During a file-based merge, the
					//  number of bytes in the input
					//  buffer.
	CB	ibCur;			// Current index into input buffer.
	LFO	lfoStart;
	LFO	lfoEnd;
	struct	TempFileInfo *	ptfi;
}	DI,
	* PDI;

//	-	-	-	-	-	-	-	-	-

typedef	short	MBT;

#define	mbtMEM	0
#define	mbtDISK	1

typedef	struct	MergeBlock {
	PB	pbCur;			// During either a disk or memory
					//  based merge, this is always a
					//  pointer to the current element.
	MBT	mbt;
	union	{
		DI	di;
		MI	mi;
	};
}	MB,
	* PMB,
	** PPMB;

//	-	-	-	-	-	-	-	-	-

#define	cmbBLOCKS_PER_LEVEL	16

typedef	struct	TempFileInfo {
	BYTE	*pszTempName;
	LCB	lcbLength;
	short	hFile;
	CMB	cmbSize;
	MB	argmb[cmbBLOCKS_PER_LEVEL];
}	TFI,
	* PTFI;

//	-	-	-	-	-	-	-	-	-

#define	cbOBUF	(CB)1024

#define	ctfiLEVELS		4
#define	cpmbQUEUE_SIZE	(cmbBLOCKS_PER_LEVEL * ctfiLEVELS + 2)

typedef	struct	SortParamBlock {
#ifdef	HC
	PB	rgchStrTab;
#endif
#ifdef	MSL
#endif
#ifdef	TEXT
#endif
#ifdef	SLOW
	int	(CDECL * pfnNSortCmp)(
		const void *,
		const void *);
#endif
	MB	mbMem;
	TFI	argtfi[ctfiLEVELS];
	PTFI	ptfiO;
	PB	rgbOBuf;
	CB	ibOBuf;
}	SPB,
	* PSPB;

//	-	-	-	-	-	-	-	-	-

#ifdef	HC

void	PASCAL VQsort(
	PB *	ppch,
	PB	rgchStrTab,
	short	cNum);

#endif

//	-	-	-	-	-	-	-	-	-

#ifdef	MSL

void	PASCAL VQsort(
	PB *	ppch,
	short	cNum);

#endif

//	-	-	-	-	-	-	-	-	-

#ifdef	TEXT

void	PASCAL VQsort(
	PB *	ppch,
	short	cNum);

#endif

//	-	-	-	-	-	-	-	-	-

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
#ifdef DEBUG
        printf("RcMapErrno: errno == %d.\n", errno);
#endif
	return rcFAILURE;
}

//	-	-	-	-	-	-	-	-	-

#define	nLM_OK		0
#define	nLM_EOF		1
#define	nLM_ERROR	2

PRIVATE	short NEAR PASCAL NLoadMb(
	PSPB	pspb,
	PMB	pmb)
{
	if (pmb->mbt == mbtMEM) {
		if (pmb->mi.ipbCur >= pmb->mi.cpbElements)
			return nLM_EOF;
		if (!pmb->mi.ipbCur)
#ifdef	HC
			VQsort(pmb->mi.rgpbElements,
				pspb->rgchStrTab,
				pmb->mi.cpbElements);
#endif
#ifdef	MSL
			VQsort(pmb->mi.rgpbElements,
				pmb->mi.cpbElements);
#endif
#ifdef	TEXT
			VQsort(pmb->mi.rgpbElements,
				pmb->mi.cpbElements);
#endif
#ifdef	SLOW
			qsort(pmb->mi.rgpbElements, pmb->mi.cpbElements,
				sizeof(PB), pspb->pfnNSortCmp);
#endif
		pmb->pbCur = pmb->mi.rgpbElements[pmb->mi.ipbCur++];
		return nLM_OK;
	}
	if ((pmb->di.ibCur + sizeof(CB) > pmb->di.cbIBuf) ||
		(pmb->di.ibCur + *(CB *)(pmb->di.rgbIBuf +
		pmb->di.ibCur) > pmb->di.cbIBuf)) {
		CB	cbCopy;

		if ((cbCopy = pmb->di.cbIBuf - pmb->di.ibCur) != 0)
			memcpy(pmb->di.rgbIBuf, pmb->di.rgbIBuf +
				pmb->di.ibCur, cbCopy);
		pmb->di.ibCur = 0;
		pmb->di.cbIBuf = cbCopy;
		if (pmb->di.cbIBuf < cbIBUF_SIZE) {
			if (pmb->di.lfoStart < pmb->di.lfoEnd) {
				CB	cbRead;
				CB	cbReallyRead;

				cbRead = cbIBUF_SIZE - pmb->di.cbIBuf;
				if ((LFO)cbRead > pmb->di.lfoEnd -
					pmb->di.lfoStart)
					cbRead = (CB)(pmb->di.lfoEnd -
						pmb->di.lfoStart);
				if (lseek(pmb->di.ptfi->hFile,
					pmb->di.lfoStart,
					SEEK_SET) == -1L) {
					nSortError = RcMapErrno();
#ifdef	DEBUG
					printf("FLoadMb: can't seek.\n");
#endif
exit00:					return nLM_ERROR;
				}
				cbReallyRead = read(pmb->di.ptfi->hFile,
					pmb->di.rgbIBuf + pmb->di.cbIBuf,
					cbRead);
				if (cbReallyRead == (CB)-1) {
					nSortError = RcMapErrno();
#ifdef	DEBUG
					printf("FLoadMb: read error.\n");
#endif
					goto exit00;
				} else if (cbReallyRead != cbRead) {
					nSortError = rcFAILURE;
#ifdef	DEBUG
					printf("FLoadMb: can't read.\n");
#endif
					goto exit00;
				}
				pmb->di.lfoStart += cbRead;
				pmb->di.cbIBuf += cbRead;
			}
		}
	}
	if (pmb->di.ibCur >= pmb->di.cbIBuf)
		return nLM_EOF;
	pmb->pbCur = pmb->di.rgbIBuf + pmb->di.ibCur + sizeof(CB);
	pmb->di.ibCur += *(CB *)(pmb->di.rgbIBuf + pmb->di.ibCur);
	return nLM_OK;
}

//	-	-	-	-	-	-	-	-	-

#ifdef	HC

void	PASCAL VUpQueue(
	PPMB	rgpmbQueue,
	PB	rgchStrTab,
	CPMB	ipmbNew);

#endif

//	-	-	-	-	-	-	-	-	-

#ifdef	MSL

void	PASCAL VUpQueue(
	PPMB	rgpmbQueue,
	CPMB	ipmbNew);

#endif

//	-	-	-	-	-	-	-	-	-

#ifdef	TEXT

void	PASCAL VUpQueue(
	PPMB	rgpmbQueue,
	CPMB	ipmbNew);

#endif

//	-	-	-	-	-	-	-	-	-

#ifdef	SLOW

PRIVATE	void NEAR PASCAL VUpQueue(
	PSPB	pspb,
	PPMB	rgpmbQueue,
	CPMB	ipmbNew)
{
	CPMB	ipmbVacant;

	ipmbVacant = ipmbNew + 1;
	rgpmbQueue[ipmbVacant] = rgpmbQueue[ipmbNew++];
	for (;;) {
		if (ipmbNew < 2)
			break;
		if ((*pspb->pfnNSortCmp)((void **)&rgpmbQueue[
			ipmbNew / 2 - 1]->pbCur,
			(void **)&rgpmbQueue[ipmbVacant]->pbCur) < 0)
			break;
		rgpmbQueue[ipmbNew - 1] = rgpmbQueue[ipmbNew / 2 - 1];
		ipmbNew /= 2;
	}
	rgpmbQueue[ipmbNew - 1] = rgpmbQueue[ipmbVacant];
}

#endif

//	-	-	-	-	-	-	-	-	-

#ifdef	HC

void	PASCAL VDownQueue(
	PPMB	rgpmbQueue,
	PB	rgchStrTab,
	short	cpmbQueueSize);

#endif

//	-	-	-	-	-	-	-	-	-

#ifdef	MSL

void	PASCAL VDownQueue(
	PPMB	rgpmbQueue,
	short	cpmbQueueSize);

#endif

//	-	-	-	-	-	-	-	-	-

#ifdef	TEXT

void	PASCAL VDownQueue(
	PPMB	rgpmbQueue,
	short	cpmbQueueSize);

#endif

//	-	-	-	-	-	-	-	-	-

#ifdef	SLOW

PRIVATE	void NEAR PASCAL VDownQueue(
	PSPB	pspb,
	PPMB	rgpmbQueue,
	CPMB	cpmbQueueSize)
{
	register short	j;
	register short	k;

	rgpmbQueue[cpmbQueueSize] = rgpmbQueue[0];
	for (k = 1;;) {
		if (k > cpmbQueueSize / 2)
			break;
		j = k * 2;
		if (j < cpmbQueueSize)
			if ((*pspb->pfnNSortCmp)(
				(void **)&rgpmbQueue[j - 1]->pbCur,
				(void **)&rgpmbQueue[j]->pbCur) > 0)
				j++;
		if ((*pspb->pfnNSortCmp)(
			(void **)&rgpmbQueue[cpmbQueueSize]->pbCur,
			(void **)&rgpmbQueue[j - 1]->pbCur) <= 0)
			break;
		rgpmbQueue[k - 1] = rgpmbQueue[j - 1];
		k = j;
	}
	rgpmbQueue[k - 1] = rgpmbQueue[cpmbQueueSize];
}

#endif

//	-	-	-	-	-	-	-	-	-

PRIVATE	void NEAR PASCAL VRemoveHead(
#ifdef	SLOW
	PSPB	pspb,
#endif
	PPMB	rgpmbQueue,
#ifdef	HC
	PB	rgchStrTab,
#endif
	CPMB	cpmbQueueSize)
{
	rgpmbQueue[0] = rgpmbQueue[--cpmbQueueSize];
	if (cpmbQueueSize > 0)
#ifdef	HC
		VDownQueue(rgpmbQueue, rgchStrTab, cpmbQueueSize);
#endif
#ifdef	MSL
		VDownQueue(rgpmbQueue, cpmbQueueSize);
#endif
#ifdef	TEXT
		VDownQueue(rgpmbQueue, cpmbQueueSize);
#endif
#ifdef	SLOW
		VDownQueue(pspb, rgpmbQueue, cpmbQueueSize);
#endif
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	short NEAR PASCAL NEnqueue(
	PSPB	pspb,
	PPMB	rgpmbQueue,
	PMB	pmb,
	short	cpmbQueueSize)
{
	if (pmb->mbt == mbtMEM)
		pmb->mi.ipbCur = 0;
	else
		pmb->di.ibCur = 0;
	switch (NLoadMb(pspb, pmb)) {
	case nLM_OK:
		rgpmbQueue[cpmbQueueSize] = pmb;
#ifdef	HC
		VUpQueue(rgpmbQueue, pspb->rgchStrTab, cpmbQueueSize++);
#endif
#ifdef	MSL
		VUpQueue(rgpmbQueue, cpmbQueueSize++);
#endif
#ifdef	TEXT
		VUpQueue(rgpmbQueue, cpmbQueueSize++);
#endif
#ifdef	SLOW
		VUpQueue(pspb, rgpmbQueue, cpmbQueueSize++);
#endif
		break;
	case nLM_ERROR:
#ifdef	DEBUG
		printf("NEnQueue: Can't load element.\n");
#endif
		return -1;
	}
	return cpmbQueueSize;
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	BOOL NEAR PASCAL FRealEnumSortedRecs(
	PSPB	pspb,
	BOOL	(PASCAL * pFEnum)(
		const void *	pRec,
		void *	pUser),
	void *	pUser,
	PPMB	rgpmbQueue,
	CPMB	cpmbQueueSize)
{
	PMB	pmbBest;

	for (; cpmbQueueSize;) {
		pmbBest = rgpmbQueue[0];
		if (!(*pFEnum)(pmbBest->pbCur, pUser)) {
#ifdef	DEBUG
			printf("FRealEnumSortedRecs: User func failed.\n");
#endif
exit00:			return FALSE;
		}
		switch (NLoadMb(pspb, pmbBest)) {
		case nLM_OK:
#ifdef	HC
			VDownQueue(rgpmbQueue, pspb->rgchStrTab,
				cpmbQueueSize);
#endif
#ifdef	MSL
			VDownQueue(rgpmbQueue, cpmbQueueSize);
#endif
#ifdef	TEXT
			VDownQueue(rgpmbQueue, cpmbQueueSize);
#endif
#ifdef	SLOW
			VDownQueue(pspb, rgpmbQueue, cpmbQueueSize);
#endif
			break;
		case nLM_EOF:
#ifdef	HC
			VRemoveHead(rgpmbQueue, pspb->rgchStrTab,
				cpmbQueueSize--);
#endif
#ifdef	MSL
			VRemoveHead(rgpmbQueue, cpmbQueueSize--);
#endif
#ifdef	TEXT
			VRemoveHead(rgpmbQueue, cpmbQueueSize--);
#endif
#ifdef	SLOW
			VRemoveHead(pspb, rgpmbQueue, cpmbQueueSize--);
#endif
			break;
		case nLM_ERROR:
#ifdef	DEBUG
			printf("FRealEnumSortedRecs: Can't re-load "
				"element.\n");
#endif
			goto exit00;
		}
	}
	return TRUE;
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	BOOL NEAR PASCAL FFlushSq(
	PSPB	pspb)
{
	if (pspb->ibOBuf) {
		CB	cbWrote;

		cbWrote = write(pspb->ptfiO->hFile,
			pspb->rgbOBuf, pspb->ibOBuf);
		if (cbWrote == (CB)-1) {
			nSortError = RcMapErrno();
#ifdef	DEBUG
			printf("FFlushSq: can't write %d.\n", pspb->ibOBuf);
#endif
			return FALSE;
		} else if (cbWrote != pspb->ibOBuf) {
			nSortError = rcDISK_FULL;
#ifdef	DEBUG
			printf("FFlushSq: disk full.\n");
#endif
			return FALSE;
		}
		pspb->ptfiO->lcbLength += pspb->ibOBuf;
		pspb->ibOBuf = 0;
	}
	return TRUE;
}

//	-	-	-	-	-	-	-	-	-

BOOL PASCAL FSqueezeFunc(
	void *	pRec,
	PSPB	pspb)
{
	CB	cbRecLen;

	(PB)pRec -= sizeof(CB);
	cbRecLen = *(CB *)pRec;
	for (; cbRecLen;) {
		CB	cbBite;

		if ((cbBite = (cbRecLen < cbOBUF - pspb->ibOBuf) ?
			cbRecLen : cbOBUF - pspb->ibOBuf) != 0) {
			memcpy(pspb->rgbOBuf + pspb->ibOBuf, pRec, cbBite);
			pspb->ibOBuf += cbBite;
			(PB)pRec += cbBite;
			cbRecLen -= cbBite;
		}
		if (cbRecLen)
			if (!FFlushSq(pspb)) {
#ifdef	DEBUG
				printf("FSqueezeFunc: can't flush.\n");
#endif
				return FALSE;
			}
	}
	return TRUE;
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	void NEAR PASCAL VFreeDbChain(
	PDB	pdb)
{
	for (; pdb != NULL;) {
		PDB	pdbNext;

		pdbNext = pdb->pdbNext;
		free(pdb);
		pdb = pdbNext;
	}
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	void NEAR PASCAL VStripMb(
	PMB	pmb)
{
	if (pmb->mbt == mbtMEM) {
		if (pmb->mi.pdbRoot != NULL) {
			VFreeDbChain(pmb->mi.pdbRoot);
			pmb->mi.pdbRoot = NULL;
		}
		if (pmb->mi.rgpbElements != NULL) {
			free(pmb->mi.rgpbElements);
			pmb->mi.rgpbElements = NULL;
		}
	} else {
		if (pmb->di.rgbIBuf != NULL) {
			free(pmb->di.rgbIBuf);
			pmb->di.rgbIBuf = NULL;
		}
	}
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	BOOL NEAR PASCAL FResetFile(
	PTFI	ptfi)
{
	ptfi->lcbLength = 0L;
	if (ptfi->hFile == -1) {
		if ((ptfi->pszTempName = tempnam(NULL, "~hc")) == NULL) {
#ifdef	DEBUG
			printf("FResetFile: can't get temp name.\n");
#endif
			nSortError = rcOUT_OF_MEMORY;	// Don't know how to
						//  distinguish between out
						//  of memory and "already
						//  exists".
exit00:			return FALSE;
		}
		unlink(ptfi->pszTempName);
		if ((ptfi->hFile = open(ptfi->pszTempName,
			O_RDWR | O_CREAT | O_BINARY |
			O_TRUNC, S_IREAD | S_IWRITE)) == -1) {
			nSortError = RcMapErrno();
#ifdef	DEBUG
			printf("FResetFile: can't create.\n");
#endif
			goto exit00;
		}
	} else if (lseek(ptfi->hFile, 0L, SEEK_SET) == -1L) {
		nSortError = RcMapErrno();
#ifdef	DEBUG
		printf("FResetFile: can't seek.\n");
#endif
		goto exit00;
	}
	return TRUE;
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	BOOL NEAR PASCAL FAllocNextDiskMb(
	PSPB	pspb)
{
	PMB	pmb;
	register short	i;

	for (i = 0; i < ctfiLEVELS; i++)
		if (pspb->argtfi[i].cmbSize != cmbBLOCKS_PER_LEVEL)
			break;
	if (i == ctfiLEVELS) {
#ifdef	DEBUG
		printf("FAllocNextDiskMb: overflow.\n");
#endif
		nSortError = rcINTERNAL;
exit00:		return FALSE;
	}
	pmb = (PMB)&pspb->argtfi[i].argmb[pspb->argtfi[i].cmbSize];
	if (pmb->di.rgbIBuf == NULL)
		if ((pmb->di.rgbIBuf = malloc(cbIBUF_SIZE)) == NULL) {
#ifdef	DEBUG
			printf("FAllocNextDiskMb: can't malloc rgbIBuf.\n");
#endif
			nSortError = rcOUT_OF_MEMORY;
			goto exit00;
		}
	return TRUE;
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	BOOL NEAR PASCAL FMemMbToDisk(
	PSPB	pspb)
{
	CPMB	cpmbQueueSize;
	PMB	apmbQueue[cpmbQUEUE_SIZE];
	PMB	pmb;
	register short	i;
	register short	j;

	cpmbQueueSize = 0;
	if ((cpmbQueueSize = NEnqueue(pspb, apmbQueue,
		&pspb->mbMem, cpmbQueueSize)) == -1) {
#ifdef	DEBUG
		printf("FMemMbToDisk: Enqueue failed (1).\n");
#endif
exit00:		return FALSE;
	}
	for (i = 0; i < ctfiLEVELS; i++) {
		if (pspb->argtfi[i].cmbSize != cmbBLOCKS_PER_LEVEL)
			break;
		for (j = 0; j < cmbBLOCKS_PER_LEVEL; j++) {
			pspb->argtfi[i].argmb[j].di.ptfi =
				(PTFI)&pspb->argtfi[i];
			if ((cpmbQueueSize = NEnqueue(pspb, apmbQueue,
				(PMB)&pspb->argtfi[i].argmb[j],
				cpmbQueueSize)) == -1) {
#ifdef	DEBUG
				printf("FMemMbToDisk: Enqueue failed (2).\n");
#endif
				goto exit00;
			}
		}
	}
	if (i == ctfiLEVELS) {
#ifdef	DEBUG
		printf("FMemMbToDisk: overflow.\n");
#endif
		nSortError = rcINTERNAL;
		goto exit00;
	}
	pspb->ptfiO = (PTFI)&pspb->argtfi[i];
	pspb->argtfi[i].argmb[pspb->argtfi[i].cmbSize].di.lfoStart =
		pspb->argtfi[i].lcbLength;
#ifdef	DEBUG
	if (pspb->argtfi[i].argmb[pspb->argtfi[
		i].cmbSize].di.rgbIBuf == NULL) {
		printf("FMemMbToDisk: NULL IBuf.\n");
		nSortError = rcINTERNAL;
		goto exit00;
	}
#endif
	if (!FRealEnumSortedRecs(pspb, FSqueezeFunc, pspb,
		apmbQueue, cpmbQueueSize)) {
#ifdef	DEBUG
		printf("FMemMbToDisk: can't enum.\n");
#endif
		goto exit00;
	}
	if (!FFlushSq(pspb)) {
#ifdef	DEBUG
		printf("FMemMbToDisk: can't flush.\n");
#endif
		goto exit00;
	}
	pspb->argtfi[i].argmb[pspb->argtfi[i].cmbSize++].di.lfoEnd =
		pspb->argtfi[i].lcbLength;
	pmb = (PMB)&pspb->mbMem;
	VFreeDbChain(pmb->mi.pdbRoot);
	pmb->mi.pdbRoot = NULL;
	pmb->mi.cpbElements = 0;
	pmb->mi.ibDbIndex = 0;
	for (--i; i >= 0; i--) {
		if (!FResetFile((PTFI)&pspb->argtfi[i])) {
#ifdef	DEBUG
			printf("FMemMbToDisk: can't reset file.\n");
#endif
			goto exit00;
		}
		pspb->argtfi[i].cmbSize = 0;
	}
	if (!FAllocNextDiskMb(pspb)) {
#ifdef	DEBUG
		printf("FMemMbToDisk: can't alloc next diskMB.\n");
#endif
		goto exit00;
	}
	return TRUE;
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	BOOL NEAR PASCAL FGetNewDb(
	PSPB	pspb)
{
	PDB	pdb;
	PMB	pmb;

	pmb = (PMB)&pspb->mbMem;
	if ((pdb = malloc(sizeof(DB))) == NULL) {
		if (pmb->mi.pdbRoot == NULL) {
#ifdef	DEBUG
			printf("FGetNewDb: can't alloc PDB (1).\n");
#endif
			nSortError = rcOUT_OF_MEMORY;
exit00:			return FALSE;
		}
		if (!FMemMbToDisk(pspb)) {
#ifdef	DEBUG
			printf("FGetNewDb: can't flush mem MB.\n");
#endif
			goto exit00;
		}
		if ((pdb = malloc(sizeof(DB))) == NULL) {
#ifdef	DEBUG
			printf("FGetNewDb: can't alloc PDB (2).\n");
#endif
			nSortError = rcOUT_OF_MEMORY;
			goto exit00;
		}
	}
	pdb->pdbNext = pmb->mi.pdbRoot;
	pmb->mi.pdbRoot = pdb;
	pmb->mi.ibDbIndex = 0;
	return TRUE;
}

//	-	-	-	-	-	-	-	-	-

BOOL	PASCAL FSortRec(
	PSPB	pspb,
	CB	cbRecLen,
	const void *	pRec)
{
	PMB	pmb;
	PDB	pdb;

	if ((cbRecLen > cbMAX_REC_SIZE) || ((short)cbRecLen < 0)) {
#ifdef	DEBUG
		printf("FSortRec: record size illegal.\n");
#endif
		nSortError = rcBAD_ARG;
exit00:		return FALSE;
	}
	cbRecLen += sizeof(CB);
	pmb = (PMB)&pspb->mbMem;
	if (pmb->mi.cpbElements == pmb->mi.cpbMaxElements)
		if (!FMemMbToDisk(pspb)) {
#ifdef	DEBUG
			printf("FSortRec: can't flush mem MB.\n");
#endif
			goto exit00;
		}
	if ((pmb->mi.pdbRoot == NULL) ||
		(pmb->mi.ibDbIndex + cbRecLen > cbDB_SIZE))
		if (!FGetNewDb(pspb)) {
#ifdef	DEBUG
			printf("FSortRec: can't get new DB.\n");
#endif
			goto exit00;
		}
	pdb = pmb->mi.pdbRoot;
	*(CB *)(pdb->argbData + pmb->mi.ibDbIndex) = cbRecLen;
	memcpy(pdb->argbData + pmb->mi.ibDbIndex + sizeof(CB),
		(PB)pRec, cbRecLen - sizeof(CB));
	pmb->mi.rgpbElements[pmb->mi.cpbElements++] =
		pdb->argbData + pmb->mi.ibDbIndex + sizeof(CB);
	pmb->mi.ibDbIndex += cbRecLen;
	return TRUE;
}

//	-	-	-	-	-	-	-	-	-

//	This assumes that "pmb" has been zeroed out previously.

PRIVATE	void NEAR PASCAL VInitDiskMb(
	PMB	pmb)
{
	pmb->mbt = mbtDISK;
}

//	-	-	-	-	-	-	-	-	-

//	This assumes that "ptfi" has been zeroed out previously.

PRIVATE	BOOL NEAR PASCAL FInitTfi(
	PSPB	pspb,
	PTFI	ptfi)
{
	register short	i;

	for (i = 0; i < cmbBLOCKS_PER_LEVEL; i++)
		VInitDiskMb((PMB)&ptfi->argmb[i]);
	ptfi->hFile = -1;
	ptfi->pszTempName = NULL;
	if (!FResetFile(ptfi)) {
#ifdef	DEBUG
		printf("FInitTfi: can't reset file.\n");
#endif
		return FALSE;
	}
	return TRUE;
}

//	-	-	-	-	-	-	-	-	-

PRIVATE	void NEAR PASCAL VCloseTfi(
	PTFI	ptfi)
{
	register short	i;

	for (i = 0; i < ptfi->cmbSize; i++)
		VStripMb((PMB)&ptfi->argmb[i]);
	if (ptfi->hFile != -1) {
		close(ptfi->hFile);
		ptfi->hFile = -1;
	}
	if (ptfi->pszTempName != NULL) {
		unlink(ptfi->pszTempName);
		free(ptfi->pszTempName);
	}
}

//	-	-	-	-	-	-	-	-	-

//	This assumes that "pmb" has been zeroed out previously.

PRIVATE	BOOL NEAR PASCAL FInitMemMb(
	PMB	pmb)
{
#ifdef	DEBUG
	BOOL	fFirstFailure;
#endif

	pmb->mbt = mbtMEM;
	pmb->mi.cpbMaxElements = cpbMAX_SORT_PTRS;
#ifdef	DEBUG
	fFirstFailure = TRUE;
#endif
	for (;;) {
		if ((pmb->mi.rgpbElements = (PB *)malloc(
			pmb->mi.cpbMaxElements *
			sizeof(void *))) != NULL) {
#ifdef	DEBUG
			if (!fFirstFailure)
				printf("FInitMemMb: allocated %d/%d "
					"pointers.\n", pmb->mi.cpbMaxElements,
					cpbMAX_SORT_PTRS);
#endif
			return TRUE;
		}
		if (pmb->mi.cpbMaxElements == cpbMIN_SORT_PTRS) {
#ifdef	DEBUG
			printf("FInitMemMb: can't malloc.\n");
#endif
			nSortError = rcOUT_OF_MEMORY;
			return FALSE;
		}
		pmb->mi.cpbMaxElements -= cpbINCREMENT;
		if (pmb->mi.cpbMaxElements < cpbMIN_SORT_PTRS)
			pmb->mi.cpbMaxElements = cpbMIN_SORT_PTRS;
#ifdef	DEBUG
		if (fFirstFailure) {
			printf("FInitMemMb: memory is tight, "
				"sorter thrashing.\n");
			fFirstFailure = FALSE;
		}
#endif
	}
}

//	-	-	-	-	-	-	-	-	-

//	Returns a pointer to a sort parameter block.  If this function
//	completes successfully it is necessary at some point in the
//	future to call "VEndSort" to get rid of memory and files associated
//	with this parameter block, no matter what else happens (i.e. the
//	sort comes back with an error).

void *	PASCAL PInitSort(
#ifdef	HC
	char	*rgchStrTab)
#endif
#ifdef	MSL
	void)
#endif
#ifdef	TEXT
	void)
#endif
#ifdef	SLOW
	int	(CDECL * pfnNSortCmp)(
		const void *,
		const void *))
#endif
{
	PSPB	pspb;
	register short	i;

	if ((pspb = (PSPB)malloc(sizeof(SPB))) == NULL) {
#ifdef	DEBUG
		printf("PInitSort: Can't alloc pspb.\n");
#endif
		nSortError = rcOUT_OF_MEMORY;
exit00:		return NULL;
	}
	memset(pspb, 0, sizeof(SPB));
	if (!FInitMemMb((PMB)&pspb->mbMem)) {
#ifdef	DEBUG
		printf("PInitSort: Can't init memMB.\n");
#endif
exit01:		free(pspb);
		goto exit00;
	}
	if ((pspb->rgbOBuf = malloc(cbOBUF)) == NULL) {
#ifdef	DEBUG
		printf("PInitSort: Can't alloc rgbOBuf.\n");
#endif
		nSortError = rcOUT_OF_MEMORY;
exit02:		VStripMb((PMB)&pspb->mbMem);
		goto exit01;
	}
	for (i = 0; i < ctfiLEVELS; i++)	// Don't reuse "i" after loop.
		if (!FInitTfi(pspb, (PTFI)&pspb->argtfi[i])) {
#ifdef	DEBUG
			printf("PInitSort: can't init TFI[%d].\n", i);
#endif
exit03:			for (--i; i >= 0; i--)
				VCloseTfi((PTFI)&pspb->argtfi[i]);
			free(pspb->rgbOBuf);
			goto exit02;
		}
	if (!FAllocNextDiskMb(pspb)) {
#ifdef	DEBUG
		printf("PInitSort: can't alloc next diskMB.\n");
#endif
		goto exit03;
	}
#ifdef	HC
	pspb->rgchStrTab = rgchStrTab;
#endif
#ifdef	MSL
#endif
#ifdef	TEXT
#endif
#ifdef	SLOW
	pspb->pfnNSortCmp = pfnNSortCmp;
#endif
	return (void *)pspb;
}

//	-	-	-	-	-	-	-	-	-

void	PASCAL VEndSort(
	PSPB	pspb)
{
	register short	i;

	for (i = 0; i < ctfiLEVELS; i++)
		VCloseTfi((PTFI)&pspb->argtfi[i]);
	VStripMb((PMB)&pspb->mbMem);
	free(pspb);
}

//	-	-	-	-	-	-	-	-	-

BOOL	PASCAL FEnumSortedRecs(
	PSPB	pspb,
	BOOL (PASCAL *	pFEnum)(
		const void *	pRec,
		void *	pUser),
	void *	pUser,
	BOOL	fLowMemory)
{
	register short	i;
	CPMB	cpmbQueueSize;
	PMB	apmbQueue[cpmbQUEUE_SIZE];

	cpmbQueueSize = 0;
	if (fLowMemory) {
		if (!FMemMbToDisk(pspb)) {
#ifdef	DEBUG
			printf("FEnumSortedRecs: can't flush to disk.\n");
#endif
exit00:			return FALSE;
		}
		VStripMb((PMB)&pspb->mbMem);
	} else if ((cpmbQueueSize = NEnqueue(pspb, apmbQueue,
		(PMB)&pspb->mbMem, cpmbQueueSize)) == -1) {
#ifdef	DEBUG
		printf("FEnumSortedRecs: Enqueue failed (1).\n");
#endif
		goto exit00;
	}
	for (i = 0; i < ctfiLEVELS; i++) {
		register short	j;

		for (j = 0; j < pspb->argtfi[i].cmbSize; j++) {
			pspb->argtfi[i].argmb[j].di.ptfi =
				(PTFI)&pspb->argtfi[i];
			if ((cpmbQueueSize = NEnqueue(pspb, apmbQueue,
				(PMB)&pspb->argtfi[i].argmb[j],
				cpmbQueueSize)) == -1) {
#ifdef	DEBUG
				printf("FEnumSortedRecs: "
					"Enqueue failed (2).\n");
#endif
				goto exit00;
			}
		}
	}
	return FRealEnumSortedRecs(pspb, pFEnum, pUser,
		apmbQueue, cpmbQueueSize);
}

//	-	-	-	-	-	-	-	-	-

short	PASCAL RcSortError(
	void)
{
	return nSortError;
}

//	-	-	-	-	-	-	-	-	-
