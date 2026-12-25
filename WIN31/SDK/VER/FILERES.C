/***************************************************************************
 *  FILERES.C
 *
 *		File resource extraction routines.
 *
 ***************************************************************************/

#include "verpriv.h"
#include <newexe.h>

#ifndef LIB
#include <lzexpand.h>
#endif

#ifdef LIB
/* Win32S version stamping only supported as DLL */
#undef WIN32S
#endif

#ifdef WIN32S 
#include "w32sys.h"
#endif

/* ----- Symbols ----- */
#define FILE_BLOCK		16384
#define MAX_ALIGN		12

/* ----- Helper function prototypes ----- */
	NOEXPORT BOOL PASCAL VerifyFilename(
#ifdef ROM
		WORD FAR *selExeHdrp,
#endif
		int FAR *lpfh,
		LPSTR lpstrFilename,
		struct new_exe FAR *lpNewExe);

	NOEXPORT BOOL PASCAL GetResourceTableEntry(
#ifdef ROM
		WORD selExeHdr,
#endif
		int fh,
		struct new_exe FAR *lpNewExe,
		LPSTR lpstrResType,
		LPSTR lpstrResID,
		WORD FAR *lpwAlign, 
		struct rsrc_nameinfo FAR *lpNameInfo);

	NOEXPORT BOOL PASCAL ReadData(
		int fh,
		LPSTR lpData,
		DWORD dwOffset,
		DWORD dwLength);

	NOEXPORT LONG PASCAL FileHugeRead(
		int fh,
		void huge *hpData,
		DWORD cBytes);
#ifdef ROM
WORD (FAR PASCAL *lpfnIsROMModule)(LPSTR, BOOL);
DWORD FAR PASCAL GetSelectorBase(WORD sel);
#endif

/* ----- Functions ----- */

/*--------------------------------------------------------------------------*/
/*  GetFileResourceSize
 *		Gets the size and position of a resource in a file
 */

DWORD FAR PASCAL GetFileResourceSize( /* Returns size of resource in bytes */
	LPSTR lpstrFilename,		/* Filename of version stamped file */
	LPSTR lpstrResType,			/* Type:  normally VS_FILE_INFO */
	LPSTR lpstrResID,			/* ID:  normally VS_VERSION_INFO */
	DWORD FAR *lpdwFileOffset)	/* Returns file offset of resource */
{
	struct new_exe NewExe;
	struct rsrc_nameinfo NameInfo;
	WORD wAlign;
	int fh;
#ifdef ROM
	WORD selExeHdr = 0;
#endif
#ifdef WIN32S
   HANDLE hResTbl, hRes;
   LPSTR lpResTbl;
   DWORD cbRes = 0;
#endif

	/* Verify the filename and return the new EXE header */
#ifdef ROM
	if (!VerifyFilename(&selExeHdr,&fh, lpstrFilename, &NewExe))
#else
	if (!VerifyFilename(&fh, lpstrFilename, &NewExe))
#endif
	{
#ifdef WIN32S
#ifdef ROM
      /*
       * !!! The first release of Win32S does not support Win32S modules in
       *     ROM.  If selExeHdr is non-NULL, then lpstrFilename is the name
       *     of a ROM module and is not PE format.
       */
      if (selExeHdr)
          FreeSelector(selExeHdr);
      else
#endif
      {
          /*
           * If VerifyFilename returned FALSE, but fh is valid, we might
           * have a PE format module.  This is because a PE module would
           * be opened successfully, but would fail the NEMAGIC comparison.
           */
          if (fh) 
          {
              if (IsPEFormat(NULL, fh))
              {
                  if (hResTbl = GetPEResourceTable(fh))
                  {
                      if (lpResTbl = GlobalLock(hResTbl))
                      {
                          if (hRes = LoadPEResource(fh, lpResTbl, 
                                  lpstrResID, lpstrResType))
                          {
                              /*
                               * We now have a handle to the resource.
                               * Get its size.
                               */
                              if (cbRes = GlobalSize(hRes))
                              {
                                  /*
                                   * !!! Is this acceptable?  Is the caller
                                   * allowed to do anything with this value
                                   * besides give it to GetFileResource?
                                   * Setting the offset to 0 will force the
                                   * correct path to be taken within 
                                   * GetFileResource.
                                   *
                                   * If this is not acceptable, we need a
                                   * w32sys api to return the offset within
                                   * a PE module of a given resource.
                                   *
                                   * The other code in the sdk\ver project
                                   * that calls this function treats 
                                   * *lpdwFileOffset as a handle not to be 
                                   * interpreted by the caller.
                                   */
                                  *lpdwFileOffset = 0;
                              }
                              GlobalFree(hRes);
                          }
                          GlobalUnlock(hResTbl);
                      }
                      GlobalFree(hResTbl);
                  }
              }
          }
          FileClose(fh);
      }
      return cbRes;

#else /* WIN32S */
#ifdef ROM
		if (selExeHdr)
			FreeSelector(selExeHdr);
		else
#endif
			FileClose(fh);
		return NULL;
#endif /* WIN32S */
	}

	/* Find the resource table entry */
#ifdef ROM
	if (!GetResourceTableEntry(selExeHdr,fh, &NewExe, lpstrResType, lpstrResID,
		&wAlign, &NameInfo))
#else
	if (!GetResourceTableEntry(fh, &NewExe, lpstrResType, lpstrResID,
		&wAlign, &NameInfo))
#endif
	{
#ifdef ROM
		if (selExeHdr)
			FreeSelector(selExeHdr);
		else
#endif
			FileClose(fh);
		return NULL;
	}

	/* Done with file so just close it */
#ifdef ROM
	if (selExeHdr)
		FreeSelector(selExeHdr);
	else
#endif
		FileClose(fh);

	/* Return the offset and the length and close the file */
	*lpdwFileOffset = ((DWORD)NameInfo.rn_offset) << wAlign;
	return ((DWORD)NameInfo.rn_length) << wAlign;
}


