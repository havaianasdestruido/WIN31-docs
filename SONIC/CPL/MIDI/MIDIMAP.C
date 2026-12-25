/*
 * MIDIMAP.C
 *
 * Copyright (C) 1990 Microsoft Corporation.  All rights reserved.
 *
 * File I/O support routines for MIDI mapper and control panel.
 *
 * History:
 *
 * gregsi       30-Apr-91 midimap.ini -> midimap.cfg
 * t-mikemc	27-Sep-90 mapKeyMapInSetup, mapPatchMapInSetup, mapExists,
 *			  and mapGetUsageCount now all return DWORDS.
 *			  mapGetSize can return an error now.
 * t-mikemc	24-Sep-90 Added count to MMTABLE data structure.  Made
 *	 		  deleting setups and patchmaps update usage count
 *	 		  of patchmaps and keymaps, respectively.
 * t-mikemc	23-Sep-90 Finally got that wNameID taken out of memory
 *			  data structures.
 * t-mikemc	22-Sep-90 Made MmaperrWriteSetup look for invalid port ID's
 *			  and write "invalid" device names correctly.
 * t-mikemc	21-Sep-90 Mucked about with the mapEnumerate function to
 *			  allow for enumeration of ports accessed by a setup. 
 * t-mikemc	31-Jul-90 Added volume mapping and mapGetUsageCount API.
 * t-mikemc	15-Jul-90 Slew-o-changes! Munged Write/Read/Enum/Delete
 *			  API's together into single functions.  Finished
 *			  up work on 'use-count' for patch and key maps.
 *			  Commented and generally cleaned up lots-o-code.
 * t-mikemc	05-Jul-90 Added mapPatchMapInSetup and mapKeyMapInSetup
 *			  functions.
 * t-mikemc	13-Jun-90 Removed wSize element from setup data structure.
 *			  Setups now read in size of each referenced
 *			  patchmap.
 * t-mikemc	20-May-90 Added DWORD dwFlags to all internal file data
 *			  structures.
 * t-mikemc	11-May-90 Changed enumeration functions so they send
 *			  name and description.
 * t-mikemc	19-Apr-90 Changed routines to use binary file format.
 * t-mikemc	17-Apr-90 Created.
 */

//	Please note that the use of "goto" statements in this module isn't
//	disgusting.
//
//	brucemo

#include <windows.h>
#include <string.h>
#define MMNOMCI
#define MMNOJOY
#define MMNOSOUND
#define MMNOWAVE
#include "mmsystem.h"
#include "midimap.h"
#include "midi.h"
#include "extern.h"

/*-=-=-=-=- Global Definitions	-=-=-=-=-*/

#define	MM_VERSION	1		// mapfile version number

#define	MM_NUMSETUP	100		// number of setups
#define	MM_NUMPATCH	100		// number of patchmaps
#define	MM_NUMKEY	100		// number of keymaps

#define	MAP_FOPEN	1		// open file
#define	MAP_FCREATE	2		// create/open file
#define	MAP_FCLOSE	3		// close file

#define	MAKEID(id)	((LPSTR) (LONG) (id))

#define	LSB		1		// LSB for usage byte
#define	MSB		128		// MSB for usage byte

#define	MAX_UNIQUENAME	32		// max length of unique name

/*-=-=-=-=- Internal Data Structures	-=-=-=-=-*/

// Internal file data structures

typedef	struct midimapkey_tag {
	WORD	wUsing;			// number of patchmaps using this
	BYTE	bKMap[MIDIPATCHSIZE];	// translate table for key map
	DWORD	dwFlags;		// flags
} MMKEY, FAR *LPMMKEY;

typedef	struct midimappatch_tag {
	WORD	wUsing;			// number of setups using this
	BYTE	bVMax;			// max volume scalar
	WORD	wPMap[MIDIPATCHSIZE];	// lobyte=xlat table, hibyte=volume
	DWORD	dwSize;			// size of patchmap
	WORD	idxKMapNames[MIDIPATCHSIZE];	// keymap name table indexes
	DWORD	dwFlags;		// flags
} MMPATCH, FAR *LPMMPATCH;

typedef	struct midimapchannel_tag {
	WORD	wChannel;		// port channel of device
	BYTE	szDevice[MAXPNAMELEN]; // device name
	WORD	idxPMapName;		// patchmap name table index
	DWORD	dwFlags;		// flags
} MMCHANNEL, FAR *LPMMCHANNEL;

typedef	struct midimapsetup_tag {
	MMCHANNEL chMap[16];		// array of channel maps
	DWORD	dwFlags;		// flags
} MMSETUP, FAR *LPMMSETUP;

typedef	struct midimaptableentry_tag {
	BYTE	szName[MMAP_MAXNAME];	// name of map
	BYTE	szDesc[MMAP_MAXDESC];	// description of map
	WORD	idxEntry;		// index of this entry in table
	DWORD	doData;			// file offset of data structure
} MMTABLEENTRY, FAR *LPMMTABLEENTRY;

typedef	struct midimaptableheader_tag {
	WORD	wEntrys;		// number of entries in table
	WORD	wUsed;			// number of entries being used
} MMTABLEHEADER, FAR *LPMMTABLEHEADER;

typedef	struct midimapheader_tag {
	WORD	wVersion;		// version number of file
	DWORD	dwGarbage;		// garbage collection bytes
	WORD	idxCurSetup;		// current setup table index
	WORD	oSetup;			// setup table offset
	WORD	oPatch;			// patchmap table offset
	WORD	oKey;			// keymap table offset
} MMHEADER;

// Internal memory data structures.

typedef struct midimaptable_tag {
	WORD		wCount;		// times this table has been opened
	MMTABLEHEADER	mmHeader;	// header for this table
	HANDLE		hEntrys;	// handle to array of entrys
} MMTABLE, FAR *LPMMTABLE;

typedef	struct uniquemap_tag {
	BYTE	szName[MAX_UNIQUENAME];// unique map or port name 
	DWORD	dwOffset;		// offset from base or device ID
	HANDLE	hNext;			// next one
} UNIQUEMAP;
typedef	UNIQUEMAP FAR	*LPUNIQUEMAP;

/*-=-=-=-=- Function Prototypes	-=-=-=-=-*/

static MMAPERR	NEAR PASCAL	MmaperrAddMap(WORD, LPVOID, LPDWORD);
static MMAPERR	NEAR PASCAL	MmaperrChangeUsing(WORD, WORD, int);
static MMAPERR	NEAR PASCAL	MmaperrEnumPorts(ENUMPROC, LPSTR);
static MMAPERR	NEAR PASCAL	MmaperrFileAccess(int, int);
static VOID	NEAR PASCAL	VFreeUniqueList(LPHANDLE);
static VOID	NEAR PASCAL	VFreeTable(WORD);
static MMAPERR	NEAR PASCAL	MmaperrGarbage(WORD);
static DWORD	NEAR PASCAL	DwGetMapSize(WORD, LPSTR);
static DWORD	NEAR PASCAL	DwGetSetupSize(LPSTR);
static LPMMTABLEENTRY NEAR PASCAL LpGetTableEntry(HANDLE, LPSTR);
static LPSTR	NEAR PASCAL	LszGetUniqueAtOffset (DWORD, HANDLE);
static DWORD	NEAR PASCAL	LiNotUnique(LPSTR, LPHANDLE, DWORD);
static MMAPERR	NEAR PASCAL	MmaperrReadKeymap (LPSTR, LPMIDIKEYMAP);
static DWORD	NEAR PASCAL	DwReadPatchmap(LPSTR, LPMIDIPATCHMAP, BOOL);
static MMAPERR	NEAR PASCAL	MmaperrReadSetup(LPSTR, LPMIDIMAP);
static MMAPERR	NEAR PASCAL	MmaperrReadTable(WORD);
static MMAPERR	NEAR PASCAL	MmaperrWriteKeymap(LPMIDIKEYMAP);
static MMAPERR	NEAR PASCAL	MmaperrWritePatchmap(PATCHMAP FAR*);
static MMAPERR	NEAR PASCAL	MmaperrWriteSetup (SETUP FAR*);
static MMAPERR	NEAR PASCAL	MmaperrWriteTabEntry(WORD,
					WORD, LPMMTABLEENTRY);
static MMAPERR	NEAR PASCAL	MmaperrWriteTabHeader(WORD, LPMMTABLEHEADER);

/*-=-=-=-=- Global Variables	-=-=-=-=-*/

char aszMapperPath[MAXPATHLEN+1]; // A Path Buffer

static HANDLE	hPortList,	// Unique port names list.
		hPatchList,	// Unique patchmaps list.
		hKeyList;	// Unique keymaps list.
static HANDLE	hSetupTable,	// Setup table handle.
		hPatchTable,	// Patch table handle.
		hKeyTable;	// Key table handle.
static HFILE	iFile = HFILE_ERROR;	// File handle.
static WORD	wCount;

static BOOL     fEditing;

//	-	-	-	-	-	-	-	-	-

void FAR PASCAL mapConnect(LPSTR lpszTmpPath)
{
	// mapFileVersion will force the mapper to open the file
	// so we can change the filename from under it anyway
     	lstrcpy(aszMapperPath,lpszTmpPath);
     	fEditing = TRUE;
}

void FAR PASCAL mapDisconnect(void)
{
	// We can't leave the temporary file open.  Otherwise someone
	// might reference it after the applet disconnects.

	if (iFile != HFILE_ERROR)
	{				
		wCount = 1; // Force it to close 
		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	}
		
        fEditing = FALSE;
}

/*
 * @doc INTERNAL
 *
 * @api int | mapFileVersion | This function obtains the version number of the
 *	user's midi data file.
 *
 * @rdesc Returns a DWORD, the high word of which is an error code.  If the
 *	error code is MMAPERR_SUCCESS, the low word contains the version
 *	number.
 */

DWORD FAR PASCAL mapFileVersion (void)
{
	MMHEADER	mmHeader;
	DWORD	dwRet;
	MMAPERR	mmaperr;
	
	// This kludge is here in case MMSYSTEM crashes inside one of the
	// midimap functions that has the file open. In this case, iFile
	// will be non-null and the cpl applet will think there is no
	// midimap.cfg file.

	hPortList = NULL;
	hPatchList = NULL;
	hKeyList = NULL;
	hSetupTable = NULL;
	hPatchTable = NULL;
	hKeyTable = NULL;
	iFile = HFILE_ERROR;
	wCount = 0;
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return MAKELONG(0, mmaperr);

	dwRet = (_lread(iFile, (LPSTR)&mmHeader,
		sizeof(MMHEADER)) != sizeof(MMHEADER)) ?
		MAKELONG(0, MMAPERR_READ) :
		MAKELONG(mmHeader.wVersion, MMAPERR_SUCCESS);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return dwRet;
} /* mapFileVersion */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *
 * @api BOOL | mapInitMapFile | This function initializes the user's
 * 	midi data file.  It creates a file in the user's windows directory,
 *	and fills it with the necessary header information.  If the file
 *	exists, it will be truncated to zero length first.
 *
 * @rdesc Returns non-zero if successful, otherwise zero.
 */

//	Issues:
//
//	1.	Need to install "DeleteFile" code.

MMAPERR FAR PASCAL mapInitMapFile (void)
{
	SETUP		setup;
	MMHEADER	mmHeader;
	MMTABLEHEADER	mmtHeader;
	MMTABLEENTRY	mmtEntry;
	MMAPERR	mmaperr;
	WORD		wNum;
	int		i;

	if ((mmaperr = MmaperrFileAccess(MAP_FCREATE,
		NULL)) != MMAPERR_SUCCESS)
		return mmaperr;
	mmHeader.wVersion = MM_VERSION;
	mmHeader.dwGarbage = 0L;
	mmHeader.idxCurSetup = 0;	// Set later in mapSetCurrentSetup
	mmHeader.oSetup	= (wNum = sizeof(MMHEADER));
	mmHeader.oPatch	= (wNum += sizeof(MMTABLEHEADER) + MM_NUMSETUP *
		sizeof(MMTABLEENTRY));
	mmHeader.oKey = (wNum += sizeof(MMTABLEHEADER) + MM_NUMPATCH *
		sizeof(MMTABLEENTRY));
	if (_lwrite(iFile, (LPSTR)&mmHeader,
 		sizeof(MMHEADER)) != sizeof(MMHEADER)) {
		mmaperr = MMAPERR_WRITE;
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
exit01:		// Delete file here.
		return mmaperr;
	}
	_fmemset(&mmtEntry, NULL, sizeof(MMTABLEENTRY));
	mmtHeader.wUsed = 0;
	for (i = 0; i < 3; i++) {
		switch (i) {
		case 0:
			mmtHeader.wEntrys = MM_NUMSETUP;
			break;
		case 1:
			mmtHeader.wEntrys = MM_NUMPATCH;
			break;
		case 2:
			mmtHeader.wEntrys = MM_NUMKEY;
			break;
		}
		if (_lwrite(iFile, (LPSTR)&mmtHeader,
			sizeof(MMTABLEHEADER)) != sizeof(MMTABLEHEADER)) {
			mmaperr = MMAPERR_WRITE;
			goto exit00;
		}
		for (wNum = mmtHeader.wEntrys; wNum; wNum--)
			if (_lwrite(iFile, (LPSTR)&mmtEntry,
				sizeof(MMTABLEENTRY)) !=
				sizeof(MMTABLEENTRY)) {
				mmaperr = MMAPERR_WRITE;
				goto exit00;
			}
	}
	_fmemset(&setup, NULL, sizeof(SETUP));
	LoadString(hLibInst, IDS_VANILLANAME, setup.aszSetupName, sizeof(setup.aszSetupName));
	LoadString(hLibInst, IDS_VANILLADESC, setup.aszSetupDescription, sizeof(setup.aszSetupDescription));
	for (i = 0; i < 16; i++) {
		setup.channels[i].wDeviceID = MMAP_ID_NOPORT;
		setup.channels[i].wChannel = i;
	}
	if ((mmaperr = MmaperrWriteSetup(&setup)) != MMAPERR_SUCCESS)
		goto exit00;
	if ((mmaperr = mapSetCurrentSetup(MAKEID(1))) != MMAPERR_SUCCESS)
		goto exit00;
	if ((mmaperr = MmaperrFileAccess(MAP_FCLOSE, 0)) != MMAPERR_SUCCESS)
		goto exit01;		// 01, not 00.
	return MMAPERR_SUCCESS;
} /* mapInitMapFile */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *
 * @api WORD | mapSetCurrentSetup | This function sets the name of the current
 *	setup.
 *
 * @parm LPSTR | lpSetupName | Specifies the name of a setup which you 
 *	want to be the current setup.
 *
 * @rdesc The return value is currently undefined.
 */

