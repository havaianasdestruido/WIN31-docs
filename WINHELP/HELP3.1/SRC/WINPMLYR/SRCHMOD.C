#define RAWHIDE
#define SRCHMOD
/*****************************************************************************
*
*  srchmod.c
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
* This implements the Windows-specific layer call to load the full-text
* search module functions.
*
* A function in the table is called using the macro:
*   SearchModule(FN_FunctionName)(parameter1, parameter2, ...);
*
* See $(HELPINC)\"srchmod.h" for the list of full-text search functions and
* #defines.
*
* Global used:   hwndHelpCur
*
******************************************************************************
*
*  Revision History:
* 05-Apr-1990 kevynct   Created
* 03-Dec-1990 LeoN      Created FLoadFtIndexPdb out of code that used to be
*                       in HdeCreate
* 07-Jan-1991 LeoN      Only attempt to load full text engine once (a bit
*                       of a hack)
* 08-Jan-1991 LeoN      More hacking, I'm afraid. Work to delay loading of
*                       the full text engine until it's really needed.
* 91/02/01    kevynct   FLoadFtIndexPdb now passes the FT API the complete
*                       path to the index file.
*
*****************************************************************************/
#define NOCOMM
#define H_ASSERT
#define H_WINSPECIFIC
#define H_DLL
#define H_RAWHIDE
#define H_SRCHMOD
#define H_GENMSG
#include <help.h>

extern HWND hwndHelpCur;
static char qchDLLName[] = "FTUI";   //REVIEW:  Does this name go here??
BOOL fTableLoaded = fFalse;
FARPROC rglpfnSearch[FN_LISTSIZE];

/*----------------------------------------------------------------------------+
 | FLoadSearchModule()                                                        |
 |                                                                            |
 | Create the table of pointers to all the needed Search Engine functions.    |
 | Returns fTrue if all the functions were found and their addresses placed   |
 | in the table, and fFalse otherwise.                                        |
 |                                                                            |
 | These routine names are defined in <srchmod.h>.                            |
 +----------------------------------------------------------------------------*/
_public
BOOL FLoadSearchModule()
  {
  BOOL fFound;
  static BOOL fTried = fFalse;
#ifdef DEBUG
  static BOOL fCkRecurse = fFalse;

  assert (!fCkRecurse);
  fCkRecurse = fTrue;
#endif

  // If we've already tried to load the FT engine, don't bother to try
  // again.
  // REVIEW: the >right< way to do this is to only load it if a file
  // REVIEW: actually needs it, and again, attempt to load it only once.
  //
  if (fTried)
    goto error_return;

  fTried = fTrue;

  if (fTableLoaded)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrNextMatchHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrNextMatchHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrCurrentMatchHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrCurrentMatchHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_FFTInitialize] =
   FarprocDLLGetEntry(qchDLLName, "FFTInitialize")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_HOpenSearchFileHFT] =
   FarprocDLLGetEntry(qchDLLName, "HOpenSearchFileHFT")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrBeginSearchHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrBeginSearchHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrNearestMatchHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrNearestMatchHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrPrevMatchHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrPrevMatchHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_VCloseSearchFileHFT] =
   FarprocDLLGetEntry(qchDLLName, "VCloseSearchFileHFT")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrHoldCrsrHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrHoldCrsrHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrRestoreCrsrHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrRestoreCrsrHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_VFTFinalize] =
   FarprocDLLGetEntry(qchDLLName, "VFTFinalize")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrFirstHitHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrFirstHitHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrLastHitHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrLastHitHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrPrevHitHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrPrevHitHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrNextHitHs] =
   FarprocDLLGetEntry(qchDLLName, "WerrNextHitHs")) != NULL;
  if (!fFound)
    goto error_return;

  fFound = (rglpfnSearch[FN_WerrFileNameForCur] =
   FarprocDLLGetEntry(qchDLLName, "WerrFileNameForCur")) != NULL;
  if (!fFound)
    goto error_return;


  fFound = (rglpfnSearch[FN_VSetPrevNextEnable] =
   FarprocDLLGetEntry(qchDLLName, "VSetPrevNextEnable")) != NULL;
  if (!fFound)
    goto error_return;

  fTableLoaded = fTrue;

  ((FT_FFTInitialize) SearchModule(FN_FFTInitialize))();

error_return:
#ifdef DEBUG
  fCkRecurse = fFalse;
#endif
  return fTableLoaded;
  }


