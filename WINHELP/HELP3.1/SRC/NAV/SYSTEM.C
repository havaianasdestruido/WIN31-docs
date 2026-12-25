/*****************************************************************************
*
*  SYSTEM.C
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent
*
*  This module reads in all of the tagged information from the |SYSTEM file.
*
******************************************************************************
*
*  Testing Notes
*
******************************************************************************
*
*  Current Owner: LeoN
*
******************************************************************************
*
*  Released by Development:  07/09/90
*
******************************************************************************
*
*  Revision History:  Created 07/09/90 by w-bethf
*
*  07/11/90  w-bethf  Added initialization for chTitle, chCopyright
*  07/17/90  w-bethf  Changed FReadSystemFile to read |SYSTEM only once into
*                     buffer.  Added FReadBufferQch.  Changed FCheckSystem to
*                     read each field of HHDR struct separately.
*  07/19/90  w-bethf  Implemented tagConfig case in FReadSystemFile.
*  07/20/90  w-bethf  chTitle, chCopyright should be rgch's.
*  08/02/90  w-bethf  Fixed error handling in FReadSystemFile(); added
*                     error_quit label.
*  09/10/90  Maha     When we call FCheckSystem() from FReadSystemFile(), and
*                     fail, we display the error in FCheckSystem() and then
*                     we should close the file and wuit not let go to errreturn:
*                     as then wError is not initialized.
*  10/19/90  LeoN     Add FWsmagFromHfsSz
*  10/25/90  LeoN     Make FWsmagFromHfsSz understand bogus "@0" syntax.
*  10/29/90  LeoN     Let called determine if secondary win class is not
*                     found
*  11/08/90  LeoN     Correct reading of window information
*  11/14/90  LeoN     Change the way the window smag information is read.
*                     Read it and place it into the DE in ReadSystemFile.
*  12/03/90  LeoN     Clean up wsmag read. PDB changes.
*  12/07/90  LeoN     Correct local heap trash problem by initializing
*                     pointer correctly when reading window info in
*                     FReadSystemFile
*  12/18/90  RobertBu The [CONFIG] macros are now saved in a linked list
*                     and executed at a later time.
*  02/01/91  LeoN     Member names are now passed as near strings to avoid
*                     DS movement problems.
*  02/05/91  LeoN     FWsmagFromHrgwsmagNsz becomes IWsmagFromHrgwsmagNsz
*  02/08/91  LeoN     Clear up local memory usage, and set a return code right
*  05/13/91  LeoN     HELP31 #1123: clean up memory leak
*  07/09/91  LeoN     HELP31 #1213: Add tagCitation processing
*
*****************************************************************************/

#define H_ASSERT
#define H_GENMSG
#define H_NAV
#define H_SECWIN
#define H_SYSTEM
#define H_LL

#include <help.h>
_subsystem(NAV);

/*****************************************************************************
*
*                               Defines
*
*****************************************************************************/

/*****************************************************************************
*
*                                Macros
*
*****************************************************************************/

/*****************************************************************************
*
*                               Typedefs
*
*****************************************************************************/

/*****************************************************************************
*
*                            Static Variables
*
*****************************************************************************/
BYTE FAR *qBufferRead;  /* Points to point in |SYSTEM file buffer just after stuff
                       we've already read.  */
LONG cbRead;        /* Number of bytes already read from qBuffer. */
LONG cbSystemFile;  /* Total number of bytes in |SYSTEM file buffer. */

/*****************************************************************************
*
*                               Prototypes
*
*****************************************************************************/
PRIVATE BOOL NEAR PASCAL FReadBufferQch( QCH, LONG );
PRIVATE BOOL NEAR PASCAL FCheckSystem( QHHDR );

// Should be placed in the right file. - Maha
extern BOOL FAR PASCAL FMyLoadIcon( GH );  
extern void FAR PASCAL ResetIcon( void );

/***************************************************************************
 *
 -  Name: FReadBufferQch
 -
 *  Purpose: To read from the System buffer and advance the count of what's
 *           been read.  If qchToRead == NULL, then we just seek forward.
 *
 *  Arguments: QCH  qchToRead - Buffer to read System buffer into.
 *             LONG cbToRead  - Number of bytes to read.
 *
 *  Returns: BOOL - fTrue if read successful.
 *
 *  Globals Used: qBufferRead - The static pointer to where we are in the
 *                              |SYSTEM buffer.
 *
 *  +++
 *
 *  Notes: Trivial function, but making it a function makes things easier
 *         elsewhere.
 *
 ***************************************************************************/