//	Issues:
//
//	1.	None.

MMAPERR FAR PASCAL mapSetCurrentSetup (LPSTR lpSetupName)
{
	LPMMTABLEENTRY	lpmmEntry;
	MMHEADER	mmHeader;
	MMAPERR	mmaperr;
	
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READWRITE)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(MMAP_SETUP)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	lpmmEntry = LpGetTableEntry(hSetupTable,
		lpSetupName);
	if (_llseek(iFile, 0L, 0) == -1L) {
		mmaperr = MMAPERR_READ;
exit01:		VFreeTable(MMAP_SETUP);
		goto exit00;
	}
	if (_lread(iFile, (LPSTR)&mmHeader,
		sizeof(MMHEADER)) != sizeof(MMHEADER)) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	mmHeader.idxCurSetup = lpmmEntry->idxEntry;
	if (_llseek(iFile, 0L, 0) == -1L) {
		mmaperr = MMAPERR_WRITE;
		goto exit01;
	}
	if (_lwrite(iFile, (LPSTR)&mmHeader,
		sizeof(MMHEADER)) != sizeof(MMHEADER)) {
		mmaperr = MMAPERR_WRITE;
		goto exit01;
	}
	VFreeTable(MMAP_SETUP);
	if ((mmaperr = MmaperrFileAccess(MAP_FCLOSE, 0)) != MMAPERR_SUCCESS)
		return mmaperr;
	return MMAPERR_SUCCESS;
} /* mapSetCurrentSetup */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *
 * @api LPSTR | mapGetCurrentSetup | This function retrieves the name of the
 * current setup.
 *
 * @parm LPSTR | lpBuf | Specifies a buffer into which the current setup
 *	name will be copied.
 *
 * @parm WORD | wSize | Specifies the size in bytes of <p lpBuf>.
 *
 * @rdesc Returns an MMAP error, or zero on success.
 *
 * @comm You should make sure that the supplied buffer and size are at
 *      least MMAP_MAXNAME characters (defined in MMSYSTEM.H).
 */

//	Issues:
//
//	1.	None.

MMAPERR FAR PASCAL mapGetCurrentSetup(
	LPSTR	lpBuf,
	WORD	wSize)
{
	LPMMTABLEENTRY	lpmmEntry;
	MMHEADER	mmHeader;
	MMAPERR	mmaperr;
	LPSTR		lpEntryName;
	LPSTR		lp;
	
	// attempt to open file, read setup table
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(MMAP_SETUP)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	// read the file header
	if (_llseek(iFile, 0L, 0) == -1L) {
		mmaperr = MMAPERR_READ;
exit01:		VFreeTable(MMAP_SETUP);
		goto exit00;
	}
	if (_lread(iFile, (LPSTR)&mmHeader,
		sizeof(MMHEADER)) != sizeof(MMHEADER)) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	lpmmEntry = LpGetTableEntry(hSetupTable,
		MAKEID(mmHeader.idxCurSetup));		// Always succeed.
	// lstrncmp (lpBuf, lpmmEntry->szName, wSize - 1);
	for (lp = lpBuf, lpEntryName = lpmmEntry->szName; --wSize; )
		*lp++ = *lpEntryName++;
	*lp = '\0';
	// free table, close file and leave
	VFreeTable(MMAP_SETUP);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return MMAPERR_SUCCESS;
} /* mapGetCurrentSetup */

//	-	-	-	-	-	-	-	-	-

