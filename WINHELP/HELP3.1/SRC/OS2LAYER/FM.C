/*****************************************************************************
*                                                                            *
*  FM.c                                                                      *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Routines for manipulating FMs (File Monikers, equivalent to file names).  *
*  WINDOWS LAYER
*									     *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*  This is where testing notes goes.  Put stuff like Known Bugs here.        *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  RussPJ                                                    *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History: 
*
*  09 Aug 90 t-AlexC	Created
*  11/01/90  JohnSc     fixed allocation bug in FmNewSzDir
*  07 Nov 90 DavidFe	several routines rewritten to make better use of
*			memory and to remove unnecessary code.
*  11 Nov 90 RobertBu	Fixed problem when checking for a path
*  29 Nov 90 DavidFe	Made default directories functional
* 06-Mar-1991 RussPJ    Fixed 3.1 bug #977 - using RcMapOS2ErrW().
* 22-May-1991 JohnSc    fixed 3.1 bug #1133 (SnoopPath() bogosity)
*
*****************************************************************************/

#define H_LLFILE
#define H_ASSERT
#define H_MEM
#define H_STR
#define H_RC
#define NOMINMAX	/* don't redefine min and max macros */
#include <help.h>

#include <stdio.h>	/* for tempnam function */
#include <stdlib.h>	/* for _MAX_ constants & min and max macros*/
#include <dos.h>	/* for FP_OFF macros and file attribute constants */
#include <io.h>		/* for tell() and eof() */
#include <errno.h>	/* this shit is for chsize() */
#include <direct.h>	/* for getcwd */

_subsystem( os2_file );

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

/* OpenFile() Flags */
// REVIEW: does this make sense to use, or should we find the os2 headers?

#define OF_READ             0x0000
#define OF_WRITE            0x0001
#define OF_READWRITE        0x0002
#define OF_SHARE_COMPAT     0x0000
#define OF_SHARE_EXCLUSIVE  0x0010
#define OF_SHARE_DENY_WRITE 0x0020
#define OF_SHARE_DENY_READ  0x0030
#define OF_SHARE_DENY_NONE  0x0040
#define OF_PARSE            0x0100
#define OF_DELETE           0x0200
#define OF_VERIFY           0x0400
#define OF_CANCEL           0x0800
#define OF_CREATE           0x1000
#define OF_PROMPT           0x2000
#define OF_EXIST            0x4000
#define OF_REOPEN           0x8000


/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/
_private FM PASCAL FmNew( SZ sz );
_private SZ PASCAL SzGetDir( DIR dir, SZ sz );
_private static void PASCAL SnoopPath( SZ sz,
				       int * iDrive,
				       int * iDir,
				       int * iBase,
				       int * iExt);

/***************************************************************************
 *
 -  Name:	FmNewSzDir     
 -
 *  Purpose:	Create an FM describing the file "sz" in the directory "dir"
 *
 *  Arguments:	sz - filename ("File.ext"), 
 *			or partial pathname ("Dir\File.ext"),
 *			or full pathname ("C:\Dir\Dir\File.ext")
 *		dir - dirCurrent et al.
 *
 *  Returns:	the new FM, or fmNil if error
 *		sz is unchanged
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *	If sz is a simple filename, the FM is located in the specified dir
 *	If a drive is specified, dir is ignored
 *	An error is returned if a directory along the given path does
 *	not exist
 *
 ***************************************************************************/