_private BOOL NEAR PASCAL FReadBufferQch( qchToRead, cbToRead )
  QCH  qchToRead;
  LONG cbToRead;
{
  if ( (cbRead+cbToRead) > cbSystemFile )
    return fFalse;
  if ( qchToRead != NULL )
    {
    QvCopy( qchToRead, qBufferRead, cbToRead );
    }
  qBufferRead += cbToRead;
  cbRead += cbToRead;
  return fTrue;
}

/***************
 *
 - FCheckSystem
 -
 * purpose
 *   Verifies that the file system can be displayed by this version
 *   of the software.
 *
 * arguments
 *   QHHDR qhhdr    - far pointer to help header structure
 *
 * return value
 *   TRUE iff valid
 *   return system help header in qhhdr
 *
 * globals used
 *   qBufferRead - The static pointer to where we are in the |SYSTEM buffer
 *
 **************/

_private BOOL NEAR PASCAL FCheckSystem( qhhdr )
  QHHDR qhhdr;
{
  WORD  wError;

  /* (kevynct)
   * We read either Help 3.0 or Help 3.5 files.  But certain in-between
   * versions of Help 3.5 files are no longer supported.
   * The format number in the header now indicates a sub-version of
   * a supported version, and so is not checked here.
   */

  /* Read in the first field of the HHDR, the Magic number. */
  if ( ( ! FReadBufferQch( (QCH)&qhhdr->wMagic, (LONG)sizeof(WORD) ) )
    || ( qhhdr->wMagic != MagicWord ) )
    {
    wError = wERRS_OLDFILE;
    goto error_return;
    }

  /* Read in the rest of the fields, except for those that are new. */
  if ( ( ! FReadBufferQch( (QCH)&qhhdr->wVersionNo, (LONG)sizeof(WORD) ) )
    || ( ! FReadBufferQch( (QCH)&qhhdr->wVersionFmt, (LONG)sizeof(WORD) ) )
    || ( ! FReadBufferQch( (QCH)&qhhdr->lDateCreated, (LONG)sizeof(LONG) ) )
    || ( ! FReadBufferQch( (QCH)&qhhdr->wFlags, (LONG)sizeof(WORD) ) ) )
      {
      wError = wERRS_OLDFILE;
      goto error_return;
      }

  /* WARNING: Version dependency: Fix for Help 3.5 bug 488.
   * The Help 3.0 and 3.1 compilers do not initialize the wFlags bits.
   * Only the fDebug bit is used.
   */
  if (qhhdr->wVersionNo == wVersion3_0)
    {
    qhhdr->wFlags &= fDEBUG;
    }

  if ((qhhdr->wMagic != MagicWord)
#ifdef MAGIC
      || ( ( qhhdr->wVersionNo < VersionNo )
        && ( qhhdr->wVersionNo != wVersion3_0 )
        && ( ! ( fDebugState & fDEBUGVERSION ) ) )
#else
      || ( ( qhhdr->wVersionNo < VersionNo )
        && ( qhhdr->wVersionNo != wVersion3_0 ) )
#endif
      )
    {
    wError = wERRS_OLDFILE;
    goto error_return;
    }

#ifdef MAGIC
  if (qhhdr->wVersionNo > VersionNo && !(fDebugState & fDEBUGVERSION))
#else
  if (qhhdr->wVersionNo > VersionNo)
#endif
    {
    wError = wERRS_NEEDNEWRUNTIME;
    goto error_return;
    }


  if ( ( qhhdr->wFlags & fDEBUG ) != fVerDebug )
    {
    wError = wERRS_DEBUGMISMATCH;
    goto error_return;
    }

  return fTrue;

error_return:
  GenerateMessage(MSG_ERROR, (LONG)wError, (LONG)wERRA_RETURN);
  return fFalse;
}


/***************************************************************************
 *
 -  Name: FReadSystemFile
 -
 *  Purpose:
 *  Reads in the tagged data from the |SYSTEM file
 *
 *  Arguments:
 *    hfs       - handle to file system to read
 *    pdb       - near pointer to DB struct to fill
 *    qwErr     - pointer to place error word
 *
 *  Returns: True if valid version number, system file
 *           pdb is changed
 *
 *  Globals Used: qBufferRead, cbRead, cbSystemFile
 *
 ***************************************************************************/