MMAPERR	FAR PASCAL mapReadSetup(
	LPSTR	lszSetupName,
	SETUP FAR*	lpSetup)
{
	LPMMCHANNEL	lpmmChan;
	LPMMTABLEENTRY	lpmmEntry;
	MMSETUP	mmSetup;
	MMAPERR	mmaperr;
	WORD	wNumDevs;
	BOOL	fNoPort;
	int	i;
	WORD	wDev;

	// open file, read in pertinent tables
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return mmaperr;
	fNoPort = FALSE;
	if ((mmaperr = MmaperrReadTable(MMAP_SETUP |
		MMAP_PATCH | MMAP_KEY)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	if ((lpmmEntry = LpGetTableEntry(hSetupTable, lszSetupName)) == NULL) {
		mmaperr = MMAPERR_INVALIDSETUP;
exit01:		VFreeTable(MMAP_SETUP | MMAP_PATCH | MMAP_KEY);
		goto exit00;
	}
	// read in setup data from file
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	if (_lread(iFile, (LPSTR)&mmSetup,
		sizeof(MMSETUP)) != sizeof(MMSETUP)) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	// copy over setup name, description, and flags
	lstrcpy(lpSetup->aszSetupName, lpmmEntry->szName);
	lstrcpy(lpSetup->aszSetupDescription, lpmmEntry->szDesc);
	lpSetup->dFlags = mmSetup.dwFlags;
	// grab the number of devices in the current environment
	wNumDevs = midiOutGetNumDevs();
	// set up a couple of optimization-pointers
	lpmmChan = mmSetup.chMap;
	for (i = 0; i < 16; i++, lpmmChan++) {
		// convert device name to device ID.  If device name doesn't
		// exist in the current environment, set ID to MMAP_ID_NOPORT
		if (!*lpmmChan->szDevice)
			wDev = wNumDevs;
		else
			for (wDev = 0; wDev < wNumDevs; wDev++) {
				MIDIOUTCAPS	moCaps;

				midiOutGetDevCaps(wDev, &moCaps,
					sizeof(MIDIOUTCAPS));
				if (!lstrcmpi(moCaps.szPname,
					lpmmChan->szDevice))
					break;
			}
		// copy over channel and flag info
		lpSetup->channels[i].wChannel = lpmmChan->wChannel;
		lpSetup->channels[i].dFlags = lpmmChan->dwFlags;
		if (wDev < wNumDevs)
			lpSetup->channels[i].wDeviceID = wDev;
		else {
			lpSetup->channels[i].wDeviceID = MMAP_ID_NOPORT;
			// this error code only if there was a port
			// name but it does not exist on the current system.
			if (*lpmmChan->szDevice)
				fNoPort = TRUE;
		}
		// if channel has no patchmap then on to next channel
		if (!lpmmChan->idxPMapName) {
			lstrcpy(lpSetup->channels[i].aszPatchName, szNone);
			continue;
		}
		lpmmEntry = LpGetTableEntry(hPatchTable, MAKEID(lpmmChan->idxPMapName));
		lstrcpy(lpSetup->channels[i].aszPatchName, lpmmEntry->szName);
	}
	VFreeTable(MMAP_SETUP | MMAP_PATCH | MMAP_KEY);
	MmaperrFileAccess(MAP_FCLOSE, 0);
	if (fNoPort)
		return MMAPERR_INVALIDPORT;
	return MMAPERR_SUCCESS;
}

MMAPERR	FAR PASCAL mapReadPatchMap(
	LPSTR	lszPatchMapName,
	PATCHMAP FAR*	lpPatch)
{
	LPMMTABLEENTRY	lpmmEntry;
	MMPATCH	mmPatch;
	LPWORD	lpwKey;
	MMAPERR	mmaperr;
	int	i;

	// open file, read in pertinent tables
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(MMAP_PATCH |
		MMAP_KEY)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	if ((lpmmEntry = LpGetTableEntry(hPatchTable, lszPatchMapName)) == NULL) {
		mmaperr = MMAPERR_INVALIDPATCH;
exit01:		VFreeTable(MMAP_PATCH | MMAP_KEY);
		goto exit00;
	}
	// read in patch data from file
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	if ((_lread(iFile, (LPSTR)&mmPatch,
		sizeof(MMPATCH)) != sizeof(MMPATCH))) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	// copy data from file structure to memory structure
	lstrcpy(lpPatch->aszPatchMapName, lpmmEntry->szName);
	lstrcpy(lpPatch->aszPatchMapDescription, lpmmEntry->szDesc);
	// set up an optimization pointer
	lpwKey = mmPatch.idxKMapNames;
	for (i = 0; i < MIDIPATCHSIZE; i++, lpwKey++) {
		lpPatch->keymaps[i].bVolume = HIBYTE(mmPatch.wPMap[i]);
		lpPatch->keymaps[i].bDestination = LOBYTE(mmPatch.wPMap[i]);
		if (!*lpwKey) {
			lstrcpy(lpPatch->keymaps[i].aszKeyMapName, szNone);
			continue;
		}
		lpmmEntry = LpGetTableEntry(hKeyTable, MAKEID(*lpwKey));
		lstrcpy(lpPatch->keymaps[i].aszKeyMapName, lpmmEntry->szName);
	}
	// free table, close file and leave
	VFreeTable(MMAP_PATCH | MMAP_KEY);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return MMAPERR_SUCCESS;
}

//	-	-	-	-	-	-	-	-	-

/* @doc INTERNAL
 *
 * @api DWORD | mapRead | Read a map specified by <p lpName> into a buffer
 *	specified by <p lpvBuf>.  This includes any patchmaps or keymaps
 *	that the map may contain.
 *
 * @parm WORD | wFlag | Specifies the type of map to be read into memory.
 *	It may be any of the following:
 *	 
 *	@flag MMAP_SETUP | Read a setup.
 *	@flag MMAP_PATCH | Read a patchmap.
 *	@flag MMAP_KEY | Read a keymap.
 *
 * @parm LPSTR | lpName | Specifies the name of the map of which you
 *	want read into memory.
 *
 * @rdesc Returns an MMAP error code, or zero on success.
 */

//	Issues:
//
//	1.	None.

MMAPERR FAR PASCAL mapRead(
	WORD	wFlag,
	LPSTR	lpName,
	LPVOID	lpvBuf)
{
	switch (wFlag) {
		DWORD	dwRet;

	case MMAP_SETUP:
		return MmaperrReadSetup(lpName, (LPMIDIMAP)lpvBuf);
	case MMAP_PATCH:
		if ((dwRet = DwReadPatchmap(lpName,
			(LPMIDIPATCHMAP)lpvBuf, FALSE)) < MMAPERR_MAXERROR)
			return LOWORD(dwRet);
		return MMAPERR_SUCCESS;
	case MMAP_KEY:
		return MmaperrReadKeymap(lpName, (LPMIDIKEYMAP)lpvBuf);
	}
} /* mapRead */

//	-	-	-	-	-	-	-	-	-

//	MmaperrReadSetup
//
//	Read a setup into a buffer.  This includes any patchmaps or keymaps
//	that the setup may contain.
//	
//	NOTE:  This function will return MMAPERR_INVALIDPORT if the setup to
//	be read accesses ports that are not available on the system.  That is,
//	if it accesses ports not listed as a 'midix=xxx.drv' entry under the
//	[drivers] section in system.ini.  The entire setup WILL BE read into
//	memory but the wDeviceID for the channels with inaccessible ports will
//	be set to MMAP_ID_NOPORT.  This error also has NO EFFECT on the
//	active/inactive status of any such channels.
//
//	Issues:
//
//	1.	There's a comment about something breaking a segment
//		boundary in here, but if it does break the segment boundary
//		the way it's dealt with it looks like it will wipe out.
//
//	2.	This calls "LiNotUnique", which is a routine I'm not
//		too sure about.
//
//	3.	Freeing the "hKeyList" chain may be unnecessary if the
//		patch map read routine cleans up after itself properly.

static	MMAPERR NEAR PASCAL MmaperrReadSetup(
	LPSTR	lpName,
	LPMIDIMAP	lpmMap)
{
	LPMIDICHANNELMAP lpChan;
	LPMMCHANNEL	lpmmChan;
	LPMIDIPATCHMAP	lpPatch;
	LPMMTABLEENTRY	lpmmEntry;
	MMSETUP	mmSetup;
	MIDIOUTCAPS	moCaps;
	MMAPERR	mmaperr;
	DWORD	dwOffset;
	WORD	wNumDevs;
	BOOL	fNoPort;
	int	i;
	WORD	wDev;

	// open file, read in pertinent tables
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return mmaperr;
	fNoPort = FALSE;
	if ((mmaperr = MmaperrReadTable(MMAP_SETUP |
		MMAP_PATCH | MMAP_KEY)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	dwOffset = sizeof(MIDIMAP);
	if ((lpmmEntry = LpGetTableEntry(hSetupTable, lpName)) == NULL) {
		mmaperr = MMAPERR_INVALIDSETUP;
exit01:		VFreeTable(MMAP_SETUP | MMAP_PATCH | MMAP_KEY);
		goto exit00;
	}
	// read in setup data from file
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	if (_lread(iFile, (LPSTR)&mmSetup,
		sizeof(MMSETUP)) != sizeof(MMSETUP)) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	// copy over setup name, description, and flags
	lstrcpy(lpmMap->szName, lpmmEntry->szName);
	lstrcpy(lpmMap->szDesc, lpmmEntry->szDesc);
	lpmMap->dwFlags = mmSetup.dwFlags;
	// grab the number of devices in the current environment
	wNumDevs = midiOutGetNumDevs();
	// set up a couple of optimization-pointers
	lpChan = lpmMap->chMap;
	lpmmChan = mmSetup.chMap;
	for (i = 0; i < 16; i++, lpChan++, lpmmChan++) {
		// convert device name to device ID.  If device name doesn't
		// exist in the current environment, set ID to MMAP_ID_NOPORT
		if (!*lpmmChan->szDevice)
			wDev = wNumDevs;
		else
			for (wDev = 0; wDev < wNumDevs; wDev++) {
				midiOutGetDevCaps(wDev, &moCaps,
					sizeof(MIDIOUTCAPS));
				if (!lstrcmpi(moCaps.szPname,
					lpmmChan->szDevice))
					break;
			}
		// copy over channel and flag info
		lpChan->wChannel = lpmmChan->wChannel;
		lpChan->dwFlags = lpmmChan->dwFlags;
		if (wDev < wNumDevs)
			lpChan->wDeviceID = wDev;
		else {
			lpChan->wDeviceID = MMAP_ID_NOPORT;
			// this error code only if there was a port
			// name but it does not exist on the current system.
			if (*lpmmChan->szDevice)
				fNoPort = TRUE;
		}
		// if channel has no patchmap then on to next channel
		if (!lpmmChan->idxPMapName)
			continue;
		// channel has a patchmap - if its not unique, point offset
		// to first occurance, otherwise offset = dwOffset.
		// assuming this patchmap ID is valid!
		lpmmEntry = LpGetTableEntry(hPatchTable,
			MAKEID(lpmmChan->idxPMapName));
		if ((lpChan->oPMap = LiNotUnique(lpmmEntry->szName,
			&hPatchList, dwOffset)) == -1L) {
			mmaperr = MMAPERR_MEMORY;
exit02:			VFreeUniqueList(&hPatchList);
			VFreeUniqueList(&hKeyList);
			goto exit01;
		} else if (!lpChan->oPMap) {
			DWORD	dwRet;

			lpChan->oPMap = dwOffset;
			// setup patchmap pointer; could break segment bounds
			lpPatch = (LPMIDIPATCHMAP)((LPSTR)lpmMap + dwOffset);
			// read in patchmap (this also updates global offset)
			if ((dwRet = DwReadPatchmap(0L,
				lpPatch, TRUE)) < MMAPERR_MAXERROR) {
				mmaperr = LOWORD(dwRet);
				goto exit02;
			}
			dwOffset += dwRet;
		}
	}
	VFreeUniqueList(&hPatchList);
	VFreeUniqueList(&hKeyList);
	VFreeTable(MMAP_SETUP | MMAP_PATCH | MMAP_KEY);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	if (fNoPort)
		return MMAPERR_INVALIDPORT;
	return MMAPERR_SUCCESS;
} /* MmaperrReadSetup */

//	-	-	-	-	-	-	-	-	-

//	DwReadPatchmap
//
//	Read a patchmap into a buffer.  This includes any keymaps the patchmap
//	may contain.
//
//	Remarks:
//
//	1.	Use of "fInSetup" flag is very bogus, may cause problems, is
//		probably wrong.

static	DWORD NEAR PASCAL DwReadPatchmap(
	LPSTR	lpName,
	LPMIDIPATCHMAP	lpPatch,
	BOOL	fInSetup)
{
	LPMMTABLEENTRY	lpmmEntry;
	LPMIDIKEYMAP	lpKey;
	MMPATCH	mmPatch;
	LPWORD	lpwKey;
	MMAPERR	mmaperr;
	DWORD	dwOffset;
	int	i;

	// open file, read in pertinent tables
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return MAKELONG(mmaperr, 0);
	if ((mmaperr = MmaperrReadTable(MMAP_PATCH |
		MMAP_KEY)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return MAKELONG(mmaperr, 0);
	}
	// save global offset then initialize it to patch size
	dwOffset = sizeof(MIDIPATCHMAP);
	if ((lpmmEntry = LpGetTableEntry(hPatchTable, lpName)) == NULL) {
		mmaperr = MMAPERR_INVALIDPATCH;
exit01:		VFreeTable(MMAP_PATCH | MMAP_KEY);
		goto exit00;
	}
	// read in patch data from file
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	if ((_lread(iFile, (LPSTR)&mmPatch,
		sizeof(MMPATCH)) != sizeof(MMPATCH))) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	// copy data from file structure to memory structure
	lstrcpy(lpPatch->szName, lpmmEntry->szName);
	lstrcpy(lpPatch->szDesc, lpmmEntry->szDesc);
	_fmemcpy((LPSTR)lpPatch->wPMap, (LPSTR)mmPatch.wPMap, MIDIPATCHSIZE * sizeof(WORD));
	_fmemset((LPSTR)lpPatch->okMaps, NULL, MIDIPATCHSIZE * sizeof(DWORD));
	lpPatch->dwFlags = mmPatch.dwFlags;
	lpPatch->bVMax = mmPatch.bVMax;
	// set up an optimization pointer
	lpwKey = mmPatch.idxKMapNames;
	for (i = 0; i < MIDIPATCHSIZE; i++, lpwKey++) {
		// if no keymap for this patch then continue
		if (!*lpwKey)
			continue;
		// patch has a keymap - if its unique point offset to
		// to first occurance, otherwise offset = dwOffset.
		// assuming this keymap ID is valid!
		lpmmEntry = LpGetTableEntry(hKeyTable, MAKEID(*lpwKey));
		if ((lpPatch->okMaps[i] = LiNotUnique(
			lpmmEntry->szName, &hKeyList, dwOffset)) == -1L) {
			mmaperr = MMAPERR_MEMORY;
			goto exit01;
		} else if (!lpPatch->okMaps[i]) {
			lpPatch->okMaps[i] = dwOffset;
			// set the keymap pointer; could break segment bounds
			lpKey = (LPMIDIKEYMAP)((LPSTR)lpPatch + dwOffset);
			// read in the keymap, update global offset
			if ((mmaperr = MmaperrReadKeymap(
				0L, lpKey)) != MMAPERR_SUCCESS) {
				VFreeUniqueList(&hKeyList);
				goto exit01;
			}
			dwOffset += sizeof(MIDIKEYMAP);
		}
	}
	if (!fInSetup) {
		// if we're not called from ReadSetup, free the unique
		// keymap name list.
		VFreeUniqueList(&hKeyList);
	}
	// free table, close file and leave
	VFreeTable(MMAP_PATCH | MMAP_KEY);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return dwOffset;
} /* DwReadPatchmap */

//	-	-	-	-	-	-	-	-	-

//	MmaperrReadKeymap
//
//	Read a keymap into a buffer.
//
//	Remarks:
//
//	1.	None.

static	MMAPERR NEAR PASCAL MmaperrReadKeymap(
	LPSTR	lpName,
	LPMIDIKEYMAP	lpKey)
{
	LPMMTABLEENTRY	lpmmEntry;
	MMKEY		mmKey;
	MMAPERR	mmaperr;
	
	// open file, read in pertinent tables
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(MMAP_KEY)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	// assuming keymap exists
	lpmmEntry = LpGetTableEntry(hKeyTable, lpName);
	// read in key data from file
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		mmaperr = MMAPERR_READ;
exit01:		VFreeTable(MMAP_KEY);
		goto exit00;
	}
	if (_lread(iFile, (LPSTR)&mmKey,
		sizeof(mmKey)) != sizeof(mmKey)) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	// copy data from file structure to memory structure
	lstrcpy(lpKey->szName, lpmmEntry->szName);
	lstrcpy(lpKey->szDesc, lpmmEntry->szDesc);
	_fmemcpy(lpKey->bKMap, mmKey.bKMap, MIDIPATCHSIZE * sizeof(BYTE));
	lpKey->dwFlags = mmKey.dwFlags;
	// free table, close file and leave
	VFreeTable(MMAP_KEY);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return MMAPERR_SUCCESS;
} /* MmaperrReadKeymap */

//	-	-	-	-	-	-	-	-	-

/* @doc INTERNAL
 *
 * @api DWORD | mapWrite | Write a map specified by <p lpvMap> to the
 *	midi data file.
 *
 * @parm WORD | wFlag | Specifies the type of map to write.
 *	It may be any of the following:
 *	 
 *	@flag MMAP_SETUP | Write a setup.
 *	@flag MMAP_PATCH | Write a patchmap.
 *	@flag MMAP_KEY | Write a keymap.
 *
 * @parm LPVOID | lpvMap | Specifies the map to write to the midi data file.
 *
 * @rdesc Returns non-zero if it could do the write, zero if it failed.
 */

//	Remarks:
//
//	1.	None.

MMAPERR FAR PASCAL mapWrite(
	WORD	wFlag,
	LPVOID	lpvMap)
{
	switch (wFlag) {
	case MMAP_SETUP :
		return MmaperrWriteSetup((SETUP FAR*)lpvMap);
	case MMAP_PATCH :
		return MmaperrWritePatchmap((PATCHMAP FAR*)lpvMap);
	case MMAP_KEY :
		return MmaperrWriteKeymap((LPMIDIKEYMAP)lpvMap);
	}
} /* mapWrite */

//	-	-	-	-	-	-	-	-	-

//	MmaperrWriteSetup
//
//	Write a setup to the midi data file.

static  MMAPERR NEAR PASCAL MmaperrWriteSetup(SETUP FAR* lpSetup)
{
	HANDLE		hPatchUsage;
	LPMMTABLE	lpmmTable;
	LPMMTABLEENTRY	lpmmEntry;
	LPMMCHANNEL	lpmmChan;
	LPBYTE		lpbPatchUsage;
	MMSETUP		mmOldSetup;
	MMSETUP		mmSetup;
	MIDIOUTCAPS	moCaps;
	MMAPERR	mmaperr;
	DWORD	doData;
	WORD	wNumDevs;
	WORD	wOldDevs;
	WORD	wSize;
	WORD	w;
	BOOL	fExists;
	WORD	wIndex;
	WORD	wDev;

	// open file, read in pertinent tables
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READWRITE)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(MMAP_SETUP |
		MMAP_PATCH)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	// check to see if setup name already exists
	fExists = FALSE;
	if ((lpmmEntry = LpGetTableEntry(hSetupTable,
		lpSetup->aszSetupName)) != NULL) {
		// setup name exists.  if the description has changed, we
		// have to re-write the table entry with new description
		if (lstrcmpi(lpmmEntry->szDesc, lpSetup->aszSetupDescription)) {
			lstrcpy(lpmmEntry->szDesc, lpSetup->aszSetupDescription);
			if ((mmaperr = MmaperrWriteTabEntry(MMAP_SETUP,
				NULL, lpmmEntry)) != MMAPERR_SUCCESS) {
exit01:				VFreeTable(MMAP_SETUP | MMAP_PATCH);
				goto exit00;
			}
		}
		doData = lpmmEntry->doData;
		fExists = TRUE;
	}
	// name non-existent, so add a new table entry
	else if ((mmaperr = MmaperrAddMap(MMAP_SETUP,
		(LPVOID)lpSetup, &doData)) != MMAPERR_SUCCESS)
		goto exit01;
	// zero-out the new setup data structure
	_fmemset((LPSTR)&mmSetup, NULL, sizeof(MMSETUP));
	// obtain the number of entrys in the patch table
	lpmmTable = (LPMMTABLE)GlobalLock(hPatchTable);
	wSize = lpmmTable->mmHeader.wEntrys;
	GlobalUnlock(hPatchTable);
	// if there are any patchmaps
	hPatchUsage = NULL;
	if (wSize) {
		// Create table which is 'number-of-patchmaps' in length
		if ((hPatchUsage = GlobalAlloc(GHND, (LONG)wSize)) == NULL) {
			mmaperr = MMAPERR_MEMORY;
			goto exit01;
		}
		lpbPatchUsage = (LPBYTE)GlobalLock(hPatchUsage);
		// if this is not a new map
		if (fExists) {
			// read in old setup data from file
			if (_llseek(iFile, doData, 0) == -1L) {
				mmaperr = MMAPERR_READ;
exit02:				if (hPatchUsage != NULL) {
					GlobalUnlock(hPatchUsage);
					GlobalFree(hPatchUsage);
				}
				goto exit01;
			}
			if (_lread(iFile, (LPSTR)&mmOldSetup,
				sizeof(MMSETUP)) != sizeof(MMSETUP)) {
				mmaperr = MMAPERR_READ;
				goto exit02;
			}
			// set LSB of usage table indices where old setup
			// referenced any respective patchmaps
			for (wIndex = 0; wIndex < 16; wIndex++)
				if (w = mmOldSetup.chMap[wIndex].idxPMapName)
					lpbPatchUsage[w - 1] = LSB;
		}
	}
	// get the number of devices
	wNumDevs = wOldDevs = midiOutGetNumDevs();
	// enumerate any invalid ports from old setup this is not a new map
	if (fExists) {
		wIndex = 0;
		lpmmChan = mmOldSetup.chMap;
	} else
		wIndex = 16;
	for (; wIndex < 16; wIndex++, lpmmChan++) {
		// find out if the port is in the current environment
		wDev = *lpmmChan->szDevice ? 0 : wNumDevs;
		for (; wDev < wNumDevs; wDev++) {
			midiOutGetDevCaps(wDev, &moCaps, sizeof(MIDIOUTCAPS));
			if (!lstrcmpi(moCaps.szPname, lpmmChan->szDevice))
				break;
		}
		// if not, add the unique port name to the invalid port list
		if (wDev == wNumDevs) {
			DWORD	dwUniqueRet;

			// unique-list entry will save this offset
			if ((dwUniqueRet = LiNotUnique(lpmmChan->szDevice,
				&hPortList, (DWORD)wOldDevs)) == -1L) {
				mmaperr = MMAPERR_MEMORY;
exit03:				VFreeUniqueList(&hPortList);
				goto exit02;
			} else if (!dwUniqueRet)
				wOldDevs++;
		}
	}
	// copy over the data for each channel
	lpmmChan = mmSetup.chMap;
	for (wIndex = 0; wIndex < 16; wIndex++, lpmmChan++) {
		// convert the device ID to a device name.
		if (lpSetup->channels[wIndex].wDeviceID == MMAP_ID_NOPORT)
			*lpmmChan->szDevice = NULL;
		else if (lpSetup->channels[wIndex].wDeviceID >= wNumDevs)
			lstrcpy(lpmmChan->szDevice, LszGetUniqueAtOffset(
				(DWORD)lpSetup->channels[wIndex].wDeviceID, hPortList));
		else {
			midiOutGetDevCaps(lpSetup->channels[wIndex].wDeviceID, &moCaps,
				sizeof(MIDIOUTCAPS));
			lstrcpy(lpmmChan->szDevice, moCaps.szPname);
		}
		// copy over channel number and flags.
		lpmmChan->wChannel = lpSetup->channels[wIndex].wChannel;
		lpmmChan->dwFlags = lpSetup->channels[wIndex].dFlags;
		if (lpmmChan->dwFlags & MMAP_PATCHMAP) {
			// do I want a uniqueness-check in here?
			// get the table entry
			lpmmEntry = LpGetTableEntry(hPatchTable,
				lpSetup->channels[wIndex].aszPatchName);
			// set patch name table entry index
			lpmmChan->idxPMapName = lpmmEntry->idxEntry;
			// set MSB at current table index where
			// this setup references a patchmap
			if (wSize)
				lpbPatchUsage[lpmmChan->idxPMapName -
					1] |= MSB;
		}
		// not needed if MMAP_PATCHMAP isn't there, seems clean though
		else
			lpmmChan->idxPMapName = NULL;
	}
	// if there are any patchmaps
	if (wSize) {
		// Check for differences in patchmap referencing.  Compare
		// what patchmaps are now being used to what patchmaps were
		// being used before.  Change the using count accordingly.

		for (wIndex = 0; wIndex < wSize; wIndex++, lpbPatchUsage++)
			if ((*lpbPatchUsage & MSB) &&
				(!(*lpbPatchUsage & LSB))) {
				if ((mmaperr = MmaperrChangeUsing(MMAP_PATCH,
					wIndex + 1, 1)) != MMAPERR_SUCCESS)
					goto exit03;
			} else if (! (*lpbPatchUsage & MSB) &&
				(*lpbPatchUsage & LSB)) 
				if ((mmaperr = MmaperrChangeUsing(MMAP_PATCH,
					wIndex + 1, -1)) != MMAPERR_SUCCESS)
					goto exit03;
		// nuke the usage table
		GlobalUnlock(hPatchUsage);
		GlobalFree(hPatchUsage);
		hPatchUsage = NULL;
	}
	// copy over the setup flags.
	mmSetup.dwFlags = lpSetup->dFlags;
	// write the setup
	if (_llseek(iFile, doData, 0) == -1L) {
		mmaperr = MMAPERR_WRITE;
		goto exit03;
	}
	if (_lwrite(iFile, (LPSTR)&mmSetup,
		sizeof(MMSETUP)) != sizeof(MMSETUP)) {
		mmaperr = MMAPERR_WRITE;
		goto exit03;
	}
	// free the unique invalid port name list
	VFreeUniqueList(&hPortList);
	// free tables, close file and leave
	VFreeTable(MMAP_SETUP | MMAP_PATCH);
	if ((mmaperr = MmaperrFileAccess(MAP_FCLOSE, 0)) != MMAPERR_SUCCESS)
		return mmaperr;
	return MMAPERR_SUCCESS;
} /* MmaperrWriteSetup */

//	-	-	-	-	-	-	-	-	-

//	MmaperrWritePatchmap
// 
//	Write a patchmap to the midi data file.

static	MMAPERR NEAR PASCAL MmaperrWritePatchmap(
	PATCHMAP FAR*	lpPatch)
{
	KEYMAP FAR*	keymap;
	HANDLE		hKeyUsage;
	LPMMTABLE	lpmmTable;	
	LPMMTABLEENTRY	lpmmEntry;
	MMPATCH	mmOldPatch;
	MMPATCH	mmPatch;
	LPWORD	lpidxNames;
	LPBYTE	lpbKeyUsage;
	DWORD	doData;
	DWORD	dwOffset;
	WORD	wSize = NULL;
	BOOL	fExists = FALSE;
	MMAPERR	mmaperr;
	WORD	wIndex;

	// open file, read in pertinent tables
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READWRITE)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(MMAP_PATCH |
		MMAP_KEY)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	// check to see if patch name already exists
	if ((lpmmEntry = LpGetTableEntry(hPatchTable,
		lpPatch->aszPatchMapName)) != NULL) {
		// patch name exists.  if the description has changed, we
		// have to re-write the table entry with new description
		if (lstrcmpi(lpmmEntry->szDesc, lpPatch->aszPatchMapDescription)) {
			lstrcpy(lpmmEntry->szDesc, lpPatch->aszPatchMapDescription);
			if ((mmaperr = MmaperrWriteTabEntry(MMAP_PATCH,
				NULL, lpmmEntry)) != MMAPERR_SUCCESS) {
exit01:				VFreeTable(MMAP_PATCH | MMAP_KEY);
				goto exit00;
			}
		}
		doData = lpmmEntry->doData;
		fExists = TRUE;
	}
	// name is non-existent, so add a new table entry
	else {
		if ((mmaperr = MmaperrAddMap(MMAP_PATCH,
			lpPatch, &doData)) != MMAPERR_SUCCESS)
			goto exit01;
	}
	// zero-out the patch data structure.
	_fmemset((LPSTR)&mmPatch, NULL, sizeof(MMPATCH));
	// obtain the number of entrys in the key table
	lpmmTable = (LPMMTABLE)GlobalLock(hKeyTable);
	wSize = lpmmTable->mmHeader.wEntrys;
	GlobalUnlock(hKeyTable);
	// Create table which is 'number-of-keymaps' in length
	hKeyUsage = NULL;
	if (wSize) {
		if ((hKeyUsage = GlobalAlloc(GHND, (LONG)wSize)) == NULL) {
			mmaperr = MMAPERR_MEMORY;
			goto exit01;
		}
		lpbKeyUsage = (LPBYTE)GlobalLock(hKeyUsage);
	}
	// if not a new patchmap, we need old usage count
	if (fExists) {
		// read in old patch data from file
		if (_llseek(iFile, doData, 0) == -1L) {
			mmaperr = MMAPERR_READ;
exit02:			if (hKeyUsage != NULL) {
				GlobalUnlock(hKeyUsage);
				GlobalFree(hKeyUsage);
			}
			goto exit01;
		}
		if (_lread(iFile, (LPSTR)&mmOldPatch,
			sizeof(MMPATCH)) != sizeof(MMPATCH)) {
			mmaperr = MMAPERR_READ;
			goto exit02;
		}
		mmPatch.wUsing = mmOldPatch.wUsing;
		// if there are keymaps and map is not new, set LSB
		// of usage table indices where old patchmap referenced
		// any respective keymaps
		if (wSize) {
			lpidxNames = mmOldPatch.idxKMapNames;
			for (wIndex = 0; wIndex < MIDIPATCHSIZE; wIndex++, lpidxNames++)
				if (*lpidxNames)
					lpbKeyUsage[*lpidxNames - 1] = LSB;
		}
	}
	dwOffset = sizeof(MIDIPATCHMAP);
	// set max volume scalar to minimum value
	mmPatch.bVMax = 1;
	// copy over data for each patch entry
	keymap = lpPatch->keymaps;
	lpidxNames = mmPatch.idxKMapNames;
	for (wIndex = 0; wIndex < MIDIPATCHSIZE; wIndex++, keymap++, lpidxNames++) {
		DWORD	dwUniqueRet;

		mmPatch.wPMap[wIndex] = ((WORD)keymap->bVolume << 8) | keymap->bDestination;

		// if the current volume is greater than the max volume
		// then set max volume to it
		if (keymap->bVolume > mmPatch.bVMax)
			mmPatch.bVMax = keymap->bVolume;

		// if patch has no keymap, zero out keymap table entry
		// index in file data structure and continue
		if (!lstrcmpi(keymap->aszKeyMapName, szNone)) {
			*lpidxNames = NULL;
			continue;
		}
		// get the table entry
		lpmmEntry = LpGetTableEntry(hKeyTable,
			keymap->aszKeyMapName);
		// set keymap table entry index in file data structure
		*lpidxNames = lpmmEntry->idxEntry;
		// if keymap is unique, add size to global offset
		if ((dwUniqueRet = LiNotUnique(keymap->aszKeyMapName,
			&hKeyList, dwOffset)) == -1L) {
			mmaperr = MMAPERR_MEMORY;
exit03:			VFreeUniqueList(&hKeyList);
			goto exit02;
		} else if (!dwUniqueRet) {
			DWORD	dwSize;

			if ((dwSize = DwGetMapSize(MMAP_KEY,
				keymap->aszKeyMapName)) < MMAPERR_MAXERROR) {
				mmaperr = LOWORD(dwSize);
				goto exit03;
			}
			dwOffset += dwSize;
			// set MSB at current usage table index where
			// this patchmap references a keymap
			if (wSize)
				lpbKeyUsage[*lpidxNames - 1] |= MSB;
		}
	}
	// if there are any keymaps
	if (wSize) {
		// Check for differences in keymap referencing.  Compare
		// what keymaps are now being used to what keymaps were being
		// used before.  Change the using count accordingly.

		for (wIndex = 0; wIndex < wSize; wIndex++, lpbKeyUsage++)
			if ((*lpbKeyUsage & MSB) && (!(*lpbKeyUsage & LSB))) {
				if ((mmaperr = MmaperrChangeUsing(MMAP_KEY,
					wIndex + 1, 1)) != MMAPERR_SUCCESS)
					goto exit03;
			} else if (! (*lpbKeyUsage & MSB) &&
				(*lpbKeyUsage & LSB))
				if ((mmaperr = MmaperrChangeUsing(MMAP_KEY,
					wIndex + 1, -1)) != MMAPERR_SUCCESS)
					goto exit03;
		// nuke the usage table
		GlobalUnlock(hKeyUsage);
		GlobalFree(hKeyUsage);
		hKeyUsage = NULL;
	}
	// set patch size to global offset.
	mmPatch.dwSize = dwOffset;
	// write the patchmap
	if (_llseek(iFile, doData, 0) == -1L) {
		mmaperr = MMAPERR_WRITE;
		goto exit03;
	}
	if (_lwrite(iFile, (LPSTR)&mmPatch,
		sizeof(MMPATCH)) != sizeof(MMPATCH)) {
		mmaperr = MMAPERR_WRITE;
		goto exit03;
	}
	// free the unique keymap name list
	VFreeUniqueList(&hKeyList);
	// free tables, close file and leave
	VFreeTable(MMAP_PATCH | MMAP_KEY);
	if ((mmaperr = MmaperrFileAccess(MAP_FCLOSE, 0)) != MMAPERR_SUCCESS)
		return mmaperr;
	return MMAPERR_SUCCESS;
} /* MmaperrWritePatchmap */

//	-	-	-	-	-	-	-	-	-

//	MmaperrWriteKeymap
//	 
//	Write a keymap to the midi data file.
//
//	1.	If this routine fails it will corrupt the database.

static	MMAPERR NEAR PASCAL MmaperrWriteKeymap (LPMIDIKEYMAP lpKey)
{
	LPMMTABLEENTRY	lpmmEntry;
	MMKEY	mmOldKey;
	MMKEY	mmKey;
	MMAPERR	mmaperr;
	DWORD	doData;
	BOOL	fExists;

	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READWRITE)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(MMAP_KEY)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	if ((lpmmEntry = LpGetTableEntry(hKeyTable,
		lpKey->szName)) != NULL) {
		if (lstrcmpi(lpmmEntry->szDesc, lpKey->szDesc)) {
			lstrcpy(lpmmEntry->szDesc, lpKey->szDesc);
			if ((mmaperr = MmaperrWriteTabEntry(MMAP_KEY,
				NULL, lpmmEntry)) != MMAPERR_SUCCESS) {
exit01:				VFreeTable(MMAP_KEY);
				goto exit00;
			}
		}
		doData = lpmmEntry->doData;
		fExists = TRUE;
	} else {
		if ((mmaperr = MmaperrAddMap(MMAP_KEY,
			(LPVOID)lpKey, &doData)) != MMAPERR_SUCCESS)
			goto exit01;
		mmKey.wUsing = NULL;
		fExists = FALSE;
	}
	// zero-out the keymap data structure
	_fmemset((LPSTR)&mmKey, NULL, sizeof(MMKEY));
	// if not a new keymap, get old usage count
	if (fExists) {
		if (_llseek(iFile, doData, 0) == -1L) {
			mmaperr = MMAPERR_READ;
			goto exit01;
		}
		if (_lread(iFile, (LPSTR)&mmOldKey,
			sizeof(MMKEY)) != sizeof(MMKEY)) {
			mmaperr = MMAPERR_READ;
			goto exit01;
		}
		mmKey.wUsing = mmOldKey.wUsing;
	}
	// copy over flags and keymap data
	mmKey.dwFlags = lpKey->dwFlags;
	_fmemcpy(mmKey.bKMap, lpKey->bKMap, MIDIPATCHSIZE * sizeof(BYTE));
	if (_llseek(iFile, doData, 0) == -1L) {
		mmaperr = MMAPERR_WRITE;
		goto exit01;
	}
	if (_lwrite(iFile, (LPSTR)&mmKey,
		sizeof(MMKEY)) != sizeof(MMKEY)) {
		mmaperr = MMAPERR_WRITE;
		goto exit01;
	}
	VFreeTable(MMAP_KEY);
	if ((mmaperr = MmaperrFileAccess(MAP_FCLOSE, 0)) != MMAPERR_SUCCESS)
		return mmaperr;
	return MMAPERR_SUCCESS;
} /* MmaperrWriteKeymap */

//	-	-	-	-	-	-	-	-	-

//	MmaperrAddMap
//
//	Generic add map routine.
//	Add a map table entry, increment table use count.
//
//	Issues:
//
//	1.	None.

static	MMAPERR NEAR PASCAL MmaperrAddMap(
	WORD	wFlag,
	LPVOID	lpvMap,
	LPDWORD	lpdoData)
{
	HANDLE	hTable;
	LPMMTABLE	lpmmTable;
	LPMMTABLEENTRY	lpmmEntry;
	LPSTR	lpName;
	LPSTR	lpDesc;
	MMTABLEENTRY	mmEntry;
	MMAPERR	mmaperr;
	DWORD	doData;
	WORD	wEntry;
	WORD	wEntrys;
		
	switch (wFlag) {
	case MMAP_SETUP :
		hTable = hSetupTable;
		lpName = ((SETUP FAR*)lpvMap)->aszSetupName;
		lpDesc = ((SETUP FAR*)lpvMap)->aszSetupDescription;
		break;
	case MMAP_PATCH :
		hTable = hPatchTable;
		lpName = ((PATCHMAP FAR*)lpvMap)->aszPatchMapName;
		lpDesc = ((PATCHMAP FAR*)lpvMap)->aszPatchMapDescription;
		break;
	case MMAP_KEY :
		hTable = hKeyTable;
		lpName = ((LPMIDIKEYMAP)lpvMap)->szName;
		lpDesc = ((LPMIDIKEYMAP)lpvMap)->szDesc;
		break;
	}
	lpmmTable = (LPMMTABLE)GlobalLock(hTable);
	wEntrys = lpmmTable->mmHeader.wEntrys;
	lpmmEntry = (LPMMTABLEENTRY)GlobalLock(lpmmTable->hEntrys);
	for (wEntry = 0; wEntry < wEntrys; wEntry++, lpmmEntry++)
		if (!*lpmmEntry->szName)
			break;
	GlobalUnlock(lpmmTable->hEntrys);
	if (wEntry == wEntrys) {
		// Filled table;
		mmaperr = MMAPERR_FULL;
		goto exit00;
	}
	_fmemset(&mmEntry, NULL, sizeof(MMTABLEENTRY));
	lstrcpy(mmEntry.szName, lpName);
	lstrcpy(mmEntry.szDesc, lpDesc);
	mmEntry.idxEntry = wEntry + 1;
	if ((doData = mmEntry.doData = _llseek(iFile, 0L, 2)) == -1L) {
		mmaperr = MMAPERR_WRITE;
exit00:		GlobalUnlock(hTable);
		return mmaperr;
	}
	if ((mmaperr = MmaperrWriteTabEntry(wFlag,
		NULL, &mmEntry)) != MMAPERR_SUCCESS)
		goto exit00;
	lpmmTable->mmHeader.wUsed++;
	if ((mmaperr = MmaperrWriteTabHeader(wFlag,
		&lpmmTable->mmHeader)) != MMAPERR_SUCCESS)
		goto exit00;
	GlobalUnlock(hTable);
	*lpdoData = doData;
	return MMAPERR_SUCCESS;
} /* MmaperrAddMap */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *
 * @api DWORD | mapGetSize | This function retrieves the size in bytes
 *	that will be required to read an entire map into memory.  This
 *	includes the size of any patchmaps and keymaps that the map may
 *	contain.
 *
 * @parm WORD | wFlag | Specifies the type of map of which to get the size.
 *	It may be any of the following:
 *	 
 *	@flag MMAP_SETUP | Get the size of a setup.
 *	@flag MMAP_PATCH | Get the size of a patchmap.
 *	@flag MMAP_KEY | Get the size of a keymap.
 *
 * @parm LPSTR | lpName | Specifies the name of the map of which you
 *	want to get the size.
 *
 * @rdesc An MMAP error code, or the size in bytes required to read in the
 *	map specified by <p lpName>.  If the return value is greater than
 *	MMAPERR_MAXERROR then the return value is a size and not an error.
 */

//
//	This function returns either an error code or the size of the thing.
//	The way you tell the difference is to guess.  The best way to guess
//	is to compare the return value against MMAPERR_MAXERROR, and if it is
//	greater than or equal to that value you've got a size, not an error.
//
//	Issues:
//
//	1.	None.

DWORD   FAR PASCAL mapGetSize(
	WORD	wFlag,
	LPSTR	lpName)
{
	switch (wFlag) {
	case MMAP_SETUP :
		return DwGetSetupSize(lpName);
	case MMAP_PATCH :
	case MMAP_KEY :
		return DwGetMapSize(wFlag, lpName);
	}
} /* mapGetSize */

//	-	-	-	-	-	-	-	-	-

//	DwGetSetupSize
//
//	Get the size of a setup.
//
//	This function returns either an error code or the size of the thing.
//	The way you tell the difference is to guess.  The best way to guess
//	is to compare the return value against MMAPERR_MAXERROR, and if it is
//	greater than or equal to that value you've got a size, not an error.
//
//	Issues:
//
//	1.	None.

static	DWORD NEAR PASCAL DwGetSetupSize(
	LPSTR	lpName)
{
	LPMMTABLEENTRY	lpmmEntry;
	LPMMCHANNEL	lpmmChan;
	MMAPERR	mmaperr;
	MMSETUP	mmSetup;
	DWORD	dwRet;
	DWORD	dwOffset;
	int	i;
	
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return (DWORD)mmaperr;
	if ((mmaperr = MmaperrReadTable(MMAP_SETUP |
		MMAP_PATCH)) != MMAPERR_SUCCESS) {
		dwRet = (DWORD)mmaperr;
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return dwRet;
	}
	// if name isn't in the file, get outta here
	if ((lpmmEntry = LpGetTableEntry(hSetupTable, lpName)) == NULL) {
		dwRet = (DWORD)MMAPERR_INVALIDSETUP;
exit01:		VFreeTable(MMAP_SETUP | MMAP_PATCH);
		goto exit00;
	}
	// intialize offset
	dwOffset = sizeof(MIDIMAP);
	// read in the setup data
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		dwRet = (DWORD)MMAPERR_READ;
		goto exit01;
	}
	if (_lread(iFile, (LPSTR)&mmSetup,
		sizeof(MMSETUP)) != sizeof(MMSETUP)) {
		dwRet = (DWORD)MMAPERR_READ;
		goto exit01;
	}
	lpmmChan = mmSetup.chMap;
	for (i = 0; i < 16; i++, lpmmChan++) {
		DWORD	dwUniqueRet;

		// if no patchmap then continue
		if (!lpmmChan->idxPMapName)
			continue;
		// assuming patchmap actually exists here
		lpmmEntry = LpGetTableEntry(hPatchTable,
			MAKEID(lpmmChan->idxPMapName));
		// if patchmap is unique, add size to global offset
		if ((dwUniqueRet = LiNotUnique(lpmmEntry->szName,
			&hPatchList, dwOffset)) == -1L) {
			dwRet = (DWORD)MMAPERR_MEMORY;
			goto exit01;
		} else if (!dwUniqueRet) {
			if ((dwRet = DwGetMapSize(MMAP_PATCH,
				NULL)) < MMAPERR_MAXERROR) {
				VFreeUniqueList(&hPatchList);
				goto exit01;
			}
			dwOffset += dwRet;
		}
	}
	// free the unique patchmap list
	VFreeUniqueList(&hPatchList);
	VFreeTable(MMAP_SETUP | MMAP_PATCH);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return (dwOffset < (DWORD)MMAPERR_MAXERROR) ? (DWORD)MMAPERR_INVALIDSETUP : dwOffset;
} /* DwGetSetupSize */