_public FM PASCAL FmNewSzDir( SZ szPassed, DIR dir )

  {
  FM fm = fmNil;
  LH lh;
  SZ sz;
  int iDrive, iDir, iBase, iExt;
  int cb;

  rcIOError = rcSuccess;	// Clear error flag

  if ( szPassed == szNil || *szPassed == '\0' )
    {
    rcIOError = rcBadArg;
    return fmNil;
    }

  lh = LhAlloc(0, _MAX_PATH);
  AssertF(lh != lhNil);
  if (lh == lhNil)
    return fmNil;
  sz = (SZ) PLockLh(lh);

  cb = CbLenSz(szPassed);
  SnoopPath(szPassed, &iDrive, &iDir, &iBase, &iExt);

  if (*(szPassed + iBase) == '\0')   // no name
    {
    *sz = '\0';        // force error
    }
  
  else if ( *(szPassed + iDrive) || *(szPassed + iDir) == '\\' || *(szPassed + iDir) == '/' )
    {
    // there is a drive or a root slash so we're done
    SzCopy(sz, szPassed);
    }

  else
    {
    AssertF( ((dir & (dir-1)) == (WORD)0)	// one bit set
    	     && (dir & (dirCurrent|dirBookmark|dirAnnotate|dirTemp|dirHelp)));

    if (SzGetDir(dir, sz) == szNil)
      {
      UnlockLh(lh);
      FreeLh(lh);
      return fmNil;
      }

    SzNCat(sz, szPassed + iDir, max(0, iBase - iDir));
    SzNCat(sz, szPassed + iBase, max(0, iExt - iBase));
    SzNCat(sz, szPassed + iExt, max(0, cb - iExt));
    }

  // We've got all the parameters, now make the FM 
  fm = FmNew(sz);

  UnlockLh( lh );
  FreeLh( lh );

  return fm;
  }


/***************************************************************************
 *
 -  Name:  	FmNewExistSzDir      
 -
 *  Purpose:	Returns an FM describing a file that exists
 *
 *  Arguments:	sz - see FmNewSzDir
 		dir - DIR
 *
 *  Returns:	the new FM
 *
 *  Globals Used: rcIOError
 *
 *  +++
 *
 *  Notes:
 *	If sz is a rooted pathname, dir is ignored. Otherwise, all directories
 *	specified by dir are searched in the order of the dir* enum type.
 *
 ***************************************************************************/
_public FM PASCAL FmNewExistSzDir( SZ szPassed, DIR dir )

  {
  LH  lh;
  SZ  sz;
  FM  fm;
  int iDrive, iDir, iBase, iExt;
  int cb;

  rcIOError = rcSuccess;	// Clear error flag
  
  if (szPassed == szNil || *szPassed == '\0')
    {
    rcIOError = rcBadArg;
    return fmNil;
    }

  lh = LhAlloc(0, _MAX_PATH);
  AssertF(lh != lhNil);
  if (lh == lhNil)
    return fmNil;
  sz = (SZ) PLockLh(lh);

  cb = CbLenSz(szPassed);
  SnoopPath(szPassed, &iDrive, &iDir, &iBase, &iExt);

  if (*(szPassed + iBase) == '\0')	   // no name
    {
    rcIOError = rcBadArg;
    fm = fmNil;
    goto free_exit;
    }
  
  if ( *(szPassed + iDrive) || *(szPassed + iDir) == '\\' || *(szPassed + iDir) == '/' )
    {	  // drive or rooted path, so ignore dir
    fm = FmNew(szPassed);
    if (!FExistFm(fm))
      {
      DisposeFm(fm);
      rcIOError = rcNoExists;
      fm = fmNil;
      }
    goto free_exit;
    }
      
  else
    {
    DIR idir, xdir;

    for ( idir = dirFirst, fm = fmNil;
	  idir <= dirLast && fm == fmNil;
	  idir = idir << 1 )
      {
      xdir = dir & idir;
      if (xdir == dirPath)
	{
	/* search $PATH */
	// without a byte count, this gets both the base and extension
	_searchenv(szPassed + iBase, "PATH", sz);
	if (*sz != '\0')
	  {
	  fm = FmNew(sz);
	  }
	}
      else if (xdir)
	{
	if (SzGetDir(xdir, sz) != szNil)
	  {
	  SzNCat(sz, szPassed + iDir, max(0, iBase - iDir));
	  SzNCat(sz, szPassed + iBase, max(0, iExt - iBase));
	  SzNCat(sz, szPassed + iExt, max(0, cb - iExt));
	  fm = FmNew(sz);
	  if (fm == fmNil)
	    {
	    rcIOError = rcFailure;
	    }
	  else if (!FExistFm(fm))
	    {
	    DisposeFm(fm);
	    fm=fmNil;
	    }
	  }
	}
      } /* for */
    if ((rcIOError == rcSuccess) && (fm == fmNil))
      rcIOError = rcNoExists;
    }
  
free_exit:
  UnlockLh(lh);
  FreeLh(lh);

  return fm;
  }