/***************************************************************************
 *
 -  Name: FLoadFtIndexPdb
 -
 *  Purpose:
 *  This section of code loads the Search module functions if needed, and
 *  prepares Help to use the full-text index for this help file (if there is
 *  one).
 *
 *  REVIEW: We might not want to do this for every new topic DE, but rather
 *  only once for each new instance of Help. Presumably this is also the
 *  place to load future modules (in the case of Windows, a DLL).
 *
 *  We could check for the existence of the index file before loading in the
 *  Search functions, but at the cost of several SEEKs. Subsequent calls to
 *  the loading function should be very fast, assuming that the Search
 *  function table stuff is in memory.
 *
 *  Arguments:
 *
 *  Returns:
 *   True if search module loaded. (Do we want this to include "and index
 *   loaded"
 *
 ***************************************************************************/
_public BOOL FLoadFtIndexPdb (
PDB     pdb
) {
  WERR	werrSearch;
  HDE   hde;
  QDE   qde;
  BOOL  fRv;

  fRv = FALSE;
  werrSearch = ER_NOERROR;

  qde = NULL;
  if (!pdb) {

    // YAH. (Yet Another Hack)
    // If we don't have a PDB, get that of the current file.
    //
    hde = (HDE)GenerateMessage(MSG_GETINFO, GI_HDE, NULL);
    if (!hde)
      return FALSE;
    qde = QdeLockHde (hde);
    assert (qde);
    pdb = QDE_PDB (qde);
    assert (pdb);
    }

  PDB_HRHFT(pdb) = hNil;

  if (fTableLoaded)
    {
    SHORT cb;
    LH  lhName;
    NSZ nszName;
    NSZ nszIndexExt = ".ind";

    /*
     * REVIEW: Currently, the index file is OUTSIDE the help file system.
     * It is assumed to be in the same directory as the help file.
     * If we move it inside, we must change the following code.
     */
    cb = CbPartsFm(PDB_FM(pdb), partDrive | partDir | partBase);
    lhName = LhAlloc(0, cb + CbLenSz(nszIndexExt));
    if (lhName != lhNil)
      {
      nszName = (NSZ) PLockLh(lhName);
      (void)SzPartsFm(PDB_FM(pdb), nszName, cb, partDrive | partDir | partBase);
      (void)SzCat(nszName, nszIndexExt);

      PDB_HRHFT(pdb) = ((FT_HOpenSearchFileHFT) SearchModule(FN_HOpenSearchFileHFT))\
       (hwndHelpCur, (QCH)nszName, (LPWORD)&werrSearch);

      UnlockLh(lhName);
      FreeLh(lhName);
      if (werrSearch != ER_NOERROR)
        {
        /* REVIEW: what should happen in case of error? */
        }
      else
        {
        fRv = TRUE;
        }
      }
    }
  if (qde)
    UnlockHde (hde);
  return fRv;
  }

_public void UnloadFtIndexPdb (PDB pdb)
  {
  /* If the HRHFT is non-nil, the DLL search functions must have been loaded */
  if (PDB_HRHFT(pdb) != hNil)
    {
    /*
     * REVIEW:  Is there any need to check these error codes?
     * What do we do if one of these calls fails?
     */

    ((FT_VCloseSearchFileHFT) SearchModule(FN_VCloseSearchFileHFT))
     (hwndHelpCur, PDB_HRHFT(pdb));
    PDB_HRHFT(pdb) = hNil;
    }
  }

/***************************************************************************
 *
 -  Name: FUnloadSearchModule
 -
 *  Purpose:
 *    Release the full text search engine.
 *
 *  Arguments:
 *    none
 *
 *  Returns:
 *    nothing
 *
 ***************************************************************************/
_public VOID PASCAL FAR FUnloadSearchModule () {

  if (fTableLoaded)
    ((FT_VFTFinalize) SearchModule(FN_VFTFinalize))();
  }

/***************************************************************************
 *
 -  Name: FIsSearchModule
 -
 *  Purpose:
 *    determine if the passed name refers to the full text search engine
 *
 *  Arguments:
 *    szFn      - pointer to string containg basename of the dll
 *
 *  Returns:
 *    true if that's the full text engine, false otherwise.
 *
 ***************************************************************************/
_public BOOL FAR PASCAL FIsSearchModule (
LPSTR   szFn
) {
return (BOOL) !WCmpiSz (qchDLLName, szFn);
}