//	-	-	-	-	-	-	-	-	-

//	DwGetMapSize
// 
//	Get the size of a patchmap or keymap.
//
//	This function returns either an error code or the size of the thing.
//	The way you tell the difference is to guess.  The best way to guess
//	is to compare the return value against MMAPERR_MAXERROR, and if it is
//	greater than or equal to that value you've got a size, not an error.
//
//	Remarks:
//
//	1.	None.

static	DWORD NEAR PASCAL DwGetMapSize(
	WORD	wFlag,
	LPSTR	lpName)
{
	LPMMTABLEENTRY lpmmEntry;
	LPHANDLE lphTable;
	MMPATCH	mmPatch;
	MMAPERR	mmaperr;
	DWORD	dwRet;
	
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return (DWORD)mmaperr;
	if ((mmaperr = MmaperrReadTable(wFlag)) != MMAPERR_SUCCESS) {
		dwRet = (DWORD)mmaperr;
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return dwRet;
	}
	lphTable = (wFlag == MMAP_PATCH) ? &hPatchTable : &hKeyTable;
	if ((lpmmEntry = LpGetTableEntry(*lphTable, lpName)) == NULL) {
		dwRet = (wFlag == MMAP_PATCH) ?
			(DWORD)MMAPERR_INVALIDPATCH :
			(DWORD)MMAPERR_INVALIDKEY;
		VFreeTable(wFlag);
		goto exit00;
	}
	switch (wFlag) {
	case MMAP_PATCH :
		// patchmaps have the size stored in the file.
		if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
			dwRet = (DWORD)MMAPERR_READ;
			break;
		}
		if (_lread(iFile, (LPSTR)&mmPatch,
			sizeof(MMPATCH)) != sizeof(MMPATCH)) {
			dwRet = (DWORD)MMAPERR_READ;
			break;
		}
		dwRet = mmPatch.dwSize;
		if (dwRet < (DWORD)MMAPERR_MAXERROR)
			dwRet = MMAPERR_INVALIDPATCH;
		break;
	case MMAP_KEY:
		// keymaps are all the same size.
		dwRet = sizeof(MIDIKEYMAP);
		break;
	}
	VFreeTable(wFlag);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return dwRet;
} /* DwGetMapSize */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *
 * @api DWORD | mapDelete | This function deletes a map from the midi
 *	 data file.
 *
 * @parm WORD | wFlag | Specifies the type of map to be deleted.
 *	It may be any of the following:
 *	 
 *	@flag MMAP_SETUP | Delete a setup.
 *	@flag MMAP_PATCH | Delete a patchmap.
 *	@flag MMAP_KEY | Delete a keymap.
 *
 * @parm LPSTR | lpName | Specifies the name of the map to be deleted.
 *
 * @rdesc Returns a MMAP error code or zero on success.
 */

