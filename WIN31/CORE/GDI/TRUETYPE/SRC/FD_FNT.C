/******************************Module*Header*******************************\
* Module Name: fd_fnt.c
*
* Created: 20-Mar-1990 10:58:34
* Author: Jean-francois Peyroux [jeanp]
*
*	  Microsoft Confidential
*
*	  Copyright (c) Microsoft Corporation 1989, 1990
*
*         All Rights Reserved
*
* Copyright (c) 1990 Microsoft Corporation
*
*
\**************************************************************************/

#include  <os2.h>
#include  "..\fd_lib\os_spe.h"
#include  "setjmp.h"

#include  "pmifi.h"

#define   UNNAMED_UNION
#include  "FixMath.h"
#include  "FSCdefs.h"

#include "fscaler.h"
#include "fserror.h"
#include  "sfnt.h"
#include  "fnt.h"
#include  "sc.h"
#include  "fsglue.h"
#include  "privsfnt.h"
#include  "fd_royal.h"
#include  "fd_hfc.h"
#include  "..\fd_lib\fd_file.h"

#ifdef ROM
#define API		    _loadds far pascal	/* ;Internal */	
short	API FreeSelector(USHORT);		 /* short-cut to windows.h */
USHORT far pascal IsROMFile(char far *lpName, long far *lpfsize, short fSelector);
#endif

#ifndef WINDOWS
  extern  SEL     sel;
  unsigned  _AHSHIFT;
#endif

extern short   SystemPSP;
extern PFILE   fpFont;
extern char    *szFontFile;

// from fd_cv.c


// local functions

PRIVATE unsigned FAR GetIfiMetrics (PFONT pfnt, voidPtr apTable [4], unsigned uOff, PBYTE pfm, unsigned cb);

        void FillIFIName (unsigned PlatformID, unsigned igi, PCHAR pStringArea, PGLYPH pgi);
PRIVATE void ReleaseSFNT2 (voidPtr p);
PRIVATE PFONT CreateFnt (PSZ pchFile);