/***************************************************************************
 *
 -  Name:        SzGetDir
 -
 *  Purpose:	returns the rooted path of a DIR
 *
 *  Arguments:	dir - DIR (must be one field only, and must be an actual dir -
 *			not dirPath)
 *		sz - buffer for storage (should be at least cchMaxPath)
 *
 *  Returns:	sz - fine
 *		szNil - OS Error (check rcIOError)
 *
 *  Globals Used: rcIOError
 *
 *  +++
 *
 *  Notes:
 *	It'd be nice, here and elsewhere, to have a module that deals with handles to
 *	strings, so I don't have to worry about how long they are.  It
 *	seems like a waste to have to allocate space for MaxPath + Max-each
 *	of the parts on the stack, but oh well for now.
 *	This module would have functions like HszCopy and HszCat, and
 *	dynamically resize the strings.
 *
 ***************************************************************************/
_public SZ PASCAL SzGetDir( DIR dir, SZ sz )

  {
  INT i=0;
  QCH qch;
  char szBuf[cchMaxPath];
  
  switch (dir)
    {
    case dirCurrent:
      if (getcwd(szBuf, cchMaxPath) == NULL)
        {
        switch (errno)
         {
         case ENOMEM:
           rcIOError = rcOutOfMemory;
           break;

         case ERANGE:
           rcIOError = rcBadArg;
           break;

         default:
           rcIOError = rcFailure;
         }
	sz = szNil;
	}
      SzCopy(sz, szBuf);  // copy it out of the near space buffer
        
      break;

    case dirBookmark:
    case dirAnnotate:
    case dirHelp:
      // These 3 cases are not supported on this platform since there is
      // no really obvious place to put them and HC (the only thing that
      // currently runs in OS2) doesn't use them anyway.
      AssertF(fFalse);
      rcIOError = rcBadArg;
      break;
    
    default:
      rcIOError = rcBadArg;
      break;
    }

  AssertF(*sz!='\0');
  for (qch=sz;*qch!='\0';++qch);
  if (*(qch-1)!='\\')	  // if it doesn't end with a slash
    {
    *qch++='\\';	  // add one
    *qch='\0';
    }
  AssertF(*qch=='\0');

  return sz;
  }