//	Issues:
//
//	1.	If this function fails it will corrupt the database.

MMAPERR FAR PASCAL mapDelete(
	WORD	wFlag,
	LPSTR	lpName)
{
	HANDLE		hUsage;
	LPMMCHANNEL	lpmmChan;
	LPMMTABLE	lpmmTable;
	LPMMTABLEHEADER	lpmmHeader;
	LPMMTABLEENTRY	lpmmEntry;
	LPHANDLE	lphTable;
	LPHANDLE	lphUsageTable;
	LPWORD	lpidxNames;
	LPBYTE	lpbUsage;
	MMSETUP	mmSetup;
	MMPATCH	mmPatch;
	MMAPERR	mmaperr;
	WORD	wGarbage;		// size of thing getting deleted
	WORD	wSize;
	WORD	wIdx;			// index of deleted entry in table
	WORD	wUsageFlag = NULL;
	WORD	wNumPos;		// # of positions; setup=16, patch=128
	int	idxEntry;		// table index
	WORD	wIndex;

	// grab the appropriate table, structure size and usage info
	switch (wFlag) {
	case MMAP_SETUP:
		lphTable = &hSetupTable;
		wGarbage = sizeof(MIDIMAP);
		lphUsageTable = &hPatchTable;
		wUsageFlag = MMAP_PATCH;
		wNumPos = 16;
		break;
	case MMAP_PATCH:
		lphTable = &hPatchTable;
		lphUsageTable = &hKeyTable;
		wUsageFlag = MMAP_KEY;
		wGarbage = sizeof(MIDIPATCHMAP);
		wNumPos = MIDIPATCHSIZE;
		break;
	case MMAP_KEY:
		lphTable = &hKeyTable;
		wGarbage = sizeof(MIDIKEYMAP);
		break;
	}
	// open file, read in appropriate table(s)
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READWRITE)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(wFlag |
		wUsageFlag)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	if ((lpmmEntry = LpGetTableEntry(*lphTable, lpName)) == NULL) {
		switch (wFlag) {
		case MMAP_SETUP:
			mmaperr = MMAPERR_INVALIDSETUP;
			break;
		case MMAP_PATCH:
			mmaperr = MMAPERR_INVALIDPATCH;
			break;
		case MMAP_KEY:
			mmaperr = MMAPERR_INVALIDKEY;
			break;
		}
exit01:		VFreeTable(wFlag | wUsageFlag);
		goto exit00;
	}
	// save the table index
	idxEntry = lpmmEntry->idxEntry;
	if (wUsageFlag) {
		// obtain the number of entrys in the usage table
		lpmmTable = (LPMMTABLE)GlobalLock(*lphUsageTable);
		wSize = lpmmTable->mmHeader.wEntrys;
		GlobalUnlock(*lphUsageTable);
		// read in setup or patchmap, set optimization pointer
		if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
			mmaperr = MMAPERR_READ;
			goto exit01;
		}
		if (wUsageFlag == MMAP_PATCH) {
			if (_lread(iFile, (LPSTR)&mmSetup,
				sizeof(MMSETUP)) != sizeof(MMSETUP)) {
				mmaperr = MMAPERR_READ;
				goto exit01;
			}
			lpmmChan = mmSetup.chMap;
		} else {
			if (_lread(iFile, (LPSTR)&mmPatch,
				sizeof(MMPATCH)) != sizeof(MMPATCH)) {
				mmaperr = MMAPERR_READ;
				goto exit01;
			}
			lpidxNames = mmPatch.idxKMapNames;
		}
		// create table which is 'number-of-maps' in length
		if (wSize) {
			if ((hUsage = GlobalAlloc(GHND,
				(LONG)wSize)) == NULL) {
				mmaperr = MMAPERR_MEMORY;
				goto exit01;
			}
			lpbUsage = (LPBYTE)GlobalLock(hUsage);
			// set flags in table saying which patchmaps or
			// keymaps this setup or patchmap references,
			// respectively
			for (wIndex = 0; wIndex < wNumPos; wIndex++) {
				if (wUsageFlag == MMAP_PATCH) {
					wIdx = lpmmChan->idxPMapName;
					lpmmChan++;
				} else {
					wIdx = *lpidxNames;
					lpidxNames++;
				}
				if (wIdx)
					lpbUsage[wIdx - 1] = 1;
			}
			// go through table and decrement usage count
			// of any entrys that are non zero
			for (wIndex = 0; wIndex < wSize; wIndex++, lpbUsage++) {
				if (!*lpbUsage)
					continue;
				if ((mmaperr = MmaperrChangeUsing(wUsageFlag,
					wIndex + 1, -1)) != MMAPERR_SUCCESS) {
//					wIndex + -1, 1)) != MMAPERR_SUCCESS) {
					GlobalUnlock(hUsage);
					GlobalFree(hUsage);
					goto exit01;
				}
			}
			GlobalUnlock(hUsage);
			GlobalFree(hUsage);
		}
	}
	_fmemset(lpmmEntry->szName, NULL, MMAP_MAXNAME);
	_fmemset(lpmmEntry->szDesc, NULL, MMAP_MAXDESC);
	lpmmEntry->doData = 0L;
	lpmmEntry->idxEntry = NULL;
	if ((mmaperr = MmaperrWriteTabEntry(wFlag,
		idxEntry, lpmmEntry)) != MMAPERR_SUCCESS)
		goto exit01;			// Yes, 01, not 02.
	lpmmTable = (LPMMTABLE)GlobalLock(*lphTable);
	lpmmHeader = &lpmmTable->mmHeader;
	lpmmHeader->wUsed--;
	if ((mmaperr = MmaperrWriteTabHeader(wFlag,
		lpmmHeader)) != MMAPERR_SUCCESS) {
		GlobalUnlock(*lphTable);
		goto exit01;			// Yes, 01, not 02.
	}
	GlobalUnlock(*lphTable);
	if ((mmaperr = MmaperrGarbage(wGarbage)) != MMAPERR_SUCCESS)
		goto exit01;			// Yes, 01, not 02.
	VFreeTable(wFlag | wUsageFlag);
	if ((mmaperr = MmaperrFileAccess(MAP_FCLOSE, 0)) != MMAPERR_SUCCESS)
		return mmaperr;
	return MMAPERR_SUCCESS;
} /* mapDelete */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *
 * @api DWORD | mapEnumerate | This function enumerates the names and
 *	descriptions of all the maps of the specified type found in the
 *	midi data file, or the names and device id's of the ports a setup
 *	accesses.	 
 *
 * @parm WORD | wFlag | Specifies the type of enumerate to be performed.  It
 *	 may be any one of the following values:
 *
 * @flag MMAP_SETUP | Enumerate setup names.
 * @flag MMAP_PATCH | Enumerate patchmap names.
 * @flag MMAP_KEY | Enumerate keymap names.
 * @flag MMAP_PORTS | Enumerate ports in a setup.
 *
 * @parm ENUMPROC | lpfnCallback | Specifies the procedure-instance address of
 *	the callback function to be called with the name of each map.
 *
 * @parm DWORD | dwUser | If <p wFlag> is <f MMAP_SETUP>, <f MMAP_PATCH>, or
 *	<f MMAP_KEY>, this parameter specifies a user variable that will be
 *	passed to the callback function along with the name of each map.  If
 *	<p wFlag> is <f MMAP_PORTS>, this parameter specifies a far pointer
 *	to a setup name.
 *
 * @rdesc Returns a MMAP error code or zero on success.
 *
 * @comm <p lpfnCallBack> must be obtained using the <f MakeProcInstance>
 *	call, must use the pascal calling convention, must be declared FAR,
 *	and must be under the EXPORTS section in your applications .DEF file.
 *
 * @cb BOOL FAR PASCAL | EnumerateCallback | The callback function for
 *      <f mapEnumerate>.
 *
 * @parm LPSTR | lpName | If <p wFlag> is <f MMAP_SETUP>, <f MMAP_PATCH>, or
 *	<f MMAP_KEY>, this parameter specifies the name of a map of that type.
 *	If <p wFlag> is <f MMAP_PORTS>, this parameter is a number in the
 *	range of 1 to 16 which specifies the channel on which the supplied
 *	port <p lpDesc> is mapped.
 *
 * @parm LPSTR | lpDesc | If <p wFlag> is <f MMAP_SETUP>, <f MMAP_PATCH>, or
 *	<f MMAP_KEY>, this parameter specifies the description of the map in
 *	the <p lpName> parameter.  If <p wFlag> is <f MMAP_PORTS>, this
 *	parameter specifies the name of a port accessed by the setup.
 *
 * @parm DWORD | dwUser | If <p wFlag> is <f MMAP_SETUP>, <f MMAP_PATCH>, or
 *	<f MMAP_KEY>, this parameter specifies a user variable.  If <p wFlag>
 *	is <f MMAP_PORTS>, this parameter specifies the device ID of the
 *	supplied port <p lpDesc>.  In this case, if the port is not available
 *	in the current environment, the device ID is equal to the constant
 *	MMAP_ID_NOPORT.
 *
 * @rdesc It should return non-zero as long as it wants to continue being
 *	called with successive map or port names.  <f mapEnumerate> will stop
 *	enumerating when the callback function returns zero.
 */