_public BOOL FAR PASCAL FReadSystemFile (
HFS     hfs,
PDB     pdb,
WORD    *qwErr
) {
  HF    hf;
  TAG   tagRead;
  WORD  cbData;
  GH    ghBuffer;
  BYTE FAR *qBuffer;
  QCH   qTempBuffer;
  BOOL  fIconTag = fFalse;      // set to TRUE if the icon is present in file.
  QRGWSMAG qrgwsmag;                    // pointer to wsmag info
  INT   iWsmag   = 0;                   // count of smags seen

  *qwErr = wERRS_BADFILE; // REVIEW - is this a reasonable default????
  /* Initialize fields of DE to default values: */
  PDB_ADDRCONTENTS(pdb) = addrNil;
  PDB_RGCHCOPYRIGHT(pdb)[0] = '\0';
  PDB_RGCHTITLE(pdb)[0] = '\0';

  /* Open the |SYSTEM subsystem. */
  if ((hf = HfOpenHfs(hfs, "|SYSTEM", fFSOpenReadOnly)) == hNil)
    {
    if ( RcGetFSError() == rcOutOfMemory )
      *qwErr = wERRS_OOM;
    else
      *qwErr = wERRS_BADFILE; /* this is good enough */
    goto error_quit;
    }

  /* Get the size of the |SYSTEM file, and read it into a buffer. */
  cbSystemFile = LcbSizeHf( hf );
  ghBuffer = GhAlloc (0, (WORD)cbSystemFile );
  if (!ghBuffer)
    {
    *qwErr = wERRS_OOM;
    goto error_quit;
    }

  qBuffer = QLockGh (ghBuffer);

  if ( ! LcbReadHf( hf, qBuffer, (LONG)cbSystemFile ) )
    {
    if (RcGetFSError() == rcOutOfMemory)
      *qwErr = wERRS_OOM;
    else
      *qwErr = wERRS_OLDFILE;
    goto error_close;
    }
  qBufferRead = qBuffer;
  cbRead = 0;

  Ensure( RcCloseHf( hf ), rcSuccess );

  if ( ! FCheckSystem( &PDB_HHDR(pdb) ) )
    goto error_return;

  /* If this is a 3.0 file, just read in the title like we used to. */
  if ( PDB_HHDR(pdb).wVersionNo == wVersion3_0 )
    {
    if ( ! FReadBufferQch( PDB_RGCHTITLE(pdb), (cbSystemFile-cbRead) ) )
      {
      *qwErr = wERRS_OLDFILE;
      goto error_return;
      }
    goto ok_return;
    }
  
  /* Loop through all tags, reading the data and putting it someplace. */
  for ( ; ; )
    {
    if ( ! FReadBufferQch( (QCH)&tagRead, (LONG)sizeof(TAG) ) )
      {
      /* Out of tags. */
      break;
      }
    assert ((tagRead > tagFirst) && (tagRead < tagLast));

    if ( ! FReadBufferQch( (QCH)&cbData, sizeof(WORD) ) )
      {
      goto error_return;
      }
    
    /* The valye of tagRead decides where we will read the data into. */
    switch ( tagRead )
      {
      case tagTitle:
        qTempBuffer = PDB_RGCHTITLE(pdb);
        break;

      case tagCopyright:
        qTempBuffer = PDB_RGCHCOPYRIGHT(pdb);
        break;

      case tagContents:
        qTempBuffer = (QCH)&PDB_ADDRCONTENTS(pdb);
        break;

      case tagCitation:

        /* Citation tag: additional text to be appended to the end of
         * copy-to-clipboard. Just stick in in some clobal memory referenced
         * by the DB, where it can be picked up when needed by the copy code.
         */
        if (PDB_HCITATION(pdb))
          FreeGh (PDB_HCITATION(pdb));

        PDB_HCITATION(pdb) = GhAlloc (0, cbData);
        if (!PDB_HCITATION(pdb))
          goto error_return;

        if (!FReadBufferQch (QLockGh (PDB_HCITATION(pdb)), cbData))
          goto error_return;

        AssertF ((WORD)CbLenSz(qBufferRead) < cbData);

        UnlockGh (PDB_HCITATION(pdb));

        qTempBuffer = NULL;
        cbData = 0;
        break;

      case tagConfig:
        if (PDB_LLMACROS(pdb) == hNil)
          {
          if ((PDB_LLMACROS(pdb) = LLCreate()) == hNil)
            goto error_return;
          }

        if (!InsertEndLL(PDB_LLMACROS(pdb), qBufferRead, cbData))
          {
          *qwErr = wERRS_OOM;
          goto error_return;
          }

        if ( ! FReadBufferQch( NULL, cbData ) )
          goto error_return;

        qTempBuffer = NULL;
        cbData = 0;
        break;

      case tagIcon:
        {
        GH  ghIcon = GhAlloc( 0, cbData );
        QB  qbIcon;


        if ( ghIcon == hNil )
          {
          *qwErr = wERRS_OOM;
          goto error_return;
          }
        qbIcon = QLockGh( ghIcon );
        if ( !FReadBufferQch( qbIcon, cbData ) )
          {
          UnlockGh( ghIcon );
          FreeGh( ghIcon );
          goto error_return;
          }
        UnlockGh( ghIcon );

        fIconTag = fTrue;
        ResetIcon();
        (void)FMyLoadIcon( ghIcon );  // maha - here I call your function

        FreeGh( ghIcon );

        qTempBuffer = NULL;
        cbData = 0;
        break;
        }

      case tagWindow:

        // window tag. We collect all the wsmag structures into a single
        // block of memory, and hang that sucker off the de.
        //
        assert (iWsmag < cWsmagMax);

        if (!PDB_HRGWSMAG(pdb)) {

          // Block has not yet been allocated. We always allocate the maximum
          // size block, just because managing it as variable size is more of
          // a pain than it's worth. When we go to multiple secondary windows
          // and the number increases, this will no longer be true.
          //
          assert (iWsmag == 0);
          PDB_HRGWSMAG(pdb) = (HWSMAG)GhAlloc (0, sizeof (RGWSMAG));
          if (!PDB_HRGWSMAG(pdb)) {
            *qwErr = wERRS_OOM;
            goto error_return;
            }
          }

        qrgwsmag = QLockGh (PDB_HRGWSMAG(pdb));
        assert (qrgwsmag);

        // Increment the count of structures in the block, point at the
        // appropriate new slot, and copy in the new structure.
        //
        qrgwsmag->rgwsmag[iWsmag++] = *(QWSMAG)qBufferRead;
        qrgwsmag->cWsmag = iWsmag;

        qTempBuffer = NULL;

        UnlockGh (PDB_HRGWSMAG(pdb));
        break;

      default:
        /* Unimplemented tag.  Ignore it. */
        // AssertF( fFalse );   /* REVIEW:  Broken? */
        qTempBuffer = NULL;
        break;
      }

    if ( ! FReadBufferQch( qTempBuffer, cbData ) )
      {
      goto error_return;
      }

    }

ok_return:
  UnlockGh( ghBuffer );
  FreeGh( ghBuffer );
  if ( !fIconTag )
    ResetIcon();
  return fTrue;

error_close:
  Ensure( RcCloseHf( hf ), rcSuccess );
error_return:
  UnlockGh( ghBuffer );
  FreeGh( ghBuffer );
error_quit:
  return fFalse;

}