/***************************************************************************
 *
 -  Name:       FmNewTemp 
 -
 *  Purpose:	Create a unique FM for a temporary file
 *
 *  Arguments:	none
 *
 *  Returns:	the new FM, or fmNil if failure
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public FM PASCAL FmNewTemp( void )

  {
  char * sz;
  FM fm;

  sz = tempnam( "", "~hc" );
  if (sz == szNil)
    return fmNil;

  fm = FmNew(sz);
  free(sz);

  return fm;
  }


/***************************************************************************
 *
 -  Name: 	FmNewSameDirFmSz
 -
 *  Purpose:	Makes a new FM to a file called sz in the same directory
 *		as the file described by fm.
 *
 *  Arguments:	fm - original fm
 *		sz - new file name (including extention, if desired)
 *
 *  Returns:	new FM
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public FM PASCAL FmNewSameDirFmSz( FM fm, SZ szName )

  {
  LH  lh;
  SZ  sz;
  QAFM qafm = (QAFM)QLockGh( (GH) fm );
  FM  fmNew;
  int iDrive, iDir, iBase, iExt;

  if (qafm == qafmNil)
    {
    rcIOError = rcFailure;
    return fmNil;
    }

  lh = LhAlloc(0, _MAX_PATH);
  AssertF(lh != lhNil);
  if (lh == lhNil)
    return fmNil;
  sz = (SZ) PLockLh(lh);

  SnoopPath(qafm->rgch, &iDrive, &iDir, &iBase, &iExt);

  // with no byte count this will also move the extension
  SzNCat(sz, qafm->rgch, iBase);
  SzCat(sz, szName);

  fmNew = FmNew(sz);

  UnlockLh(lh);
  FreeLh(lh);

  return fmNew;
  }


/***************************************************************************
 *
 -  Name:    	FmNew    
 -
 *  Purpose:	Allocate and initialize a new FM
 *
 *  Arguments:	sz - filename string
 *
 *  Returns:	FM (handle to fully canonicalized filename)
 *
 *  Globals Used: rcIOError
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_private FM PASCAL FmNew( SZ sz )

  {
  LH   lhDest;
  SZ   szDest;
  QAFM qafm;
  FM   fm = (FM)GhAlloc(GMEM_MOVEABLE, (size_t)sizeof(AFM));
  
  if (fm == fmNil)
    {
    rcIOError = rcFailure;
    return fmNil;
    }

  lhDest = LhAlloc(0, _MAX_PATH);
  AssertF(lhDest != lhNil);
  if (lhDest == lhNil)
    return fmNil;
  szDest = (SZ) PLockLh(lhDest);

  qafm = QLockGh((GH)fm);
  /* Canonicalize filename */
  if (_fullpath(szDest, sz, cchMaxPath) == NULL)
    {
    FreeGh(fm);
    fm = fmNil;
    }
  else
    {
    SzCopy(qafm->rgch, szDest);      // save into the fm
    UnlockGh((GH)fm);
    fm = (FM)GhResize(fm, GMEM_MOVEABLE, (LONG)strlen(szDest)+1);
    }

  UnlockLh(lhDest);
  FreeLh(lhDest);

  return fm;
  }


