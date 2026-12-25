/*                                                                          */
/*  PMEXTRACT.C -                                                           */
/*                                                                          */
/*      Icon Extraction Routines                                            */
/*                                                                          */
/****************************************************************************/


#include <windows.h>
#include "newexe.h"
#include "newres.h"
#undef PUBLIC
#include "shell.h"

#ifdef WIN32S
#include "w32sys.h"
#endif

typedef struct new_exe          NEWEXEHDR;
typedef NEWEXEHDR               *PNEWEXEHDR;

typedef struct rsrc_nameinfo    RESNAMEINFO;
typedef RESNAMEINFO FAR         *LPRESNAMEINFO;

typedef struct rsrc_typeinfo    RESTYPEINFO;
typedef RESTYPEINFO FAR         *LPRESTYPEINFO;

#define SEEK_FROMZERO           0
#define SEEK_FROMCURRENT        1
#define SEEK_FROMEND            2
#define NSMOVE                  0x0010
#define VER                     0x0300

#define MAGIC_ICON30            0
#define MAGIC_MARKZIBO          ((WORD)'M'+((WORD)'Z'<<8))

// secret USER exports that we know about... shhhh.
// REVIEW HACK These are really slimy hacks and will have to be replaced by 
// a well formed API.
WORD    FAR PASCAL GetIconId(HANDLE, LPSTR);
HICON   FAR PASCAL LoadIconHandler(HICON, BOOL);
DWORD   FAR PASCAL DirectResAlloc(HANDLE, WORD, WORD);
HANDLE  FAR PASCAL CreateCursorIconIndirect(HANDLE hInstance,
					     LPSTR  lpHeader,
					     LPSTR  lpANDplane,
					     LPSTR  lpXORplane);

#ifdef ROM
HANDLE FAR PASCAL IsROMModule(LPSTR lpName, BOOL fSelector);
DWORD FAR PASCAL GetSelectorBase(WORD sel);
DWORD FAR PASCAL LZDecode(WORD SelDst, WORD SelSrc, LPSTR lpbuf);
#endif

#ifdef DEBUG
void FAR cdecl DebugF(LPSTR lpFmt,...)

{
  char sz[256];

  wvsprintf(sz, lpFmt, (LPSTR)(&lpFmt+1));
  OutputDebugString(sz);
}
#endif

#ifdef DEBUG
#define DBG(x) DebugF x
#else
#define DBG(x)
#endif

#if 0
// Debug out on every _lread - slows things down a tad...
int near pascal Mylread
    (
    int fh,
    LPSTR lpstr,
    int cb
    )
    {
    DebugF("shell: reading %d bytes at %ld \n\r", cb, _llseek(fh,0,1));
    return _lread(fh, lpstr, cb);
    }
#else
#define Mylread(a, b, c) _lread(a, b, c)
#endif


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  FindResWithIndex() -                                                    */
/*                                                                          */
/*--------------------------------------------------------------------------*/

/* This returns a pointer to the rsrc_nameinfo of the resource with the
 * given index and type, if it is found, otherwise it returns NULL.
 */

LPSTR NEAR PASCAL FindResWithIndex(LPSTR lpResTable, int iResIndex, LPSTR lpResType)

{
  LPRESTYPEINFO lpResTypeInfo;

  lpResTypeInfo = (LPRESTYPEINFO)(lpResTable + sizeof(int));

  while (lpResTypeInfo->rt_id)
    {
      if ((lpResTypeInfo->rt_id & RSORDID) && (MAKEINTRESOURCE(lpResTypeInfo->rt_id & ~RSORDID) == lpResType))
	{
	  if (lpResTypeInfo->rt_nres > (unsigned short) iResIndex)
	      return((LPSTR)(lpResTypeInfo+1) + iResIndex * sizeof(RESNAMEINFO));
	  else
	      return(0L);
	}

      lpResTypeInfo = (LPRESTYPEINFO)((LPSTR)(lpResTypeInfo+1) + lpResTypeInfo->rt_nres * sizeof(RESNAMEINFO));
    }
  return(0L);
}

WORD NEAR PASCAL GetResourceCount(LPSTR lpResTable, LPSTR lpResType)