/***************************************************************************
 *
 -  Name: FWsmagFromHrgwsmagNsz
 -
 *  Purpose:
 *   Returns the window information structure associated with a given window
 *   class member name.
 *
 *  Arguments:
 *   hrgwsmag   - handle to array of wsmags
 *   szMember   - pointer to member name
 *   qswmagDest - pointer to place to put WSMAG information
 *
 *  Returns:
 *   0 based id of the definition, else -1 if not found.
 *
 ***************************************************************************/
_public int FAR PASCAL IWsmagFromHrgwsmagNsz (
HRGWSMAG hrgwsmag,
NSZ     nszMember,
QWSMAG  qwsmagDest
) {
int     iRv;                            // return value
INT     iwsmag;                         // number of smags seen
QRGWSMAG qrgwsmag;                      // pointer to window smag array
QWSMAG  qwsmag;                         // pointer into window smag

assert (nszMember && *nszMember);

// Assume no error message to return, but no member info found
//
iRv = -1;

if (hrgwsmag) {

  qrgwsmag = QLockGh (hrgwsmag);

  iwsmag = qrgwsmag->cWsmag;
  qwsmag = &qrgwsmag->rgwsmag[0];

  if (nszMember[0] == '@') {

    // direct index. Just grab the n'th element without any kind of
    // search.
    //
    assert ((nszMember[1]-'0') < iwsmag);
    iRv = nszMember[1]-'0';
    *qwsmagDest = qrgwsmag->rgwsmag[iRv];
    }

  else {
    while (iwsmag--) {

      // Currently must have both class and member names specified.
      //
      assert ((qwsmag->grf & (fWindowClass | fWindowMember)) == (fWindowClass | fWindowMember));

      if (!WCmpiSz (qwsmag->rgchMember, nszMember)) {

        // the membername matched what we sent in
        //
        *qwsmagDest = *qwsmag;
        iRv = qwsmag - (QWSMAG)&qrgwsmag->rgwsmag[0];
        break;
        }
      qwsmag++;
      }
    }

  UnlockGh (hrgwsmag);
  }

return iRv;
}