/************************** Public Routine *****************************\
* HFF FDENTRY FdLoadFontFile (PSZ pszFileName)
*
* Add a font file to the list of the available font files.
*
* This call informs the font driver that a particular file may
* be used for opening font contexts. The returned HFF value
* should be process independant. The unique handle will allow
* the Graphics Engine to request the correct font when there
* is a facename collision between a public and private font.
* The Graphics Engine may make several calls with the same
* name, so the Font Driver must count how many times
* FdLoadFont is called for each font file.  For each
* FdUnloadFont call, the Font Driver must decrement this
* count, and not actually unload the font file until the
* reference count is zero.
*
* It is the responsibility of the font driver to quickly and
* safely identify valid font files. If the font driver does
* not recognize the file extension, it should reject the file
* immediatly.
*
*
* Calls:
*   fs_malloc
*   fs_free
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

HFF FDENTRY FdLoadFontFile (PSZ pszFile, ULONG ulLangageID)
{
  PFONT   pfnt;

    // Check the file name
  if (pfnt = CreateFnt (pszFile))
  {
      // fill in one
    pfnt->uLangageID = CV_LANG ((unsigned) ulLangageID);
    pfnt->uLangageID = SWAPW (pfnt->uLangageID);
    return (HFF) pfnt;
  }
  return (HFF) ERROR;
}


/************************** Public Routine *****************************\
* LONG FDENTRY FdUnloadFontFile (HFF hff)
*
* Unload a font file.
*
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

LONG FDENTRY FdUnloadFontFile (HFF hff)
{
  PFONT     pfnt = MAKE_PFONT (hff);
  SEL       *psel;
  unsigned  i;

  
  if (!pfnt)
    return ERROR;

#ifdef ROM
  if (!pfnt->cPages)
      FreeSelector((USHORT)pfnt->paSel);
#endif
    
    // Release the font file
  for (i = 0, psel = pfnt->paSel; i < pfnt->cPages; i++)
    if (psel [i])
      FdFreeSeg (psel [i]);

    // Flush the font cache
  if (szFontFile)
  {
    fs_free (szFontFile);
    szFontFile = NULL;
  }

  if (fpFont != -1)
  {
      // Now set the PSP to the system one.
    short uPSP = GetPSP ();
    SetPSP (SystemPSP);

    close (fpFont);
    fpFont = -1;
    SetPSP (uPSP);
  }

    // deallocate the memory
  fs_free (pfnt);
  return OK;
}

/************************** Public Routine *****************************\
* LONG FDENTRY FdQueryMetrics (HFF hff, ULONG ulTable, ULONG ulStart, PBYTE pb, ULONG cb)
*
* .
*
*
* History:
*  Fri Nov 06 11:28:35 1990    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

LONG FDENTRY FdQueryMetrics (HFF hff, ULONG ulTable, ULONG ulStart, PBYTE pb, ULONG cb)
{
  PFONT               pfnt = MAKE_PFONT (hff);
  ULONG               ulTableSize, ulOffset = ulStart;
  sfnt_DirectoryEntry FAR *dirStart, FAR *dir;
  BOOL                bTableFound=FALSE;


    // always returns the buffer length if the pointer to the buffer is NULL
  if (!pb)
    cb = -1L;

    // Find out the offset of the table and the length of the table
  if (ulTable == NULL) {
       // Easy case offset == 0 and length is the file size length
    bTableFound=TRUE;
    ulTableSize = pfnt->ulFileSize;
  }
  else
  {
    PSZ pchFile = (PSZ) SfntReadFragmentFar (CLIENTID (pfnt), 0, pfnt->cSizeTables);

      // Find out the offset of the table and the length of the table
    dirStart = (sfnt_DirectoryEntry FAR *) ((sfnt_OffsetTable FAR *) pchFile)->table;
    dir = (sfnt_DirectoryEntry FAR *) (pchFile + pfnt->cSizeTables);

      // Loop in the table directory
    for (; dirStart < dir; dirStart++)
    {
      if (dirStart->tag == (sfnt_TableTag) ulTable)
      {
	ulTableSize = FSWAPL (dirStart->length);
        ulOffset += FSWAPL (dirStart->offset);
	bTableFound=TRUE;
        break;
      }
    }
    ReleaseSFNT2 (pchFile);
  }

  ulTableSize -= ulStart;

    // Check if the client ask for a length
  if ((long) ulTableSize > 0 && bTableFound)
  {
      // Check the buffer length to fill
    if (ulTableSize > cb)
      ulTableSize = cb;

      // Check if we can copy the data.
    if (pb != NULL)
    {
      PFILE     fpFont = -1;
      unsigned  uSize;
#ifndef WINDOWS
      DosGetHugeShift (&_AHSHIFT);
#endif

        // We now what part of the font file we want, ow read it
        // straight from the font file.
      if ((fpFont = open (pfnt->achFileName, O_RDONLY | OF_SHARE_DENY_WRITE)) != -1)
      {
        ULONG  ulTableSize2 = ulTableSize;

        lseek (fpFont, ulOffset, SEEK_SET);

        for (; ulTableSize2; ulTableSize2 -= uSize, pb = (char _huge *) pb + uSize)
        {
          uSize = ((((short *) &ulTableSize2) [1]) != 0) ? (unsigned) -1 : (unsigned) ulTableSize2;
          if (read (fpFont, pb, uSize) != uSize)
          {
            ulTableSize = -1;
            break;
          }
        }
        close (fpFont);
      }
      else
        ulTableSize = -1L;
    }
  }
  else
    ulTableSize = -1L;

  return ulTableSize;
}

/************************** Public Routine *****************************\
* LONG FDENTRY FdQueryFaces (HFF hff, PIFIMETRICS pfm, ULONG cMetricLen, ULONG cFontCount, ULONG cFontStart)
*
* .
*
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

#define   FONTHEADER    0
#define   HZHEADER      1
#define   NAMES_TABLE   2
#define   OS2_TABLE     3
#define   POST_TABLE    4
#define   LAST_TABLE    5

#ifdef WINDOWS
#pragma alloc_text (_TEXT_T2, FdQueryFaces, sfnt_DoOffsetTableMap, fs_setjmp, SfntReadFragment, ReleaseSFNT)
#else
#pragma alloc_text (_TEXT, FdQueryFaces, sfnt_DoOffsetTableMap, fs_setjmp, SfntReadFragment, ReleaseSFNT)
#endif

LONG FDENTRY FdQueryFaces (HFF hff, ULONG ulOffset, PBYTE pfm, ULONG cMetricLen, ULONG cFontCount, ULONG cFontStart)
{
  PFONT               pfnt = MAKE_PFONT (hff);
  fsg_SplineKey       key;
  voidPtr             apTable [LAST_TABLE];
  static int          aiSfnt[LAST_TABLE] = {sfnt_fontHeader, sfnt_horiHeader, sfnt_Names, sfnt_OS_2 , sfnt_Postscript };
  int                 i;
  int                 Error = 0;

  cFontCount;   // unused

  key.clientID = CLIENTID (pfnt);

  if (Error = fs_setjmp (key.env))
    return ERROR;

  sfnt_DoOffsetTableMap (&key);

    // Get the addresses for all the header tables
  for (i = 0 ; i < LAST_TABLE; i++)
  {
    unsigned  Length = key.offsetTableMap[aiSfnt[i]].Length;

    apTable [i]  = Length == 0 ? NULL : SfntReadFragment (CLIENTID (pfnt), key.offsetTableMap[aiSfnt[i]].Offset, Length);
  }

    // Check is all the required table are there.
  for (i = 0 ; i < OS2_TABLE; i++)
    if (apTable [i] == 0)
        Error = -1;

    // Fill in the Ifimetrics
  if (Error == 0 && !GetIfiMetrics (pfnt, apTable, (unsigned) ulOffset, pfm, (unsigned) cMetricLen))
    Error = -1;

    // Release all the tables
  for (i = 0; i < LAST_TABLE; i++)
    if (apTable [i])
      ReleaseSFNT (apTable [i]);

  return Error;
}


#ifndef IN_ASM

PRIVATE unsigned FAR GetIfiMetrics (PFONT pfnt, voidPtr apTable [4], unsigned uOff, PBYTE pfm, unsigned cb)
{
  unsigned                  PlatformID = pfnt->PlatformID;
  unsigned                  SpecificID = pfnt->SpecificID;
  unsigned                  uLangageID = pfnt->uLangageID;
  sfnt_FontHeaderPtr        pFontHeader = apTable [FONTHEADER];
  sfnt_HorizontalHeaderPtr  pHzHeader = apTable [HZHEADER];
  sfnt_OS2Ptr               pOS2 = apTable [OS2_TABLE];
  sfnt_PostScriptInfoPtr    pPost = apTable [POST_TABLE];
  unsigned                  j, fNamesFound;
  sfnt_NamingTablePtr       pNames = apTable [NAMES_TABLE];
  unsigned                  cNames, cNames2 = (unsigned) SWAPW (pNames->count);
  sfnt_NameRecord           FAR *pNameRecord, FAR *pNameRecord2 = (sfnt_NameRecord FAR *)((char FAR *) pNames + sizeof (sfnt_NamingTable));
  PCHAR                     pStringArea = (char FAR *) pNames + SWAPW (pNames->stringOffset);
  IFIMETRICS                fm;
  unsigned                  uString = sizeof (fm);
  IFINAME                   *apszFontNames [4] = { &fm.Familyname, &fm.StyleName, &fm.Uniqname, &fm.Facename };
  unsigned                  NameID;

    // reset everything
  memset (&fm, 0, sizeof (fm));

  for (j = 0; j < 2; j++)
  {
    for (cNames = cNames2, pNameRecord = pNameRecord2; cNames--; pNameRecord++)
      if (pNameRecord->platformID == PlatformID
              && pNameRecord->specificID == SpecificID
              && (unsigned) pNameRecord->languageID == uLangageID
                // Get the index
              && (NameID = (pNameRecord->nameID >> 8) - 1) < sizeof (apszFontNames) / sizeof (apszFontNames [0]))
      {
        int       Offset = (int) (uString - uOff);
        unsigned  igi;
        IFINAME   *pIfiName = apszFontNames [NameID];

          // If the national string exists, don't overwrite it
        if (!pIfiName->Length)
        {
            // Zero terminated string
          pIfiName->Offset = (USHORT) uString;
          igi = pIfiName->Length = SWAPW (pNameRecord->length);

            // Mac -> double the size
          if (PlatformID == 0x100)
            pIfiName->Length *= 2;

            // Increment uString to the next available space
          uString += (pIfiName->Length += 2);
          if (Offset >= 0 && cb > (unsigned) Offset + pIfiName->Length)
            FillIFIName (PlatformID, igi, pStringArea + SWAPW (pNameRecord->offset), (PGLYPH)(pfm + Offset));
        }
      }

    if (fNamesFound = (fm.Facename.Length != 0 && fm.Familyname.Length != 0))
      break;
    uLangageID = PlatformID == 0x300 ? 0x0904 : 0;
  }

  if (!fNamesFound)
    return 0;


  if (uOff >= sizeof (fm))
    return 1;

    // Field that you get from the Header.
  fm.cb = sizeof (fm);
  fm.fsType = 1;
  fm.sEmSquare = (short) SWAPW (pFontHeader->unitsPerEm);
  fm.sYMax = (short) SWAPW (pFontHeader->yMax);
  fm.sYMin = (short) SWAPW (pFontHeader->yMin);
  fm.sMaxCharInc = (short) SWAPW (pHzHeader->advanceWidthMax);
  fm.sCharSlopeRise = SWAPW (pHzHeader->horizontalCaretSlopeNumerator);
  fm.sCharSlopeRun = SWAPW (pHzHeader->horizontalCaretSlopeDenominator);
  fm.sAscender = SWAPW (pHzHeader->yAscender);
  fm.sDescender = SWAPW (pHzHeader->yDescender);
  fm.sLineGap = SWAPW (pHzHeader->yLineGap);
  fm.usMinimumPPEM = (short) SWAPW (pFontHeader->lowestRecPPEM);

  if (pOS2)
  {
#if 0
    fm.sSubscriptXSize     = (short) SWAPW (pOS2->ySubscriptXSize);
    fm.sSubscriptYSize     = (short) SWAPW (pOS2->ySubscriptYSize);
    fm.sSubscriptXOffset   = (short) SWAPW (pOS2->ySubscriptXOffset);
    fm.sSubscriptYOffset   = (short) SWAPW (pOS2->ySubscriptYOffset);
    fm.sSuperscriptXSize   = (short) SWAPW (pOS2->ySuperScriptXSize);
    fm.sSuperscriptYSize   = (short) SWAPW (pOS2->ySuperScriptYSize);
    fm.sSuperscriptXOffset = (short) SWAPW (pOS2->ySuperScriptXOffset);
    fm.sSuperscriptYOffset = (short) SWAPW (pOS2->ySuperScriptYOffset);
    fm.sSuperscriptYOffset = (short) SWAPW (pOS2->ySuperScriptYOffset);
#endif
    fm.fsSelection         = (short) SWAPW (pOS2->usSelection);
    fm.fsType              = (short) SWAPW (pOS2->fsType);
    fm.sAveCharWidth       = (short) SWAPW (pOS2->xAvgCharWidth);
    fm.usWeightClass       = (short) SWAPW (pOS2->usWeightClass);
    fm.giFirstChar         = (short) SWAPW (pOS2->usFirstChar);
    fm.giLastChar          = (short) SWAPW (pOS2->usLastChar);
#ifdef WINDOWS
    fm.sAscender           = (short) SWAPW (pOS2->sTypoAscent);
    fm.sDescender          = (short) SWAPW (pOS2->sTypoDescender);
    fm.sLineGap            = (short) SWAPW (pOS2->sTypoLineGap);
    fm.sYMax               = (short) SWAPW (pOS2->sWinAscent);
    fm.sYMin               = - (short) SWAPW (pOS2->sWinDescender);
#endif
    memcpy (&fm.Panose, &pOS2->Panose, sizeof (fm.Panose));
  }
  else
  {
    fm.usWeightClass = pFontHeader->macStyle & 0x100 ? 7 : 5;
  //fm.giFirstChar = 0;
    fm.giLastChar =  0xff;
    fm.fsSelection = (pFontHeader->macStyle & 0x100 ? 0x20 : pFontHeader->macStyle & 0x200 ? 1 : 0x40);
    fm.sAveCharWidth = fm.sMaxCharInc / 2;
  //fm.fsType = 0;                                            /* ??? */
  }

    // If PostTable, grab the Underline position and thickness
  if (pPost)
  {
    fm.sUnderscorePosition = (short) SWAPW (pPost->underlinePosition);
    fm.sUnderscoreSize = (short) SWAPW (pPost->underlineThickness);
    fm.sItalicAngle = (int) SWAPW ((short) pPost->italicAngle) * 10;
    if (pPost->isFixedPitch)
      fm.fsType |= IFIMETRICS_FIXED;
  }

  memcpy ((PVOID) pfm, (PCHAR) &fm + uOff, min (cb, sizeof (fm) - uOff));
  return 1;
}