{
  LPRESTYPEINFO lpResTypeInfo;

  lpResTypeInfo = (LPRESTYPEINFO)(lpResTable + sizeof(int));

  while (lpResTypeInfo->rt_id)
    {
      if ((lpResTypeInfo->rt_id & RSORDID) && (MAKEINTRESOURCE(lpResTypeInfo->rt_id & ~RSORDID) == lpResType))
	{
	  return lpResTypeInfo->rt_nres;
	}

      lpResTypeInfo = (LPRESTYPEINFO)((LPSTR)(lpResTypeInfo+1) + lpResTypeInfo->rt_nres * sizeof(RESNAMEINFO));
    }
  return(0);
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  GetResIndex() -                                                         */
/*                                                                          */
/*--------------------------------------------------------------------------*/

/* This returns the index (1-relative) of the given resource-id
 * in the resource table, if it is found, otherwise it returns NULL.
 */

int NEAR PASCAL GetResIndex(LPSTR lpResTable, int iResId, LPSTR lpResType)

{
  register int  i;
  LPRESTYPEINFO lpResTypeInfo;
  LPRESNAMEINFO lpResNameInfo;

  lpResTypeInfo = (LPRESTYPEINFO)(lpResTable + sizeof(int));

  while (lpResTypeInfo->rt_id)
    {
      if ((lpResTypeInfo->rt_id & RSORDID) && (MAKEINTRESOURCE(lpResTypeInfo->rt_id & ~RSORDID) == lpResType))
	{
	  lpResNameInfo = (LPRESNAMEINFO)(lpResTypeInfo+1);
	  for (i=0; i < (int) lpResTypeInfo->rt_nres; i++, lpResNameInfo++)
	    {
	      if ((lpResNameInfo->rn_id & RSORDID) && ((lpResNameInfo->rn_id & ~RSORDID) == (unsigned short) iResId))
		  return(i+1);
	    }
	  return(NULL);
	}
      lpResTypeInfo = (LPRESTYPEINFO)((LPSTR)(lpResTypeInfo+1) + lpResTypeInfo->rt_nres * sizeof(RESNAMEINFO));
    }
  return(NULL);
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  SimpleLoadResource() -                                                  */
/*                                                                          */
/*--------------------------------------------------------------------------*/
#ifndef ROM
HANDLE NEAR PASCAL SimpleLoadResource(int fh, LPSTR lpResTable, int iResIndex, LPSTR lpResType)
#else
HANDLE NEAR PASCAL SimpleLoadResource(WORD selExehdr,int fh, LPSTR lpResTable, int iResIndex, LPSTR lpResType)
#endif
{
  register int      iShiftCount;
  register HICON    hIcon;
  LPSTR             lpIcon;
  DWORD             dwSize;
  DWORD             dwOffset;
  LPRESNAMEINFO     lpResPtr;
#ifdef ROM
  WORD              selRsrc;
  LPSTR             lpRsrcPtr;
  DWORD i;
#endif
  /* The first 2 bytes in ResTable indicate the amount other values should be
   * shifted left.
   */
  iShiftCount = *((int FAR *)lpResTable);

  lpResPtr = (LPRESNAMEINFO)FindResWithIndex(lpResTable, iResIndex, lpResType);

  if (!lpResPtr)
      return(NULL);

  /* Left shift the offset to form a LONG. */
  dwOffset = MAKELONG(lpResPtr->rn_offset << iShiftCount, (lpResPtr->rn_offset) >> (16 - iShiftCount));
  dwSize = lpResPtr->rn_length << iShiftCount;

#ifdef ROM
  if (selExehdr) {
	  if (! (selRsrc=AllocSelector(selExehdr)) )
		return (NULL);
	  SetSelectorBase(selRsrc, GetSelectorBase(selExehdr)+dwOffset);
	  SetSelectorLimit(selRsrc, dwSize); 
  } else
#endif
	  if (_llseek(fh, dwOffset, SEEK_FROMZERO) == -1L)
	      return(NULL);

  if (!(hIcon = GlobalAlloc(GMEM_ZEROINIT | GMEM_MOVEABLE, dwSize)))
      return(NULL);

  if (!(lpIcon = GlobalLock(hIcon)))
      goto SLRErr1;
#ifdef ROM
  if (selExehdr) {
    if (lpResPtr->rn_flags & 0x200) { /* decode COMPR rsrc */
	    (void)LZDecode(SELECTOROF(lpIcon),selRsrc,(LPSTR)0);
    } else  {
	  lpRsrcPtr = lpIcon; 
	  for (i=0; i < dwSize; i++,lpRsrcPtr++) {
		*(LPSTR)(lpRsrcPtr) = *(LPSTR)MAKELP(selRsrc,i);
	  }
    }
  FreeSelector(selRsrc);
  } else
#endif
  if (Mylread(fh, (LPSTR)lpIcon, (int)dwSize) < (WORD)dwSize)
      goto SLRErr2;
  GlobalUnlock(hIcon);
  return(hIcon);

SLRErr2:
  GlobalUnlock(hIcon);
SLRErr1:
  GlobalFree(hIcon);
  return(NULL);
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  ExtractIcon() -                                                         */
/*                                                                          */
/*--------------------------------------------------------------------------*/
/* If nIconIndex != -1
 *  Returns:
 *      The handle of the icon, if successful.
 *      0, if the file does not exist or an icon with the "nIconIndex"
 *         does not exist.
 *      1, if the given file is not an EXE or ICO file.
 * If nIconIndex == -1
 *  Returns:
 *      The number of icons in the file if successful.
 *      0, if the file has no icons or isn't an icon file.
 */

HICON WINAPI ExtractIcon(HANDLE hInst, LPCSTR lpszExeFileName, WORD nIconIndex)
{
  HANDLE hIconList;
  HICON FAR *rgIcons;
  HICON hIcon;

  // Get the list of icons.
  hIconList = InternalExtractIcon(hInst, lpszExeFileName, nIconIndex, 1);
  if (!hIconList)
    {
      DBG(("shell.ei: Failed to get list of icons.\n\r"));
      return NULL;
    }
  // Get the one icon in the list.
  rgIcons = (HICON FAR *) GlobalLock(hIconList);
  hIcon = rgIcons[0];

  // Delete the list.
  GlobalUnlock(hIconList);
  GlobalFree(hIconList);

  return hIcon; 
}


HANDLE WINAPI InternalExtractIcon
    // This returns a list of icons.
  (
    HANDLE hInst,           // Instance handle.
    LPCSTR lpszExeFileName,  // File to read from.
    WORD nIconIndex,        // Index to first icon. 
    WORD nIcons             // The number of icons to read.
  )
{
#ifdef ROM
  WORD selExehdr = 0;
  LPWORD lpwexe;
#endif
  register int	    fh = -1;
  WORD              wMagic;
  BOOL              bNewResFormat;
  HANDLE            hIconDir;         /* Icon directory */
  OFSTRUCT          rOF;
  register HICON    hIcon = NULL;
  int               nIconId;
  HANDLE            hIconList = NULL;      // Handle of list of icons.
  HICON FAR         *rgIcons;       // Pointer to list of icons.
#ifdef WIN32S
  BOOL bPEFormat = FALSE; /* TRUE if lpszExeFileName is PE */
  struct rsrc_nameinfo FAR *lpNameInfo;
#endif


#ifdef ROM
#ifdef WIN32S
/*
 * !!! First release of Win32S does not support PE modules in ROM. 
 *     Therefore, if IsROMModule returns non-NULL, this cannot be a PE
 *     module and no further PE checking is necessary.
 */
#endif
  if ((selExehdr = IsROMModule(lpszExeFileName, TRUE))) {
      lpwexe = MAKELP(selExehdr,0);
      if (*lpwexe == NEMAGIC) {
	  wMagic = MAGIC_MARKZIBO;
	  /* Return 1 if the file is not an EXE or ICO file. */
	  if (nIconIndex == 0xFFFF)
	      hIcon = 0;
	  else
	      hIcon = 1;
	  goto open_ok;
      }
  }
#endif


  fh = OpenSharedFile((LPSTR)lpszExeFileName, &rOF, OF_READ);
  if (fh == -1)
      return NULL;

  // Caller doesn't want any icons...
  if (nIcons == 0)
      return NULL;

  /* Read the first two bytes in the file. */
  if (Mylread(fh, (LPSTR)&wMagic, sizeof(WORD)) != sizeof(WORD))
      goto EIExit;

#ifdef ROM
open_ok:
#endif

  // Create a list for the icons.
  hIconList = GlobalAlloc(GMEM_ZEROINIT, (DWORD)nIcons*sizeof(HICON)); 
  if (!hIconList)       
    {
      DBG(("shell.iei: Alloc failed.\n\r"));
      goto Exit;           
    }
  rgIcons = (HICON FAR *) GlobalLock(hIconList);

  // Some defaults...
  if (nIconIndex == 0xFFFF)
      rgIcons[0] = 0;
  else
      rgIcons[0] = 1;


  switch (wMagic)
    {
      case MAGIC_ICON30:
	{
	/* ROMWin doesn't support this at this point ??? */
	  int           i;
	  LPSTR         lpIcon;
	  NEWHEADER     NewHeader;
	  LPNEWHEADER   lpHeader;
	  LPRESDIR      lpResDir;
	  RESDIRDISK    ResDirDisk;
	  #define MAXICONS      10
	  DWORD Offsets[MAXICONS];

          rgIcons[0] = 0;

	  /* Read the header and check if it is a valid ICO file. */
	  if (Mylread(fh, ((LPSTR)&NewHeader)+2, sizeof(NEWHEADER)-2) != sizeof(NEWHEADER)-2)
	      goto EICleanup1;

	  NewHeader.Reserved = MAGIC_ICON30;

	  /* Check if the file is in correct format */
	  if (NewHeader.ResType != 1)
	      goto EICleanup1;

	  /* Only one icon per .ICO file. */
	  if (nIconIndex)
	    {
	      if (nIconIndex == 0xFFFF)
		  rgIcons[0] = 1;
	      else
		  rgIcons[0] = NULL;
	      break;
	    }
                 
	  /* Allocate enough space to create a Global Directory Resource. */
	  hIconDir = GlobalAlloc(GHND, (LONG)(sizeof(NEWHEADER)+NewHeader.ResCount*sizeof(RESDIR)));
	  if (hIconDir == NULL)
	      goto EICleanup1;

	  if ((lpHeader = (LPNEWHEADER)GlobalLock(hIconDir)) == NULL)
	      goto EICleanup2;

	  NewHeader.ResCount = min(NewHeader.ResCount, MAXICONS);

	  // fill in this structure for user

	  *lpHeader = NewHeader;

	  // read in the stuff from disk, transfer it to a memory structure
	  // that user can deal with

	  lpResDir = (LPRESDIR)(lpHeader + 1);
	  for (i = 0; i < (int) NewHeader.ResCount; i++) {

		if (Mylread(fh, (LPSTR)&ResDirDisk, sizeof(RESDIRDISK)) < sizeof(RESDIR))
			goto EICleanup3;

		Offsets[i] = ResDirDisk.Offset;

		*lpResDir = *((LPRESDIR)&ResDirDisk);
		lpResDir->idIcon = i+1;         // fill in the id

		lpResDir++;
	  }

	  /* Now that we have the Complete resource directory, let us find out the
	   * suitable form of icon (that matches the current display driver).
	   */

	  // GetIconId() returns the icon id of the icon is most
	  // most appropriate for the current display.

	  nIconIndex = GetIconId(hIconDir, (LPSTR)RT_ICON) - 1;

	  lpResDir = (LPRESDIR)(lpHeader+1) + nIconIndex;

	  /* Allocate memory for the Resource to be loaded. */
	  if ((hIcon = (WORD)DirectResAlloc(hInst, NSMOVE, (WORD)lpResDir->BytesInRes)) == NULL)
	      goto EICleanup3;
	  if ((lpIcon = GlobalLock(hIcon)) == NULL)
	      goto EICleanup4;

	  /* Seek to the correct place and read in the resource */
	  if (_llseek(fh, Offsets[nIconIndex], SEEK_FROMZERO) == -1L)
	      goto EICleanup5;
	  if (Mylread(fh, (LPSTR)lpIcon, (int)lpResDir->BytesInRes) < (WORD)lpResDir->BytesInRes)
	      goto EICleanup5;
	  GlobalUnlock(hIcon);

	  /* Stretch and shrink the icon depending upon the resolution of display */
	  hIcon = LoadIconHandler(hIcon, TRUE);
	  goto EICleanup3;

EICleanup5:
	  GlobalUnlock(hIcon);
EICleanup4:
	  GlobalFree(hIcon);
	  hIcon = (HICON)1;
EICleanup3:
	  GlobalUnlock(hIconDir);
EICleanup2:
	  GlobalFree(hIconDir);
	  rgIcons[0] = hIcon;
EICleanup1:
	  break;
	}

      case MAGIC_MARKZIBO:
	{
	  int           iTableSize;
	  LPSTR         lpResTable;
	  DWORD         lOffset;
	  HANDLE        hResTable;
	  NEWEXEHDR     NEHeader;
	  WORD          i;
	  WORD          wResIndex;      

#ifdef ROM
	  WORD j;
	  LPSTR lpneh;

#ifdef WIN32S
/*
 * !!! First release of Win32S does not support PE modules in ROM. 
 *     Therefore, if IsROMModule returns non-NULL, this cannot be a PE
 *     module and no further PE checking is necessary.
 */
#endif

	  if (selExehdr) { /* ROM Module, all right */
		lpneh = (LPSTR)&NEHeader;
		for (i=0; i < sizeof(NEWEXEHDR); i++)
			lpneh[i]= *(LPSTR)MAKELP(selExehdr,i);
		goto exe_done;
	  }
	  /* fall thru below if not in ROM */
#endif
	  /* Make sure that the file is in the NEW EXE format. */
	  if (_llseek(fh, (LONG)0x3C, SEEK_FROMZERO) == -1L)
	      goto EIExit;
	  if (Mylread(fh, (LPSTR)&lOffset, sizeof(LONG)) != sizeof(LONG))
	      goto EIExit;
	  if (lOffset == 0L)
	      goto EIExit;

	  /* Read in the EXE header. */
	  if (_llseek(fh, lOffset, SEEK_FROMZERO) == -1L)
	      goto EIExit;
	  if (Mylread(fh, (LPSTR)&NEHeader, sizeof(NEWEXEHDR)) != sizeof(NEWEXEHDR))
	      goto EIExit;

#ifdef ROM
exe_done:
#endif
	  /* Is it a NEW EXE? */
	  if (NE_MAGIC(NEHeader) != NEMAGIC)
#ifdef WIN32S
       {
#ifdef ROM
	 if (selExehdr)
	   {
	     /*
	      * Win32S (PE) modules in ROM not supported, so no further
	      * checking necessary.
	      */
	     goto EIExit;
	   }
#endif
	 /* Is it a PORTABLE EXE? */
	 if (!IsPEFormat((LPSTR)NULL, fh))
	     goto EIExit;

	 bPEFormat = TRUE;
       }
#else
	      goto EIExit;
#endif

#ifdef WIN32S
     /*
      * If the module is PE format, load the resource table via the
      * w32sys api GetPEResourceTable.
      */
     if (bPEFormat) 
       {
	 hResTable = GetPEResourceTable(fh);
	 if (hResTable == NULL)
	     goto EIExit;

	 /* 
	  * Lock down the resource table. The table itself has 
	  * already been loaded.  We lock it here in order to fall 
	  * into the NE resource code path.  To load the icon, we will 
	  * require another special case.
	  */
	 lpResTable = GlobalLock(hResTable);
	 if (!lpResTable)
	   {
	     /* We are required to free memory on behalf of w32sys. */
	     GlobalFree(hResTable);
	     goto EIExit;   
	   }

	 rgIcons[0] = NULL;

	 /* Resource format always "new" for PE module. */
	 bNewResFormat = TRUE;
 
	 goto PEResTbl_done;
       }
#endif

	  if ((NE_EXETYPE(NEHeader) != NE_WINDOWS) &&
	      (NE_EXETYPE(NEHeader) != NE_DEV386) &&
	      (NE_EXETYPE(NEHeader) != NE_UNKNOWN))  /* Some Win2.X apps have NE_UNKNOWN in this field */
	      goto EIExit;

	  rgIcons[0] = NULL;

	  /* Are there any resources? */
	  if (NE_RSRCTAB(NEHeader) == NE_RESTAB(NEHeader))
	      goto EIExit;

	  /* Remember whether or not this is a Win3.0 EXE. */
	  bNewResFormat = (NEHeader.ne_expver >= VER);

	  /* Allocate space for the resource table. */
	  iTableSize = NE_RESTAB(NEHeader) - NE_RSRCTAB(NEHeader);
	  hResTable = GlobalAlloc(GMEM_ZEROINIT, (DWORD)iTableSize);
	  if (!hResTable)
	      goto EIExit;

	  /* Lock down the resource table. */
	  lpResTable = GlobalLock(hResTable);
	  if (!lpResTable)
	    {
	      GlobalFree(hResTable);
	      goto EIExit;   

	    }

#ifdef ROM
	  /* Copy the resource table into memory. */
	  if (selExehdr) {
		lpneh = lpResTable;
		j = NE_RSRCTAB(NEHeader) + iTableSize;
		for (i=NE_RSRCTAB(NEHeader); i < j; i++,lpneh++)
			*(LPSTR)(lpneh) = *(LPSTR)MAKELP(selExehdr,i);
		goto rsrc_done;
	  }
	  /* fall thru if not in ROM */
#endif
	  /* Copy the resource table into memory. */
	  if (_llseek(fh, (LONG)(lOffset + NE_RSRCTAB(NEHeader)), SEEK_FROMZERO) == -1)
	      goto EIErrExit;
	  if (Mylread(fh, (LPSTR)lpResTable, iTableSize) != (WORD)iTableSize)
	      goto EIErrExit;
#ifdef ROM
rsrc_done:
#endif

#ifdef WIN32S
/*
 * if (bPEFormat)
 *   {
 *     hResTable = global memory handle to resource table
 *     lpResTable --> PE resource table (TypeId, NameId, and count 
 *             same as NE)
 *     rgIcons[0] = NULL
 *     bNewResFormat = TRUE
 *   }
 */
PEResTbl_done:
#endif

	  if (nIconIndex == 0xFFFF)
	    {
	      WORD wType;

	      /* all we want is the count of icons.
	       */
	      if (bNewResFormat)
		  wType = (WORD) RT_GROUP_ICON;
	      else     
		  wType = (WORD) RT_ICON;

	      rgIcons[0] = GetResourceCount(lpResTable, (LPSTR) MAKEINTRESOURCE(wType));
	      goto EIExit;
	    }

	  /* Is this a Win3.0 EXE? */
	  if (bNewResFormat)
	    {
	      // At least version 3.0 format...
	      // Load the icons...
	      for (i=0;i<nIcons;i++)
		{
		  /* First, load the Icon directory. */
#ifdef WIN32S
		  /* 
		   * If PE format, call the w32sys api to load the resource.
		   */
		  if (bPEFormat)
		    {
		      /* 
		       * First convert the index to a resource id.
		       */
		      lpNameInfo =
			       (struct rsrc_nameinfo FAR *)FindResWithIndex(
				   lpResTable, 
				   nIconIndex+i, 
				   (LPSTR)RT_GROUP_ICON);

		      if (lpNameInfo == NULL) 
			  goto EIErrExit;

		      hIconDir = LoadPEResource(fh, lpResTable, 
			      (LPSTR)(DWORD)(lpNameInfo->rn_id), 
			      (LPSTR)RT_GROUP_ICON);
		    }
		  else
#endif /* WIN32S */
#ifdef ROM
		      hIconDir = SimpleLoadResource(selExehdr,fh, lpResTable,
			       nIconIndex+i, (LPSTR)RT_GROUP_ICON);
#else
		      hIconDir = SimpleLoadResource(fh, lpResTable, 
			       nIconIndex+i, (LPSTR)RT_GROUP_ICON);
#endif
		  if (!hIconDir)        
		    {
		      DBG(("pm.iei: Bogus icon directory.\n\r"));
		      goto EIErrExit;
		    }
		  /* Get the index of the Icon which best matches the current display. */
		  nIconId = GetIconId(hIconDir, (LPSTR)RT_ICON);

		 /* GetIconId() returns the id of the icon; But we need the index
		  * of the icon to call SimpleLoadResource(); IconId is the unique
		  * number given to each form of Icon and Cursor; Icon index is the index of the
		  * icon among all icons in the application;
		  */
		  wResIndex = GetResIndex(lpResTable, nIconId, (LPSTR)RT_ICON) - 1;
		  /* We're finished with this icon directory. */
		  GlobalFree(hIconDir);

#ifdef WIN32S
		  /* 
		   * If PE format, call the w32sys api to load the resource.
		   */
		  if (bPEFormat)
		    {
		      /* 
		       * First convert the index to a resource id.
		       */
		      lpNameInfo =
			       (struct rsrc_nameinfo FAR *)FindResWithIndex(
				   lpResTable, wResIndex, (LPSTR)RT_ICON);

		      /*
		       * If we couldn't find the nameinfo structure, set the
		       * hIcon to NULL and fall through as the normal code
		       * does.
		       *
		       * Similarly, if LoadPEResource returns NULL, fall
		       * through.
		       */
		      if (lpNameInfo == NULL) 
			  hIcon = NULL;
		      else
			  hIcon = LoadPEResource(fh, lpResTable,
				  (LPSTR)(DWORD)(lpNameInfo->rn_id),
				  (LPSTR)RT_ICON);
		    }
		  else
#endif /* WIN32S */
#ifdef ROM
		      hIcon = SimpleLoadResource(selExehdr,fh, lpResTable,
			       wResIndex,(LPSTR) RT_ICON);
#else
		      hIcon = SimpleLoadResource(fh, lpResTable, wResIndex,
				(LPSTR)RT_ICON);
#endif
		
		  // Get the best icon for the display.
		  if (hIcon)
		      hIcon = LoadIconHandler(hIcon, bNewResFormat);
		  else
		    {
		      DBG(("shell.iei: Bogus icon found.\n\r"));
		    }
		  // Store it in the array
		  rgIcons[i] = hIcon;
		}
	    }
	  else
	    {
	      // Pre 3.0 format files...
	      // These can only have one icon so...
	      // Simply load the specified icon. */
#ifdef ROM
	      hIcon = SimpleLoadResource(selExehdr,fh, lpResTable, nIconIndex, (LPSTR)RT_ICON);
#else
	      hIcon = SimpleLoadResource(fh, lpResTable, nIconIndex, (LPSTR)RT_ICON);
#endif
	      // Get the best icon for the display.
	      if (hIcon)
		  hIcon = LoadIconHandler(hIcon, bNewResFormat);
	      rgIcons[0] = hIcon;
	    }

EIErrExit:
	  GlobalUnlock(hResTable);
	  GlobalFree(hResTable);
	  break;
	} // end case MAGIC_MARKZIBO:

    } // end switch (wMagic)
EIExit:
Exit:

#ifdef ROM
    if (selExehdr)
	FreeSelector(selExehdr);
#endif

    // Tidy up.
    if (hIconList)
	GlobalUnlock(hIconList);

    if (fh != -1)
	_lclose(fh);

    return(hIconList);
}


LPSTR NEAR PASCAL HasExtension(LPSTR lpszPath)
{
	LPSTR p;

	for (p = lpszPath + lstrlen(lpszPath); 
		p > lpszPath &&
		*p != '.' &&
		*p != '\\';
#ifdef DBCS
		p = AnsiPrev(p));
#else
		p--);
#endif

	if (*p == '.')
		return p+1;
	else
		return NULL;
}



//
// in:
//      lpIconPath      path of thing to extract icon for (may be an exe
//                      or something that is associated)
//      lpiIcon         icon index to use
//
// out:
//      lpIconPath      filled in with the real path where the icon came from
//      lpiIcon         filled in with the real icon index 
//
// returns:
//      icon handle
//
// note: if the caller is progman it returns special icons from within progman
//
//

HICON FAR PASCAL ExtractAssociatedIcon(HANDLE hInst, LPSTR lpIconPath, LPWORD lpiIcon)
{
  HICON hIcon;
  char szIconExe[128];
  #define ITEMICON      2               // taken from progman!
  #define DOSAPPICON    6

  hIcon = ExtractIcon(hInst, lpIconPath, *lpiIcon);

  if (!hIcon) {
	// lpIconPath is a windows EXE, no icons found
GenericDocument:
	GetModuleFileName(hInst, lpIconPath, 128);
	*lpiIcon = 6;   // index of generic icon
	return LoadIcon(hInst, MAKEINTRESOURCE(ITEMICON));
  } else if ((int)hIcon == 1) {

	// lpIconPath is not a windows EXE
	// this fills in szIconExe with the thing that would be exected
	// for lpIconPath (applying associations)

	FindExecutable(lpIconPath, NULL, szIconExe);

	if (!*szIconExe) {
		// not associated, assume things with extension are
		// programs, things without are documents

		if (!HasExtension(lpIconPath)) 
			goto GenericDocument;
		else
			goto GenericProgram;
	}

	lstrcpy(lpIconPath, szIconExe);

	if (!HasExtension(lpIconPath))
		lstrcat(lpIconPath, ".EXE");

	hIcon = ExtractIcon(hInst, lpIconPath, *lpiIcon);
	if (!hIcon)
		goto GenericDocument;
	else if ((int)hIcon == 1) {
		// this is a DOS exe
GenericProgram:
		GetModuleFileName(hInst, lpIconPath, 128);
		*lpiIcon = 1;   // index of dos icon
		return LoadIcon(hInst, MAKEINTRESOURCE(DOSAPPICON));
	} else
		return hIcon;
  } else {
	return hIcon;
  }
}