//	Issues:
//
//	1.	It regards elements with a zero first byte as "not counting"
//		in the count of elements in a table.  If this is a bad
//		assertion, this routine has a bug.

MMAPERR FAR PASCAL mapEnumerate(
	WORD	wFlag,
	ENUMPROC lpfnCallback,
	DWORD	dwUser)
{
	LPHANDLE	lphTable;
	LPMMTABLE	lpmmTable;
	LPMMTABLEENTRY	lpmmEntry;
	WORD		wEnum;
	WORD		wUsed;
	MMAPERR	mmaperr;
	
	switch (wFlag) {
	case MMAP_SETUP :
		lphTable = &hSetupTable;
		break;
	case MMAP_PATCH :
		lphTable = &hPatchTable;
		break;
	case MMAP_KEY :
		lphTable = &hKeyTable;
		break;
	case MMAP_PORTS :
		return MmaperrEnumPorts(lpfnCallback, (LPSTR)dwUser);
	}
	if ((mmaperr = MmaperrReadTable(wFlag)) != MMAPERR_SUCCESS)
		return mmaperr;
	lpmmTable = (LPMMTABLE)GlobalLock(*lphTable);
	lpmmEntry = (LPMMTABLEENTRY)GlobalLock(lpmmTable->hEntrys);
	wUsed = lpmmTable->mmHeader.wUsed;
	for (wEnum = 0; wEnum < wUsed; lpmmEntry++) {
		if (!*lpmmEntry->szName)
			continue;
		if (!(*lpfnCallback)(lpmmEntry->szName,
			lpmmEntry->szDesc, dwUser))
			break;
		wEnum++;
	}
	GlobalUnlock(lpmmTable->hEntrys);
	GlobalUnlock(*lphTable);
	VFreeTable(wFlag);
	return MMAPERR_SUCCESS;
} /* mapEnumerate */

//	-	-	-	-	-	-	-	-	-

//	MmaperrEnumPorts
//
//	Enumerate the ports in a setup.
//	 
//	Side-effects:
//
//	1.	None.
//
//	Remarks:
//
//	1.	If the enumeration function fails, this function won't
//		let you know.

static	MMAPERR NEAR PASCAL MmaperrEnumPorts(
	ENUMPROC	lpfnCallback,
	LPSTR	lpSetupName)
{
	LPMMTABLEENTRY	lpmmEntry;
	LPMMCHANNEL	lpmmChan;
	MIDIOUTCAPS	moCaps;
	MMSETUP	mmSetup;
	MMAPERR	mmaperr;
	WORD	wNumDevs;
	WORD	wDeviceID;
	int	i;

	// open file, read in setup table
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(MMAP_SETUP)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	// assuming setup actually exists
	if ((lpmmEntry = LpGetTableEntry(hSetupTable,
		lpSetupName)) == NULL) {
		mmaperr = MMAPERR_INVALIDSETUP;
exit01:		VFreeTable(MMAP_SETUP);
		goto exit00;
	}
	// read in setup data from file
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	if (_lread(iFile, (LPSTR)&mmSetup,
		sizeof(MMSETUP)) != sizeof(MMSETUP)) {
		mmaperr = MMAPERR_READ;
		goto exit01;
	}
	// grab the number of devices in the current environment
	wNumDevs = midiOutGetNumDevs();
	// set an optimization-pointer
	lpmmChan = mmSetup.chMap;
	for (i = 0; i < 16; i++, lpmmChan++) {
		// if no device name, then nothing to enumerate
		if (!*lpmmChan->szDevice)
			continue;
		// convert device name to device ID.  If device name doesn't
		// exist in the current environment, set ID to MMAP_ID_NOPORT
		for (wDeviceID = 0; wDeviceID < wNumDevs; wDeviceID++) {
			midiOutGetDevCaps(wDeviceID, &moCaps,
				sizeof(MIDIOUTCAPS));
			if (!lstrcmpi(moCaps.szPname, lpmmChan->szDevice))
				break;
		}
		if (wDeviceID == wNumDevs) 
			wDeviceID = MMAP_ID_NOPORT;
		if (!(*lpfnCallback)((LPSTR)(DWORD)i + 1,
			lpmmChan->szDevice, (DWORD)wDeviceID))
			break;
	}
	// free table, close file and leave
	VFreeTable(MMAP_SETUP);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return MMAPERR_SUCCESS;
} /* MmaperrEnumPorts */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *
 * @api DWORD | mapGetUsageCount | Get the usage count for a patchmap or
 *	keymap.
 *
 * @parm WORD | wFlag | Specifies the type of map to get the usage count for.
 *	It may be any one of the following values:
 *
 * @flag MMAP_PATCH | Get the usage count for a patchmap.
 * @flag MMAP_KEY | Get the usage count for a keymap.
 *
 * @parm LPSTR | lpName | Specifies the name of the map to get the usage
 *	count for.
 *
 * @rdesc Returns a MMAP error code, or the usage count for the map
 *	specified by <p lpName> in the high-order word.
 *
 * @comm Usage counts are used in order to determine whether it is okay to
 *	delete a patchmap or keymap.  If a setup accesses a patchmap, the
 *	usage count for that patchmap will be 1, and hence it should not be
 *	deleted.  The same is true for patchmaps accessing keymaps.  The
 *	mapDelete function does not look for or care about this number, so
 *	it is up to YOU to determine whether a patchmap or keymap has a zero
 *	usage count before calling mapDelete.
 */

//	Side-effects:
//
//	1.	None.

DWORD   FAR PASCAL mapGetUsageCount(
	WORD	wFlag,
	LPSTR	lpName)
{
	LPMMTABLEENTRY	lpmmEntry;
	MMPATCH	mmPatch;
	MMKEY	mmKey;
	MMAPERR	mmaperr;
	DWORD	dwRet;
	
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return MAKELONG(mmaperr, 0);
	if ((mmaperr = MmaperrReadTable(wFlag)) != MMAPERR_SUCCESS) {
		dwRet = MAKELONG(mmaperr, 0);
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return dwRet;
	}
	switch (wFlag) {
	case MMAP_PATCH:
		if ((lpmmEntry = LpGetTableEntry(hPatchTable,
			lpName)) != NULL) {
			if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
				dwRet = MAKELONG(MMAPERR_READ, 0);
exit01:				VFreeTable(wFlag);
				goto exit00;
			}
			if (_lread(iFile, (LPSTR)&mmPatch,
				sizeof(MMPATCH)) != sizeof(MMPATCH)) {
				dwRet = MAKELONG(MMAPERR_READ, 0);
				goto exit01;
			}
			dwRet = MAKELONG(MMAPERR_SUCCESS, mmPatch.wUsing);
exit02:			VFreeTable(wFlag);
			(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
			return dwRet;
		} else {
			dwRet = MAKELONG(MMAPERR_INVALIDPATCH, 0);
			goto exit01;
		}
		break;		// This "break" is actually unreachable.
	case MMAP_KEY:
		if ((lpmmEntry = LpGetTableEntry(hKeyTable,
			lpName)) != NULL) {
			if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
				dwRet = MAKELONG(MMAPERR_READ, 0);
				goto exit01;
			}
			if (_lread(iFile, (LPSTR)&mmKey,
				sizeof(MMKEY)) != sizeof(MMKEY)) {
				dwRet = MAKELONG(MMAPERR_READ, 0);
				goto exit01;
			}
			dwRet = MAKELONG (MMAPERR_SUCCESS, mmKey.wUsing);
			goto exit02;
		} else {
			dwRet = MAKELONG(MMAPERR_INVALIDPATCH, 0);
			goto exit01;
		}
		break;		// This "break" is actually unreachable.
	}
} /* mapGetUsageCount */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *	 
 * @api DWORD | mapPatchMapInSetup | Determine if a patchmap is used within a
 *	setup.
 * 
 * @parm LPSTR | lpPatchName | Specifies the name of the patchmap.
 *
 * @parm LPSTR | lpSetupName | Specifies the name of the setup.
 *
 * @rdesc Returns a MMAP error code, or non-zero in the high-order word if the
 *	given patchmap is used within the given setup.
 *	 
 * @xref mapKeyMapInSetup
 */

//	Side-effects:
//
//	1.	None.