/***************************************************************************
 *
 -  DisposeFm
 -
 *  Purpose
 *    You must call this routine to free the memory used by an FM, which
 *    was created by one of the FmNew* routines
 *
 *  Arguments
 *    fm - original FM
 *
 *  Returns
 *    nothing
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public VOID PASCAL DisposeFm ( FM fm)

  {
  if (fm != fmNil)
    {
    FreeGh ((GH)fm);
    }
  }


/***************************************************************************
 *
 -  Name:        FmCopyFm
 -
 *  Purpose:	return an FM to the same file as the passed one
 *
 *  Arguments:	fm
 *
 *  Returns:	FM - for now, it's a real copy.  Later, we may implement caching
 *				and counts.
 *				If fmNil, either it's an error (check WGetIOError()) or the 
 *				original fm was nil too
 *
 *  Globals Used:	rcIOError (indirectly)
 *	
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public FM PASCAL FmCopyFm( FM fmSrc )

  {
  FM fmDest;
  QAFM qafmSrc, qafmDest;

  if (fmSrc == fmNil)
    return fmNil;

  qafmSrc = (QAFM)QLockGh((GH)fmSrc);
  fmDest = (FM)GhAlloc(GMEM_MOVEABLE, (size_t)CbLenSz(qafmSrc->rgch) + 1);
  if (fmDest == fmNil)
    {
    rcIOError = rcOutOfMemory;
    UnlockGh((GH)fmSrc);
    return fmNil;
    }

  qafmDest = (QAFM)QLockGh((GH)fmDest);
  SzCopy(qafmDest->rgch, qafmSrc->rgch);

  UnlockGh((GH)fmSrc);
  UnlockGh((GH)fmDest);

  rcIOError = rcSuccess;
  return fmDest;
  }


/***************************************************************************
 *
 -  Name:        FExistFm
 -
 *  Purpose:	Does the file exist?
 *
 *  Arguments:	FM
 *
 *  Returns:	fTrue if it does
 *		fFalse if it doesn't, or if there's an error
 *		(call _ to find out what error it was)
 *
 *  Globals Used: rcIOError
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public BOOL PASCAL FExistFm( FM fm )

  {
  QAFM qafm;
  BOOL fExist;

  qafm = QLockGh((GH)fm);
  
  fExist  = (access(qafm->rgch, 0) == 0);

  if (!fExist)
    {
    rcIOError = (errno == ENOENT) ? rcSuccess : rcNoPermission;
    }
  else
    {
    rcIOError = rcSuccess;
    }

  UnlockGh((GH)fm);
  return fExist;
  }


/***************************************************************************
 *
 -  CbPartsFm        
 -
 *  Purpose:
 *    	Before calling szPartsFm, call this routine to find out how much 
 *	space to allocate for the string.
 *
 *  Arguments:
 *	FM - the File Moniker you'll be extracting the string from
 *	INT iPart - the parts of the full pathname you want
 *	
 *  Returns:
 *	The length in bytes of the string specified by iPart of the filename 
 * 	of FM, or -1 if error
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public SHORT PASCAL CbPartsFm( FM fm, SHORT iPart)

  {
  char rgch[_MAX_PATH];

  if (!FValidFm(fm))
    return -1;

  (void)SzPartsFm(fm, rgch, _MAX_PATH, iPart);

  return (CbLenSz(rgch) + 1);	// add space for the null
  }


/***************************************************************************
 *
 -  SzPartsFm        
 -
 *  Purpose:
 *    	Extract a string from an FM
 *
 *  Arguments:
 *	FM - the File Moniker you'll be extracting the string from
 * 	SZ szDest - destination string
 *	INT cbDest - bytes allocated for the string
 *	INT iPart - the parts of the full pathname you want
 *	
 *  Returns:
 *	szDest, or szNil if error (?)
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public SZ PASCAL SzPartsFm( FM fm, SZ szDest, INT cbDest, INT iPart )

  {
  QAFM	qafm;
  int	iDrive, iDir, iBase, iExt;
  int	cb;

  AssertF(FValidFm(fm));
  if (!FValidFm(fm))
    {
    rcIOError = rcBadArg;
    return szNil;
    }

  qafm = (QAFM) QLockGh(fm);

  // special case so we don't waste effort
  if (iPart == partAll)
    {
    SzNCopy(szDest, qafm->rgch, cbDest);
    return szDest;
    }

  SnoopPath(qafm->rgch, &iDrive, &iDir, &iBase, &iExt);

  *szDest = '\0';

  if ((iPart & partDrive) && (*(qafm->rgch + iDrive) != '\0'))
    {
    cb = max(0, iDir - iDrive);
    SzNCat(szDest, qafm->rgch + iDrive, min(cb, cbDest));
    cbDest -= cb;
    }

  if ((iPart & partDir) && (*(qafm->rgch + iDir) != '\0'))
    {
    cb = max(0, iBase - iDir);
    SzNCat(szDest, qafm->rgch + iDir, min(cb, cbDest));
    cbDest -= cb;
    }

  if ((iPart & partBase) && (*(qafm->rgch + iBase) != '\0'))
    {
    cb = max(0, iExt - iBase);
    SzNCat(szDest, qafm->rgch + iBase, min(cb, cbDest));
    cbDest -= cb;
    }

  if ((iPart & partExt) && (*(qafm->rgch + iExt) != '\0'))
    {
    cb = CbLenSz(qafm->rgch) - iExt;
    SzNCat(szDest, qafm->rgch + iExt, cbDest);
    }

  UnlockGh((GH)fm);

  return szDest;
  }


/***************************************************************************
 *
 -  Name:     	FSameFmFm   
 -
 *  Purpose:	Compare two FM's
 *
 *  Arguments:	fm1, fm2
 *
 *  Returns:	fTrue or fFalse
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_public BOOL PASCAL FSameFmFm( FM fm1, FM fm2 )

  {
  QAFM qafm1;
  QAFM qafm2;
  BOOL fSame;

  if (fm1 == fmNil || fm2 == fmNil)
    return fFalse;

  qafm1 = QLockGh(fm1);
  qafm2 = QLockGh(fm2);
  fSame = WCmpSz(qafm1->rgch, qafm2->rgch) == 0;
  UnlockGh(fm1);
  UnlockGh(fm2);

  return fSame;
  }


/***************************************************************************
 *
 -  Name: SnoopPath()
 -
 *  Purpose:
 *    Looks through a string for the various components of a file name and
 *    returns the offsets into the string where each part starts.
 *
 *  Arguments:
 *    sz      - string to snoop
 *    *iDrive - offset for the drive specification if present
 *    *iDir   - offset for the directory path if present
 *    *iBase  - offset to the filename if present
 *    *iExt   - offset to the extension (including dot) if present
 *
 *  Returns:
 *    sets the index parameters for each respective part.  the index is set
 *    to point to the end of the string if the part is not present (thus
 *    making it point to a null string).
 *
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_private static void PASCAL
SnoopPath( SZ sz, int *iDrive, int *iDir, int *iBase, int *iExt)

  {
  int	i = 0, iEmpty = CbLenSz(sz);
  BOOL	fDir = fFalse;

  *iDrive = *iExt = iEmpty;
  *iDir = *iBase = 0;

  while (*(sz + i))
    {
    switch (*(sz + i))
      {
      case ':':
	*iDrive = 0;
	*iDir = i + 1;
	*iBase = i + 1;
	break;

      case '/':
      case '\\':
	fDir = fTrue;
	*iBase = i + 1;
	*iExt = iEmpty;
	break;

      case '.':
	*iExt = i;
	break;

      default:
	break;

      }
    i++;
    }

  if (!fDir)
    *iDir = i;
  else if (*iBase == '.')
    *iExt = iEmpty;
  }


/***************************************************************************
 *
 -  Name:	TestFm
 -
 *  Purpose:	Test Driver for FMs and FIDs
 *
 *  Arguments:	void
 *
 *  Returns:	void
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:	Debug only; called from debug menu
 *
 ***************************************************************************/