void FillIFIName (unsigned PlatformID, unsigned igi, PCHAR pStringArea, PGLYPH pgi)
{
  if (PlatformID == 0x300)
  {
      //Unicode font
    memcpy (pgi, pStringArea, igi);
    igi >>= 1;       // Number of characters
    pgi [igi] = 0;
    while (igi--)
      pgi [igi] = SWAPW (pgi [igi]);
  }
  else
  {
      //Mac font
    pgi [igi] = 0;
    while (igi--)
      pgi [igi] = Unicode2Mac (pStringArea [igi]);
  }
}

#endif

  // Check the file name
PFONT CreateFnt (PSZ pszFile)
{
  PFONT             pfnt;
  PFILE             fp;
  fs_GlyphInputType inputPtr;
  fs_GlyphInfoType  outputPtr;
  fsg_SplineKey     key;
  unsigned          cPages, usOffSel;
  ULONG             ulFileSize;
  sfnt_OffsetTable  sfntDirectory;
#ifdef ROM
  USHORT	    selROMFile;
  PSZ		    lpROMData,lpT;
#endif

#ifdef ROM
  for (lpT = lpROMData = pszFile; *lpT; lpT++)
      if (*lpT == ':' || *lpT == '\\')
	  lpROMData = lpT+1;

  selROMFile = IsROMFile(lpROMData,&ulFileSize,TRUE);

  if (selROMFile)
    {
      if (selROMFile == 1)
	  return NULL;

      lpROMData = (PSZ)(((ULONG)selROMFile)<<16);
      memcpy(&sfntDirectory,lpROMData,sizeof(sfnt_OffsetTable));
      cPages = 0;
      goto foundROMfnt;
    }
#endif

    // First try to open the File
  if ((fp = open (pszFile, O_RDONLY | OF_SHARE_DENY_WRITE)) == -1)
    return NULL;

  read (fp, (void *) &sfntDirectory, sizeof (sfnt_OffsetTable));
  ulFileSize = tell (fp);
  close (fp);

    // table of selectors. Makes it word aligned
#ifndef M_I386
  _asm {
      //the compiler is going to generate a call a invalid __anshr call
      // use inline instead
    mov   dx, word ptr [ulFileSize + 2]
    mov   ax, word ptr [ulFileSize + 0]
    dec   ax
    sbb   dx, 0                     //
    shr   ax, 12
    shl   dx, 4
    or    ax, dx
    inc   ax
    mov   cPages, ax
  }
#else
  cPages   = (USHORT) (((ulFileSize - 1) / PAGE_SIZE) + 1);
#endif

#ifdef ROM
foundROMfnt:
#endif

  usOffSel = MEM_ALIGN ((sizeof (FONT) + strlen (pszFile) + 1));

    // Allocate the space for this font file
  if ((pfnt = (PFONT) fs_malloc (usOffSel + sizeof (SEL) * cPages)) == NULL)
    return NULL;

  pfnt->cSizeTables = sizeof (sfnt_OffsetTable) + sizeof (sfnt_DirectoryEntry) * (unsigned) (SWAPW (sfntDirectory.numOffsets) - 1);
  pfnt->ulFileSize  = ulFileSize;
  pfnt->cPages	    = cPages;

#ifdef ROM
  if (cPages)
    {
      pfnt->paSel = (SEL *) ((char *) pfnt + usOffSel);
      memset (pfnt->paSel, 0, sizeof (SEL) * cPages);
    }
  else
      pfnt->paSel = (SEL *)selROMFile;
#else
  pfnt->paSel	    = (SEL *) ((char *) pfnt + usOffSel);
  memset (pfnt->paSel, 0, sizeof (SEL) * cPages);
#endif

  strcpy (pfnt->achFileName, pszFile);

  inputPtr.clientID = CLIENTID (pfnt);
  inputPtr.memoryBases[KEY_PTR_BASE] = (char *) &key;
  inputPtr.platformID = -1;

    // Fill in the Directory table, check that the font is valid flags+cmap
  if (fs_NewSfnt  (&inputPtr, &outputPtr) != OUT_OF_RANGE_SUBTABLE || key.offsetTableMap[sfnt_charToIndexMap].Length == 0)
  {
    FdUnloadFontFile ((HFF) pfnt);
    return FALSE;
  }

  pfnt->xFontBoundMax = key.xFontBoundMax;
  pfnt->yFontBoundMax = key.yFontBoundMax;

  pfnt->sEmSquareSize = key.emResolution;
  if (pfnt->ulAdvanceWidthPos = key.offsetTableMap[sfnt_LinearThreeShold].Offset)
     pfnt->ulAdvanceWidthPos += sizeof (LTSHHEADER);
  pfnt->ulHdmxPos = key.offsetTableMap[sfnt_HoriDeviceMetrics].Offset;
  pfnt->uHdmxSize = key.offsetTableMap[sfnt_HoriDeviceMetrics].Length;
  pfnt->ulVdmxPos = key.offsetTableMap[sfnt_Vdmx].Offset;
  pfnt->uVdmxSize = key.offsetTableMap[sfnt_Vdmx].Length;

  if ((key.fontFlags & 0x14) == 0)
    pfnt->ulAdvanceWidthPos = (ULONG) -1;

    // Find out the platform and platform specific ID to choose from
  {
    sfnt_char2IndexDirectory  FAR *pCmap;
    sfnt_platformEntry        FAR *pPlat;
    unsigned cTables;

    pCmap = (sfnt_char2IndexDirectory FAR *) SfntReadFragmentFar (CLIENTID (pfnt), key.offsetTableMap[sfnt_charToIndexMap].Offset, key.offsetTableMap[sfnt_charToIndexMap].Length);

    cTables = SWAPW (pCmap->numTables);

    for (pPlat = pCmap->platform; pPlat < &pCmap->platform[cTables]; pPlat++)
    {
        // Unicode don't bother about the specificID and quit
      if (pPlat->platformID == 0x300)
      {
        pfnt->PlatformID = pPlat->platformID;
        pfnt->SpecificID = pPlat->specificID;
        break;
      }
        // Mac get it, hope the Unicode platform will come
      if (pPlat->platformID == 0x100 && pPlat->specificID == 0)
      {
        pfnt->PlatformID = 0x100;
        pfnt->SpecificID = 0;
      }
    }
    ReleaseSFNT2 (pCmap);
  }

    // Find out if we have a Mac font if the Mac charset translation is needed
  pfnt->fCvMac = pfnt->PlatformID == 0x100;
  if (pfnt->PlatformID == 0x100 && key.offsetTableMap[sfnt_Postscript].Length)
  {
    sfnt_PostScriptInfoPtr  pPost;

    pPost = (sfnt_PostScriptInfo FAR *) SfntReadFragmentFar (CLIENTID (pfnt), key.offsetTableMap[sfnt_Postscript].Offset, key.offsetTableMap[sfnt_Postscript].Length);
    if (pPost->version == 0x00000200)
    {
      unsigned  i, cGlyphs;

      for (i = 0, cGlyphs = SWAPW (pPost->numberGlyphs); i < cGlyphs; i++)
        if (((char) pPost->glyphNameIndex [i] & 0xff) && ((char) (pPost->glyphNameIndex [i] >> 8) > 1))
          break;

      if (i < cGlyphs)
        pfnt->fCvMac = 0;
    }
    ReleaseSFNT2 (pPost);
  }

  return pfnt;
}

PRIVATE void ReleaseSFNT2 (voidPtr p)
{
#ifndef M_I386
    // Check if the memory gets allocated
  if ((_segment) p == _segname("_DATA"))
    fs_free (MEM_A (p));
  else
#endif
    FdUnlockSeg (SELECTOROF (p));
}