DWORD   FAR PASCAL mapPatchMapInSetup(
	LPSTR	lpPatchName,
	LPSTR	lpSetupName)
{
	LPMMTABLEENTRY	lpmmEntry;
	LPMMCHANNEL	lpmmChan;
	MMSETUP	mmSetup;
	DWORD	dwRet;
	MMAPERR	mmaperr;
	int	i;

	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return MAKELONG(mmaperr, 0);
	if ((mmaperr = MmaperrReadTable(MMAP_SETUP |
		MMAP_PATCH)) != MMAPERR_SUCCESS) {
		dwRet = MAKELONG(mmaperr, 0);
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return dwRet;
	}
	if ((lpmmEntry = LpGetTableEntry(hSetupTable,
		lpSetupName)) == NULL) {
		dwRet = MAKELONG(MMAPERR_INVALIDSETUP, 0);
exit01:		VFreeTable(MMAP_SETUP | MMAP_PATCH);
		goto exit00;
	}
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		dwRet = MAKELONG(MMAPERR_READ, 0);
		goto exit01;
	}
	if (_lread(iFile, (LPSTR)&mmSetup,
		sizeof(MMSETUP)) != sizeof(MMSETUP)) {
		dwRet = MAKELONG(MMAPERR_READ, 0);
		goto exit01;
	}
	lpmmChan = mmSetup.chMap;
	for (i = 0; i < 16; i++, lpmmChan++) {
		if (!lpmmChan->idxPMapName)
			continue;
		lpmmEntry = LpGetTableEntry(hPatchTable,
			MAKEID(lpmmChan->idxPMapName));
		if (!lstrcmpi(lpPatchName, lpmmEntry->szName))
			break;
	}
	VFreeTable(MMAP_SETUP | MMAP_PATCH);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return MAKELONG(MMAPERR_SUCCESS, (i < 16) ? 1 : 0);
} /* mapPatchMapInSetup */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *	 
 * @api DWORD | mapKeyMapInSetup | Determine if a keymap is used within a
 *	setup.
 * 
 * @parm LPSTR | lpKeyName | Specifies the name of the keymap.
 *
 * @parm LPSTR | lpSetupName | Specifies the name of the setup.
 *
 * @rdesc Returns a MMAP error code, or non-zero in the high-order word
 *	if the given keymap is used within the given patchmap.
 *	 
 * @xref mapPatchMapInSetup
 */

DWORD   FAR PASCAL mapKeyMapInSetup(
	LPSTR	lpKeyName,
	LPSTR	lpSetupName)
{
	LPMMTABLEENTRY	lpmmEntry;
	LPMMCHANNEL	lpmmChan;
	MMSETUP	mmSetup;
	MMPATCH	mmPatch;
	LPWORD	lpidxKMap;
	DWORD	dwRet;
	MMAPERR	mmaperr;
	int	i;
	int	j;

	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return MAKELONG(mmaperr, 0);
	if ((mmaperr = MmaperrReadTable(MMAP_SETUP | MMAP_PATCH |
		MMAP_KEY)) != MMAPERR_SUCCESS) {
		dwRet = MAKELONG(mmaperr, 0);
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return dwRet;
	}
	if ((lpmmEntry = LpGetTableEntry(hSetupTable,
		lpSetupName)) == NULL) {
		dwRet = MAKELONG(MMAPERR_INVALIDSETUP, 0);
exit01:		VFreeTable(MMAP_SETUP | MMAP_PATCH | MMAP_KEY);
		goto exit00;
	}
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		dwRet = MAKELONG(MMAPERR_READ, 0);
		goto exit01;
	}
	if (_lread(iFile, (LPSTR)&mmSetup,
		sizeof(MMSETUP)) != sizeof(MMSETUP)) {
		dwRet = MAKELONG(MMAPERR_READ, 0);
		goto exit01;
	}
	lpmmChan = mmSetup.chMap;
	dwRet = MAKELONG(MMAPERR_SUCCESS, 0);
	for (i = 0; i < 16; i++, lpmmChan++) {
		DWORD	dwUniqueRet;

		if (!lpmmChan->idxPMapName)
			continue;
		lpmmEntry = LpGetTableEntry(hPatchTable,
			MAKEID(lpmmChan->idxPMapName));
		if ((dwUniqueRet = LiNotUnique(lpmmEntry->szName,
			&hPatchList, 0L)) == -1L) {	// Pass 0L in the
							// "dwOffset" field
							//  because it's
							//  never used.
			dwRet = MAKELONG(MMAPERR_MEMORY, 0);
exit02:			VFreeUniqueList(&hPatchList);
			goto exit01;
		} else if (dwUniqueRet)
			continue;
		if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
			dwRet = MAKELONG(MMAPERR_READ, 0);
			goto exit02;
		}
		if (_lread(iFile, (LPSTR)&mmPatch,
			sizeof(MMPATCH)) != sizeof(MMPATCH)) {
			dwRet = MAKELONG(MMAPERR_READ, 0);
			goto exit02;
		}
		lpidxKMap = mmPatch.idxKMapNames;
		for (j = 0; j < MIDIPATCHSIZE; j++, lpidxKMap++) {
			if (!*lpidxKMap)
				continue;
			lpmmEntry = LpGetTableEntry(hKeyTable,
				MAKEID(*lpidxKMap));
			if (!lstrcmpi(lpKeyName, lpmmEntry->szName)) {
				dwRet = MAKELONG(MMAPERR_SUCCESS, 1);
                                break;
                        }
		}
		if (j < MIDIPATCHSIZE)
			break;
	}
	VFreeUniqueList(&hPatchList);
	// free tables, close file and leave
	VFreeTable(MMAP_SETUP | MMAP_PATCH | MMAP_KEY);
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return dwRet;
} /* mapKeyMapInSetup */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *
 * @api DWORD | mapExists | Deterine if a map exists by the given name.
 *
 * @parm WORD | wFlag | Specifies the type of map of which existence is
 *	to be determined. It may be any of the following:
 *
 *	@flag MMAP_SETUP | Determine if a setup exists.
 *	@flag MMAP_PATCH | Determine if a patchmap exists. 
 *	@flag MMAP_KEY |  Determine if a keymap exists.
 *
 * @parm LPSTR | lpName | Specifies the name of the map.
 *
 * @rdesc Returns a MMAP error code in the low word.  The the call succeeds,
 *      returns non-zero in the high-order word if a map exists by the given
 *	name.
 */

//	Side-effects:
//
//	1.	None.

DWORD FAR PASCAL mapExists(
	WORD	wFlag,
	LPSTR	lpName)
{
	LPHANDLE	lphTable;
	LPMMTABLEENTRY	lpmmEntry;
	MMAPERR	mmaperr;
	
	switch (wFlag) {
	case MMAP_SETUP:
		lphTable = &hSetupTable;
		break;
	case MMAP_PATCH:
		lphTable = &hPatchTable;
		break;
	case MMAP_KEY:
		lphTable = &hKeyTable;
		break;
	}
	if ((mmaperr = MmaperrReadTable(wFlag)) != MMAPERR_SUCCESS)
		return MAKELONG(mmaperr, 0);
	lpmmEntry = LpGetTableEntry(*lphTable, lpName);
	VFreeTable(wFlag);
	return MAKELONG(MMAPERR_SUCCESS, (lpmmEntry != NULL) ? 1 : 0);
} /* mapExists */

//	-	-	-	-	-	-	-	-	-

//	LiNotUnique
//
//	Return 0L if the supplied name is unique.  Otherwise return an
//	offset from the base of the current setup or patchmap where the map
//	exists, or the channel number which accesses the invalid port.
//
//	Uniqueness is determined by the presence of the name on its respective
//	list; hPatchList for patchmap names; hKeyList for keymap names;
//	hPortList for port names
//
//	Remarks:
//
//	1.	I don't understand the above documentation.  The function does
//		a whole hell of a lot more than this, not quite the way it's
//		stated above.
//
//	Changes:
//
//	1.	Returns -1L if the "GlobalAlloc" fails.
//
//	IF THIS FUNCTION RETURNS FAILURE IT'S BECAUSE IT'S OUT OF MEMORY!!

static	DWORD NEAR PASCAL LiNotUnique(
	LPSTR	lpName,
	LPHANDLE lphList,
	DWORD	dwOffset)
{
	LPUNIQUEMAP	lpumEntry;
	HANDLE	hCur;
	HANDLE	hPrev = NULL;

	for (hCur = *lphList; hCur;) {
		lpumEntry = (LPUNIQUEMAP)GlobalLock(hCur);
		if (!lstrcmpi(lpumEntry->szName, lpName)) {
			DWORD	liRet;

			liRet = lpumEntry->dwOffset;
			GlobalUnlock(hCur);
			return liRet;
		}
		hPrev = hCur;
		if ((hCur = lpumEntry->hNext) != NULL)
			GlobalUnlock(hPrev);
	}
	if ((hCur = GlobalAlloc(GHND, (DWORD)sizeof(UNIQUEMAP))) == NULL) {
		if (hPrev != NULL)
			GlobalUnlock(hPrev);
		return -1L;
	}
	if (hPrev != NULL) {
		lpumEntry->hNext = hCur;
		GlobalUnlock(hPrev);
	} else
		*lphList = hCur;
	lpumEntry = (LPUNIQUEMAP)GlobalLock(hCur);
	lstrcpy(lpumEntry->szName, lpName);
	lpumEntry->dwOffset = dwOffset;
	lpumEntry->hNext = NULL;
	GlobalUnlock(hCur);
	return 0L;
} /* LiNotUnique */

//	-	-	-	-	-	-	-	-	-

//	LszGetUniqueAtOffset
//
//	Return a unique name given an offset.
//
//	Remarks:
//
//	1.	I don't think this can fail, although there's a weird case
//		if you run out of list.  In this case you get an empty string.
//		I'm not sure if this is bad or not.

static	LPSTR NEAR PASCAL LszGetUniqueAtOffset(
	DWORD	dwOffset,
	HANDLE	hList)
{
	static char szUnique[MAX_UNIQUENAME];

	*szUnique = 0;
	while (hList) {
		HANDLE	hNext;
		LPUNIQUEMAP lpumEntry;

		lpumEntry = (LPUNIQUEMAP)GlobalLock(hList);
		if (dwOffset == lpumEntry->dwOffset) {
			lstrcpy(szUnique, lpumEntry->szName);
			GlobalUnlock(hList);
			break;
		}
		hNext = lpumEntry->hNext;
		GlobalUnlock(hList);
		hList = hNext;
	}
	return (LPSTR)szUnique;
} /* LszGetUniqueAtOffset */

//	-	-	-	-	-	-	-	-	-

//
//	VFreeUniqueList
//
//	Free up the memory associated with a unique name list.
//
//	Side-effects:
//
//	1.	None.

static	VOID NEAR PASCAL VFreeUniqueList(
	LPHANDLE	lphList)
{
	for (; *lphList != NULL; ) {
		HANDLE		hPrev;
		LPUNIQUEMAP	lpumEntry;

		hPrev = *lphList;
		lpumEntry = (LPUNIQUEMAP)GlobalLock(hPrev);
		*lphList = lpumEntry->hNext;
		GlobalUnlock(hPrev);
		GlobalFree(hPrev);
	}
} /* VFreeUniqueList */

//	-	-	-	-	-	-	-	-	-

//	MmaperrChangeUsing
//
//	Change the usage count of a patchmap or keymap.
//	 
//	Side-effects:
//
//	1.	None.

static	MMAPERR NEAR PASCAL MmaperrChangeUsing(
	WORD	wFlag,
	WORD	wIdx,
	int	iVal)
{
	HANDLE	hTable;
	LPMMTABLEENTRY	lpmmEntry;
	MMPATCH	mmPatch;
	MMAPERR	mmaperr;
	MMKEY	mmKey;
	
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READWRITE)) != MMAPERR_SUCCESS)
		return mmaperr;
	if ((mmaperr = MmaperrReadTable(wFlag)) != MMAPERR_SUCCESS) {
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	hTable = (wFlag == MMAP_PATCH) ? hPatchTable : hKeyTable;
	lpmmEntry = LpGetTableEntry(hTable,		// No error return
		MAKEID(wIdx));				//  is possible.
	if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
		mmaperr = MMAPERR_READ;
exit01:		VFreeTable(wFlag);
		goto exit00;
	}
	switch (wFlag) {
	case MMAP_PATCH:
		if (_lread(iFile, (LPSTR)&mmPatch,
			sizeof(MMPATCH)) != sizeof(MMPATCH)) {
			mmaperr = MMAPERR_READ;
			goto exit01;
		}
		mmPatch.wUsing += iVal;
		if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
			mmaperr = MMAPERR_WRITE;
			goto exit01;
		}
		if (_lwrite(iFile, (LPSTR)&mmPatch,
			sizeof(MMPATCH)) != sizeof(MMPATCH)) {
			mmaperr = MMAPERR_WRITE;
			goto exit01;
		}
		break;
	case MMAP_KEY:
		if (_lread(iFile, (LPSTR)&mmKey,
			sizeof(MMKEY)) != sizeof(MMKEY)) {
			mmaperr = MMAPERR_READ;
			goto exit01;
		}
		mmKey.wUsing += iVal;
		if (_llseek(iFile, lpmmEntry->doData, 0) == -1L) {
			mmaperr = MMAPERR_WRITE;
			goto exit01;
		}
		if (_lwrite(iFile, (LPSTR)&mmKey,
			sizeof(MMKEY)) != sizeof(MMKEY)) {
			mmaperr = MMAPERR_WRITE;
			goto exit01;
		}
		break;
	}
	VFreeTable(wFlag);
	if ((mmaperr = MmaperrFileAccess(MAP_FCLOSE, 0)) != MMAPERR_SUCCESS)
		return mmaperr;
	return MMAPERR_SUCCESS;
} /* MmaperrChangeUsing */

//	-	-	-	-	-	-	-	-	-

//
//	MmaperrReadTable
//
//	Read in table(s) of names/descriptions from the midimap file.
//
//	Returns boolean.
//
//	Side-effects:
//
//	1.	None anymore.