/*  GetFileResource
 *		Reads an arbitrary resource from an execuatble file
 */

BOOL FAR PASCAL GetFileResource( /* Reads file resource into buffer */
	LPSTR lpstrFilename,		/* Filename of version stamped file */
	LPSTR lpstrResType,			/* Type:  normally VS_FILE_INFO */
	LPSTR lpstrResID,			/* ID:  normally VS_VERSION_INFO */
	DWORD dwFileOffset,			/* File offset or NULL */
	DWORD dwResLen,				/* Length of resource to read or NULL */
	LPSTR lpData)				/* Pointer to data buffer */
{
	struct new_exe NewExe;
	struct rsrc_nameinfo NameInfo;
	WORD wAlign;
	DWORD dwTemp;
	int fh;
#ifndef LIB
	OFSTRUCT OFStruct;
#endif
#ifdef ROM
	DWORD i,j;
	WORD selExeHdr = 0, selRsrc = 0;
#endif
#ifdef WIN32S
   HANDLE hResTbl, hRes;
   LPSTR lpResTbl, lpRes;
   BOOL bRet = FALSE;
#endif

	/* See if the user gave us a file offset and a length */
	if (!dwFileOffset)
	{
		/* Verify the filename and return the new EXE header */
#ifdef ROM
		if (!VerifyFilename(&selExeHdr,&fh, lpstrFilename, &NewExe))
#else
		if (!VerifyFilename(&fh, lpstrFilename, &NewExe))
#endif
		{
#ifdef WIN32S
#ifdef ROM
          /*
           * !!! The first release of Win32S does not support Win32S modules
           *     in ROM.  If selExeHdr is non-NULL, then lpstrFilename is the
           *     name of a ROM module and is not PE format.
           */
          if (selExeHdr)
              FreeSelector(selExeHdr);
          else
#endif
          {
              /*
               * If VerifyFilename returned FALSE, but fh is valid, we might
               * have a PE format module.  This is because a PE module would
               * be opened successfully, but would fail the NEMAGIC
               * comparison.
               */
              if (fh) 
              {
                  if (IsPEFormat(NULL, fh))
                  {
                      if (hResTbl = GetPEResourceTable(fh))
                      {
                          if (lpResTbl = GlobalLock(hResTbl))
                          {
                              if (hRes = LoadPEResource(fh, lpResTbl,
                                  lpstrResID, lpstrResType))
                              {
                                  if (lpRes = GlobalLock(hRes))
                                  {
                                      /*
                                       * We now have a pointer to the
                                       * resource. Copy as much of it to the
                                       * caller's buffer as requested.
                                       */
                                      if (dwTemp = GlobalSize(hRes))
                                      {
                                          if (dwResLen > dwTemp)
                                              dwResLen = dwTemp;
                         
                                          for (; dwResLen; --dwResLen) 
                                              *lpData++ = *lpRes++;
                                      
                                          bRet = TRUE;
                                      }
                                      GlobalUnlock(hRes);
                                  }
                                  GlobalFree(hRes);
                              }
                              GlobalUnlock(hResTbl);
                          }
                          GlobalFree(hResTbl);
                      }
                  }
              }
              FileClose(fh);
          }
          return bRet;

#else /* WIN32S */
#ifdef ROM
			if (selExeHdr)
				FreeSelector(selExeHdr);
			else
#endif
				FileClose(fh);
			return FALSE;
#endif /* WIN32S */
		}

		/* Find the resource table entry */
#ifdef ROM
		if (!GetResourceTableEntry(selExeHdr,fh, &NewExe, lpstrResType, lpstrResID,
#else
		if (!GetResourceTableEntry(fh, &NewExe, lpstrResType, lpstrResID,
#endif
			&wAlign, &NameInfo))
		{
#ifdef ROM
			if (selExeHdr)
				FreeSelector(selExeHdr);
			else
#endif
				FileClose(fh);
			return FALSE;
		}

		/* Get the resource offset */
		dwFileOffset = ((DWORD)NameInfo.rn_offset) << wAlign;
		dwTemp = ((DWORD)NameInfo.rn_length) << wAlign;

		/* If the user wanted less than the whole resource... */
		if (dwResLen > dwTemp)
		    dwResLen = dwTemp;
	}

	/* Otherwise, just open the file and prepare to seek to the resource */
	else
	{
		/* Open the file */
#ifndef LIB
#ifdef ROM
		i=0;j=0;
#ifdef VERINFO_TEST
		// verinfo always gives us a fullpathname
		// this is a crude way to position ourselves to
		// the actual filename.
		// verinfo needs to be fixed, and ideally this hack should
		// be removed 
		while (lpstrFilename[i]) 
			if (lpstrFilename[i++] == '\\' )
				j=i;
#endif
		if ( !(selExeHdr = IsROMModule(lpstrFilename+j,TRUE))) 
#endif
		if ((fh = LZOpenFile(lpstrFilename, &OFStruct,
			OF_READ | OF_SHARE_DENY_NONE))<0 &&
			(fh=LZOpenFile(lpstrFilename, &OFStruct, OF_READ))<0)
#else
		if ((fh = FileOpen(lpstrFilename, O_RDONLY | O_DENYNONE)) < 0)
#endif
			return FALSE;
	}

#ifdef ROM
	if (selExeHdr) {
	  if (! (selRsrc=AllocSelector(selExeHdr)) ) {
		FreeSelector(selExeHdr);
		return (FALSE);
	  }
	  SetSelectorBase(selRsrc, GetSelectorBase(selExeHdr)+dwFileOffset);
	  SetSelectorLimit(selRsrc, dwResLen);
	  // Code assumes version_info is too small to be compressed
	  // FIX ???
	  for (i=0; i < dwResLen; i++,lpData++)
		*(LPSTR)lpData = *(LPSTR)MAKELP(selRsrc,(WORD)i);
	  FreeSelector(selExeHdr);
	  FreeSelector(selRsrc);
	  return TRUE;
	}
#endif
	/* Read the resource */
	if (!ReadData(fh, lpData, dwFileOffset, dwResLen))
	{
		FileClose(fh);
		return FALSE;
	}

	/* Done with file so just close it */
	FileClose(fh);

	return TRUE;
}


/* ----- Helper functions ----- */


/*  VerifyFilename
 *		Opens the given file and checks it for validity.  The Old and New
 *		EXE headers are checked if the file is successfully opened.
 *		The entire New EXE structure is read.  Leaves the file pointer at
 *		the start of the New EXE header
 */
#ifdef ROM
NOEXPORT BOOL PASCAL VerifyFilename(
	WORD FAR *selExehdrp,
	int FAR *lpfh,
	LPSTR lpstrFilename,
	struct new_exe FAR *lpNewExe)
#else
NOEXPORT BOOL PASCAL VerifyFilename(
	int FAR *lpfh,
	LPSTR lpstrFilename,
	struct new_exe FAR *lpNewExe)
#endif
{
#ifdef ROM
	int j=0,i=0;
	LPSTR lpNEH;
#endif
	struct exe_hdr OldExe;
#ifndef LIB
	OFSTRUCT OFStruct;
#endif

	/* Open the file differently in a DLL and in a LIB*/
#ifndef LIB
#ifdef ROM
#ifdef VERINFO_TEST
	// verinfo always gives us a fullpathname
	// this is a crude way to position ourselves to
	// the actual filename.
	// verinfo needs to be fixed, and ideally this hack should
	// be removed 
	while (lpstrFilename[i]) 
		if (lpstrFilename[i++] == '\\' )
			j=i;
#endif
#ifdef WIN32S
// !!! For the first release of Win32S, execution from ROM is not supported.
//     It is assumed that IsROMModule will always return NULL for a PE module.
#endif
	if ( (*selExehdrp = IsROMModule(lpstrFilename+j, TRUE)) ) {
		if ( *(LPWORD)MAKELP(*selExehdrp,0) != NEMAGIC)
			return FALSE;
		else {
			for (i=0,lpNEH=(LPSTR)lpNewExe; i < sizeof(struct new_exe); i++,lpNEH++)
				*(LPSTR)(lpNEH)=*(LPSTR)MAKELP(*selExehdrp,i);
			return TRUE;
		}
	}
	else
#endif
	if ((*lpfh=LZOpenFile(lpstrFilename, &OFStruct,
	      OF_READ | OF_SHARE_DENY_NONE)) < 0)
	    *lpfh = LZOpenFile(lpstrFilename, &OFStruct, OF_READ);
#else
	*lpfh = FileOpen(lpstrFilename, O_RDONLY | O_DENYNONE);
#endif

	/* If we couldn't find the file, get out */
	if (*lpfh < 0)
		return FALSE;

	/* Verify the old EXE header */
	if (FileRead(*lpfh, (void FAR *)&OldExe, sizeof (OldExe)) !=
		sizeof (OldExe) || OldExe.e_magic != EMAGIC)
		return FALSE;

	/* Read and verify the new EXE header */
	if (FileSeek(*lpfh, OldExe.e_lfanew, SEEK_START) != OldExe.e_lfanew
		|| FileRead(*lpfh, (void FAR *)lpNewExe,
		sizeof (struct new_exe)) !=	(SHORT)sizeof (struct new_exe) ||
		lpNewExe->ne_magic != NEMAGIC)
		return FALSE;

	/* Seek back to the start of the New EXE header */
	FileSeek(*lpfh, OldExe.e_lfanew, SEEK_START);

	/* Everything seems OK */
	return TRUE;
}


/*  GetResourceTableEntry
 *		Reads and returns the resource table entry for the desired resource
 *		if it is present.  This allows the DLL to return the offset and
 *		length of the resource.
 */

NOEXPORT BOOL PASCAL GetResourceTableEntry(
#ifdef ROM
	WORD selExeHdr,
#endif
	int fh,
	struct new_exe FAR *lpNewExe,
	LPSTR lpstrResType,
	LPSTR lpstrResID,
	WORD FAR *lpwAlign, 
	struct rsrc_nameinfo FAR *lpNameInfo)
{
	struct rsrc_typeinfo TypeInfo;
	unsigned short i,j;

#ifdef ROM
	LPSTR lpNEH;
	struct rsrc_typeinfo FAR *tp;
	if (selExeHdr) {
		*lpwAlign = *(WORD FAR *)MAKELP(selExeHdr,lpNewExe->ne_rsrctab);
		if (*lpwAlign > MAX_ALIGN) 
			return FALSE;
		i=lpNewExe->ne_rsrctab + sizeof(WORD);
		tp = MAKELP(selExeHdr,i);
		for(;;) {
			if (!tp->rt_id)
				return FALSE;
			if((tp->rt_id & ~RSORDID)==LOWORD((DWORD)lpstrResType))
				break;
 			i += (sizeof(struct rsrc_typeinfo) +
 			      tp->rt_nres * sizeof(struct rsrc_nameinfo));
 		 	tp = MAKELP(selExeHdr,i);
		}
		i += sizeof(struct rsrc_typeinfo);
 		lpNEH = MAKELP(selExeHdr,i);
 		for (i=0; i < tp->rt_nres; i++) {
 		    if((((struct rsrc_nameinfo far *)lpNEH)->rn_id & ~RSORDID) 
 				!= LOWORD((DWORD)lpstrResID))
 			continue;
 		    for(j=0; j < sizeof(struct rsrc_nameinfo); 
 				j++,lpNEH++)
 				((LPSTR)lpNameInfo)[j] = *(LPSTR)lpNEH;
 		    return TRUE;
		}

		return FALSE;
	} 
#endif
	/* Seek to the resource table and read the resource alignment */
	FileSeek(fh, lpNewExe->ne_rsrctab, SEEK_CURRENT);
	if (FileRead(fh, (BYTE FAR *)lpwAlign, sizeof (WORD)) != sizeof (WORD) ||
		*lpwAlign > MAX_ALIGN)
		return FALSE;

	/* Loop through types until we find the type we want */
	for (;;)
	{
		/* Read the first WORD.  If zero, we're at end of table */
		if (FileRead(fh, (BYTE FAR *)&TypeInfo, sizeof (WORD)) !=
			sizeof (WORD) || TypeInfo.rt_id == 0)
			return FALSE;

		/* Read the remainder of the type record */
		if (FileRead(fh, ((BYTE FAR *)&TypeInfo) + sizeof (WORD),
			sizeof (TypeInfo) - sizeof (WORD)) !=
			sizeof (TypeInfo) - sizeof (WORD))
			return FALSE;

		/* Is this the correct type? Note that we ignore named resources */
		if ((TypeInfo.rt_id & ~RSORDID) == LOWORD((DWORD)lpstrResType))
			break;

		/* Not this type, skip over all the resource entries */
		FileSeek(fh, TypeInfo.rt_nres * sizeof (struct rsrc_nameinfo),
			SEEK_CURRENT);
	}
	/* If we get here, we have found the correct type.  Now find the correct
	 *	resource entry.
	 */
	for (i = 0 ; i < TypeInfo.rt_nres ; ++i)
	{
		/* Read the next nameinfo structure */
		if (FileRead(fh, (BYTE FAR *)lpNameInfo,
			sizeof (struct rsrc_nameinfo)) !=
			sizeof (struct rsrc_nameinfo))
			return FALSE;

		/* Is this the correct item? */
		if ((lpNameInfo->rn_id & ~RSORDID) == LOWORD((DWORD)lpstrResID))
			return TRUE;
	}

	return FALSE;
}


/*  ReadData
 *		Read the resource from the file.
 */

NOEXPORT BOOL PASCAL ReadData(
	int fh,
	LPSTR lpData,
	DWORD dwOffset,
	DWORD dwLength)
{
	/* Seek to the start of the resource */
	if (FileSeek(fh, dwOffset, SEEK_START) != (LONG)dwOffset)
		return FALSE;

	/* Read the data in */
	if ((DWORD)FileHugeRead(fh, (void _huge *)lpData, dwLength) != dwLength)
		return FALSE;

	return TRUE;
}


/*  FileHugeRead
 *		Reads a block that may or may not be longer than 64K in length.
 *		The buffer must be pointed to by a far pointer.
 *		Returns the number of characters read or -1 on error.
 */

NOEXPORT LONG PASCAL FileHugeRead(
	int fh,
	void huge *hpData,
	DWORD cBytes)
{
	SHORT cActual;
	DWORD cRead;

	/* Read blocks until only a partial block is left */
	for (cRead = cBytes ; cRead > (SHORT)FILE_BLOCK ;
		cRead -= FILE_BLOCK , ((char _huge *)hpData) += FILE_BLOCK)
	{
		/* Assembly routine that reads into a far buffer */
		cActual = FileRead(fh, hpData, FILE_BLOCK);

		/* If an error occurred, count how many were read */
		if (cActual < FILE_BLOCK)
		{
			if (cActual >= 0)
				cRead -= cActual;
			else
				return -1L;
			break;
		}
	}
	
	/* Read the last block */
	if (cRead < (SHORT)FILE_BLOCK)
	{
		cActual = FileRead(fh, hpData, (WORD)cRead);
		if (cActual >= 0)
			cRead -= cActual;
		else
			return -1L;
	}

	return cBytes - cRead;
}