#ifdef DEBUG
_public VOID PASCAL TestFm(void)

  {

  FID	  fid1;
  FID	  fid2;
  FID	  fid3;
  FM	  fm1;
  FM	  fm2;
  ULONG   lcb;
  char  sz1[100] = "This is a test of file number one";
  char  sz2[100] = "This is a test for file number two.";
  char  sz3[255];
  
#define Die(x)	  { return; }

  fm1 = FmNewSzDir("Test1", dirCurrent);
  if (fm1 == fmNil)
    Die("1");

  fm2 = FmNewSzDir("Test2", dirCurrent);
  if (fm2 == fmNil)
    Die("2");
  
  fid1 = FidCreateFm(fm1, wReadWrite, 0);
  if (fid1 == fidNil)
    Die("3");

  fid2 = FidCreateFm(fm2, wReadWrite, 0);
  if (fid2 == fidNil)
    Die("4");

  if (RcCloseFid(fid1))
    Die("5");

  fid1 = FidOpenFm(fm1, wReadWrite);
  if (fid1 == fidNil)
    Die("6");

  fid3 = FidCreateFm(fm2, wReadWrite, 0);
  if (fid3 != fidNil)
    Die("7");

  lcb = LcbWriteFid(fid1, sz1, strlen(sz1));
  if (lcb == -1L)
    Die("8");

  lcb = LcbWriteFid(fid2, sz2, strlen(sz2));
  if (lcb == -1L)
    Die("9");

  if (RcCloseFid(fid1))
    Die("A");

  fid1 = FidOpenFm(fm1, wReadWrite);
  if (fid1 == fidNil)
    Die("B");

  lcb = LcbReadFid(fid1, sz3, strlen(sz1));
  if (lcb != (ULONG)(sz1[0] + 1))
    Die("C");

  if (!FEofFid(fid1))
    Die("D");

  lcb = LSeekFid(fid2, 0L, wSeekSet);
  if (lcb)
    Die("E");

  lcb = LcbReadFid(fid2, sz3, strlen(sz2)/2);
  if (lcb != strlen(sz2)/2)
    Die("F");

  lcb = LSeekFid(fid2, 14L, wSeekSet);
  if (lcb != 14L)
    Die("G");

  if (lcb != (ULONG)LTellFid(fid2))
    Die("H");

  lcb = LcbReadFid(fid2, sz3, strlen(sz2));
  if (lcb != strlen(sz2) - 13)
    Die("I");

  if (RcCloseFid(fid1))
    Die("J");

  if (RcUnlinkFm(fm1))
    Die("K");

  fid1 = FidOpenFm(fm1, wReadWrite);
  if (fid1 != fidNil)
    Die("L");

  if (RcCloseFid(fid2))
    Die("M");

  if (RcUnlinkFm(fm2))
    Die("N");

  if ((fm1 = FmNewTemp()) == fmNil)
    Die("O");

  fid1 = FidCreateFm(fm1, wReadWrite, 0);
  if (fid1 == fidNil)
    Die("P");

  if (RcCloseFid(fid1))
    Die("Q");

  if (RcUnlinkFm(fm1))
    Die("R");


    {
    FM	  fm;
    SHORT cb;
    SZ sz;

    fm = FmNewSzDir( "Fred", dirNil );
    if (fm != fmNil)
      Die("S");
    DisposeFm(fm);

    fm = FmNewSzDir( "Barney", dirCurrent );
    if (fm == fmNil)
      Die("T");
    DisposeFm(fm);

    fm = FmNewSzDir( "Bookmark", dirBookmark );
    if (fm == fmNil)
      Die("U");
    DisposeFm(fm);

    fm = FmNewSzDir( "Annotate", dirAnnotate );
    if (fm == fmNil)
      Die("V");
    DisposeFm(fm);

    fm = FmNewSzDir( "NearApp", dirHelp );
    if (fm == fmNil)
      Die("W");
    DisposeFm(fm);
  
    fm = FmNewSzDir( "Path", dirPath );
    if (fm != fmNil)
      Die("X");
    DisposeFm(fm);
    
    fm = FmNewSzDir( "All", dirAll );
    if (fm != fmNil)
      Die("Y");
    DisposeFm(fm);

    fm = FmNewExistSzDir( "foo.1", dirBookmark );
    if (fm != fmNil)
      Die("Z");
    DisposeFm(fm);

    fm = FmNewExistSzDir( "foo.2", dirNil );
    if (fm != fmNil)
      Die("10");
    DisposeFm(fm);

    fm = FmNewExistSzDir( "foo.3", dirAll );
    if (fm != fmNil)
      Die("11");
    DisposeFm(fm);
    
    fm = FmNewTemp();
    if (fm == fmNil)
      Die("12");
    DisposeFm(fm);
  
    cb = CbPartsFm( fm, partAll );
    if (cb == -1)
      {
      Die("14");
      }
    else
      {
      sz = (char *)malloc((size_t)cb);
      if ( SzPartsFm( fm, sz, cb, partAll ) == szNil )
	{
	Die("15");
	}
      else
	{
	// WinPrintf(sz);
	}
      free(sz);
      }
  
    fm1 = FmNewSameDirFmSz( fm, "foo.4" );
    if (fm1 == fmNil)
      Die("16");
  
    if (FSameFmFm(fm1, fm))
      Die("17");
    if (!FSameFmFm(fm1, fm1))
      Die("18");
/*
if (!FValidFm(fm1))
    Die("19");
*/

    DisposeFm(fm);
    DisposeFm(fm1);

    }
  }
#endif /* DEBUG */