static	MMAPERR NEAR PASCAL MmaperrReadTable(
	WORD	APIn)
{
	MMHEADER	mmHeader;
	LPMMTABLE	lpmmTable;
	LPMMTABLEENTRY	lpmmEntry;
	LPHANDLE	lpTable;
	MMAPERR	mmaperr;
	WORD	oPos;
	WORD	wTableSize;
	WORD	mmap;
	WORD	mmapCompleted;

	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READ)) != MMAPERR_SUCCESS)
		return mmaperr;
	if (_llseek(iFile, 0L, 0) == -1L) {
		mmaperr = MMAPERR_READ;
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	if (_lread(iFile, (LPSTR)&mmHeader,
		sizeof(MMHEADER)) != sizeof(MMHEADER)) {
		mmaperr = MMAPERR_READ;
		goto exit00;
	}
	mmapCompleted = 0;
	for (mmap = 1; mmap < 5; mmap <<= 1) {
		if (!(APIn & mmap))
			continue;
		switch (mmap) {
		default:
			continue;
		case MMAP_SETUP:
			lpTable = &hSetupTable;
			oPos = mmHeader.oSetup;
			break;
		case MMAP_PATCH:
			lpTable = &hPatchTable;
			oPos = mmHeader.oPatch;
			break;
		case MMAP_KEY:
			lpTable = &hKeyTable;
			oPos = mmHeader.oKey;
			break;
		}
		if (*lpTable)
			lpmmTable = (LPMMTABLE)GlobalLock(*lpTable);
		else {
			if ((*lpTable = GlobalAlloc(GHND,
				(DWORD)sizeof(MMTABLE))) == NULL) {
				mmaperr = MMAPERR_MEMORY;
exit01:				VFreeTable(mmapCompleted);
				goto exit00;
			}
			lpmmTable = (LPMMTABLE)GlobalLock(*lpTable);
			if (_llseek(iFile, (LONG)oPos, 0) == -1L) {
				mmaperr = MMAPERR_READ;
exit02:				GlobalUnlock(*lpTable);
				GlobalFree(*lpTable);
				*lpTable = NULL;
				goto exit01;
			}
			if (_lread(iFile, (LPSTR)&lpmmTable->mmHeader,
				sizeof(MMTABLEHEADER)) !=
				sizeof(MMTABLEHEADER)) {
				mmaperr = MMAPERR_READ;
				goto exit02;
			}
			wTableSize = lpmmTable->mmHeader.wEntrys *
				sizeof(MMTABLEENTRY);
			if ((lpmmTable->hEntrys = GlobalAlloc(GHND,
				(DWORD)wTableSize)) == NULL) {
				mmaperr = MMAPERR_MEMORY;
				goto exit02;
			}
			lpmmEntry = (LPMMTABLEENTRY)GlobalLock(
				lpmmTable->hEntrys);
			if (_lread(iFile, (LPSTR)lpmmEntry,
				wTableSize) != wTableSize) {
				mmaperr = MMAPERR_READ;
/*exit03:*/			GlobalUnlock(lpmmTable->hEntrys);
				GlobalFree(lpmmTable->hEntrys);
				goto exit02;
			}
			GlobalUnlock(lpmmTable->hEntrys);
		}
		lpmmTable->wCount++;
		GlobalUnlock(*lpTable);
		mmapCompleted |= mmap;
	}
	(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
	return MMAPERR_SUCCESS;
} /* MmaperrReadTable */

//	-	-	-	-	-	-	-	-	-

//
//	VFreeTable
//
//	Free a table (or tables) from memory.
//
//	Side-effects:
//
//	1.	None.

static	VOID NEAR PASCAL VFreeTable(
	WORD	APIn)
{
	LPMMTABLE	lpmmTable;
	LPHANDLE	lpTable;
	WORD	mmap;

	for (mmap = 1; mmap < 5; mmap <<= 1) {
		if (!(APIn & mmap))
			continue;
		switch (mmap) {
		default:
			continue;
		case MMAP_SETUP:
			lpTable = &hSetupTable;
			break;
		case MMAP_PATCH:
			lpTable = &hPatchTable;
			break;
		case MMAP_KEY:
			lpTable = &hKeyTable;
			break;
		}
		if (!*lpTable)
			continue;
		lpmmTable = (LPMMTABLE)GlobalLock(*lpTable);
		if (--lpmmTable->wCount) {
			GlobalUnlock(*lpTable);
			continue;
		}
		GlobalFree(lpmmTable->hEntrys);
		GlobalUnlock(*lpTable);
		GlobalFree(*lpTable);
		*lpTable = NULL;
	}
} /* VFreeTable */

//	-	-	-	-	-	-	-	-	-

//
//	LpGetTableEntry
//
//	Given a name or index, return a table entry.  If lpName is NULL, it
//	assumes you have already called this and simply returns whatever
//	happens to be in the local static mmEntry.
//
//	Side-effects:
//
//	1.	None.
//
//	Remarks:
//
//	1.	This can't return an error if "lpName" is NULL, or if the
//		HIWORD of it is zero.

static	LPMMTABLEENTRY NEAR PASCAL LpGetTableEntry(
	HANDLE	hTable,
	LPSTR	lpName)
{
	static MMTABLEENTRY mmEntry;
	LPMMTABLE	lpmmTable;
	LPMMTABLEENTRY	lpmmEntry;
	WORD	wNum;
	WORD	wUsed;

	if (lpName == NULL)
		return &mmEntry;
	lpmmTable = (LPMMTABLE)GlobalLock(hTable);
	lpmmEntry = (LPMMTABLEENTRY)GlobalLock(lpmmTable->hEntrys);
	wNum = 0;
	if (!HIWORD(lpName)) {
		lpmmEntry += LOWORD ((LONG)lpName) - 1;
		wUsed = 1;
	} else {
		wUsed = lpmmTable->mmHeader.wUsed;
		for (; wNum < wUsed; lpmmEntry++) {
			if (!*lpmmEntry->szName)
				continue;
			if (!lstrcmpi(lpmmEntry->szName, lpName))
				break;
			wNum++;
		}
	}
	if (wNum < wUsed)
		mmEntry = *lpmmEntry;
	GlobalUnlock(lpmmTable->hEntrys);
	GlobalUnlock(hTable);
	if (wNum == wUsed)
		return NULL;
	return (LPMMTABLEENTRY)&mmEntry;
} /* LpGetTableEntry */

//	-	-	-	-	-	-	-	-	-

/*
 * @doc INTERNAL
 *
 * @api MMAPERR | MmaperrWriteTabEntry | Write a table entry to disk.
 * 	 
 * wIdx may be a table entry index (1 ... n) or it may be zero if
 * you want to use lpmmEntry->idxEntry as the index.
 */

//	Side-effects of failure:
//
//	1.	If the "close" fails something bad has happened to the file.
//
//	Remarks:
//
//	1.	This function used to modify the in-memory table first, then
//		go on to tackle the on-disk entry.  It now does this in
//		reverse order in order to avoid a situation where the
//		in-memory table is changed but the disk representation isn't.

static	MMAPERR NEAR PASCAL MmaperrWriteTabEntry(
	WORD	wFlag,
	WORD	wIdx,
	LPMMTABLEENTRY	lpmmEntry)
{
	HANDLE		hTable;
	LPMMTABLE	lpmmTable;
	LPMMTABLEENTRY	lpmmOldEntry;
	MMHEADER	mmHeader;
	LPWORD		lpoTable;
	MMAPERR	mmaperr;
	
	switch (wFlag) {
	case MMAP_SETUP:
		lpoTable = &mmHeader.oSetup;
		hTable = hSetupTable;
		break;
	case MMAP_PATCH:
		lpoTable = &mmHeader.oPatch;
		hTable = hPatchTable;
		break;
	case MMAP_KEY:
		lpoTable = &mmHeader.oKey;
		hTable = hKeyTable;
		break;
	}
	if (!wIdx)
		wIdx = lpmmEntry->idxEntry;
	wIdx--;
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READWRITE)) != MMAPERR_SUCCESS)
		return mmaperr;
	if (_llseek(iFile, 0L, 0) == -1L) {
		mmaperr = MMAPERR_READ;
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
exit01:		return mmaperr;
	}
	if (_lread(iFile, (LPSTR)&mmHeader,
		sizeof(MMHEADER)) != sizeof(MMHEADER)) {
		mmaperr = MMAPERR_READ;
		goto exit00;				// 00, not 01.
	}
	if (_llseek(iFile, (LONG) (*lpoTable + sizeof(MMTABLEHEADER) +
		wIdx * sizeof(MMTABLEENTRY)), 0) == -1L) {
		mmaperr = MMAPERR_WRITE;
		goto exit00;				// 00, not 01.
	}
	if (_lwrite(iFile, (LPSTR)lpmmEntry,
		sizeof(MMTABLEENTRY)) != sizeof(MMTABLEENTRY)) {
		mmaperr = MMAPERR_WRITE;
		goto exit00;				// 00, not 01.
	}
	if ((mmaperr = MmaperrFileAccess(MAP_FCLOSE, 0)) != MMAPERR_SUCCESS)
		goto exit01;
	// if the table is in memory, modify the in-memory table entry
	if (hTable) {
		lpmmTable = (LPMMTABLE)GlobalLock(hTable);
		lpmmOldEntry = (LPMMTABLEENTRY)GlobalLock(lpmmTable->hEntrys);
		lpmmOldEntry += wIdx;
		*lpmmOldEntry = *lpmmEntry;
		GlobalUnlock(lpmmTable->hEntrys);
		GlobalUnlock(hTable);
	}
	return MMAPERR_SUCCESS;
} /* MmaperrWriteTabEntry */

//	-	-	-	-	-	-	-	-	-

//	MmaperrWriteTabHeader
// 
//	Write a table header.
//
//	Side-effects of failure:
//
//	1.	If the "close" fails something bad has happened to the file.

static	MMAPERR NEAR PASCAL MmaperrWriteTabHeader(
	WORD	wFlag,
	LPMMTABLEHEADER	lpmmHeader)
{
	MMHEADER	mmHeader;
	LPWORD	lpoTable;
	MMAPERR	mmaperr;
	
	switch (wFlag) {
	case MMAP_SETUP:
		lpoTable = &mmHeader.oSetup;
		break;
	case MMAP_PATCH:
		lpoTable = &mmHeader.oPatch;
		break;
	case MMAP_KEY:
		lpoTable = &mmHeader.oKey;
		break;
	}
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READWRITE)) != MMAPERR_SUCCESS)
		return mmaperr;
	if (_llseek(iFile, 0L, 0) == -1L) {
		mmaperr = MMAPERR_READ;
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	if (_lread(iFile, (LPSTR)&mmHeader,
		sizeof(MMHEADER)) != sizeof(MMHEADER)) {
		mmaperr = MMAPERR_READ;
		goto exit00;
	}
	if (_llseek(iFile, (LONG)*lpoTable, 0) == -1L) {
		mmaperr = MMAPERR_WRITE;
		goto exit00;
	}
	if (_lwrite(iFile, (LPSTR)lpmmHeader,
		sizeof(MMTABLEHEADER)) != sizeof(MMTABLEHEADER)) {
		mmaperr = MMAPERR_WRITE;
		goto exit00;
	}
	return MmaperrFileAccess(MAP_FCLOSE, 0);
} /* MmaperrWriteTabHeader */

//	MmaperrGarbage
//
//	Increase the garbage-byte count.
//
//	Side-effects:
//
//	1.	None.

static	MMAPERR NEAR PASCAL MmaperrGarbage(
	WORD	wBytes)
{
	MMHEADER mmHeader;
	MMAPERR	mmaperr;
	
	if ((mmaperr = MmaperrFileAccess(MAP_FOPEN,
		OF_READWRITE)) != MMAPERR_SUCCESS)
		return mmaperr;
	if (_llseek(iFile, 0L, 0) == -1L) {
		mmaperr = MMAPERR_READ;
exit00:		(VOID)MmaperrFileAccess(MAP_FCLOSE, 0);
		return mmaperr;
	}
	if (_lread(iFile, (LPSTR)&mmHeader,
		sizeof(MMHEADER)) != sizeof(MMHEADER)) {
		mmaperr = MMAPERR_READ;
		goto exit00;
	}
	mmHeader.dwGarbage += wBytes;
	if (_llseek(iFile, 0L, 0) == -1L) {
		mmaperr = MMAPERR_WRITE;
		goto exit00;
	}
	if (_lwrite(iFile, (LPSTR)&mmHeader,
		sizeof(MMHEADER)) != sizeof(MMHEADER)) {
		mmaperr = MMAPERR_WRITE;
		goto exit00;
	}
	return MmaperrFileAccess(MAP_FCLOSE, 0);
} /* MmaperrGarbage */

//	-	-	-	-	-	-	-	-	-

//
//	MmaperrFileAccess
//
//	Control the global file descriptor.
// 
//	Returns TRUE on success, FALSE on error.
//
//	Remarks:
//
//	1.	Opens/closes file potentially.
//	2.	Modifies "iFile".
//	3.	Modifies "wCount".

static	MMAPERR NEAR PASCAL MmaperrFileAccess(
	int	iFunc,
	int	iMode)
{
        OFSTRUCT of;

        if (!fEditing)
	{
                char    szMapCfg[MMAP_MAXCFGNAME];

		GetSystemDirectory(aszMapperPath, sizeof(aszMapperPath));
                LoadString(hLibInst,IDS_MIDIMAPCFG,szMapCfg,MMAP_MAXCFGNAME);
		lstrcat(aszMapperPath, szMapCfg);
	}

	switch (iFunc) {
	case MAP_FOPEN :
		if (iFile != HFILE_ERROR) {
			wCount++;
			break;
		}
                if ((iFile = OpenFile(aszMapperPath, &of, iMode)) == HFILE_ERROR) {
			if (of.nErrCode == 0x05)
				return MMAPERR_OPEN_READONLY;
			else
				return MMAPERR_OPEN;
                }
		wCount++;
		break;
	case MAP_FCREATE :
                if ((iFile = OpenFile(aszMapperPath, &of,
			iMode | OF_CREATE | OF_READWRITE)) == HFILE_ERROR)
			return MMAPERR_CREATE;
		wCount++;
		break;
	case MAP_FCLOSE :
		if (!--wCount) {
			_lclose(iFile);
			iFile = HFILE_ERROR;
		}
		break;
	}
	return MMAPERR_SUCCESS;
} /* MmaperrFileAccess */

//	-	-	-	-	-	-	-	-	-
