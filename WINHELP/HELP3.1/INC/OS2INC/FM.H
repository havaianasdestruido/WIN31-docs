/*****************************************************************************
*                                                                            *
*  FM.h                                                                     *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*    Header file for...							     *
*    Low-level file routines dealing with FMs (cookies to file names).       *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*  This is where testing notes goes.  Put stuff like Known Bugs here.        *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  t-AlexC (Alex Chaffee)                                    *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:  Unreleased                                      *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 06/29/90 by t-AlexC
*
*  08/6/90  t-AlexC	Ported to Windows
*
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define fmNil ((FM)0)
#define qafmNil ((QAFM)0)

/*
    When creating an FM (in other words, specifying the location of a new 
    or extant file), the caller must specify the directory in which that file 
    is located.  There are a finite number of directories available to Help.  
    These are:
*/
#define dirNil	    0x00	// No directory specified
#define dirCurrent  0x01	// Whatever the OS thinks the current dir. is
#define dirBookmark 0x02	// Wherever the Bookmark file lives
#define dirAnnotate 0x04	// Wherever the Annotation file lives
#define dirTemp	    0x08	// The directory temporary files are created in
#define dirHelp	    0x10	// Wherever the Help Application lives
#define dirSystem   0x20	// Possibly the App dir, possibly ignored
#define dirPath     0x80	// The standard set of directories to be searched (the $PATH variable in DosLand, the PMSP in MacLand)
#define dirAll	    0xFF	// Search all directories, in the above order
#define dirFirst dirCurrent	// The lowest bit that can be set
#define dirLast	    dirPath	// The highest bit that can be set

/*
    To specify which parts of a full filename you want to extract, add 
    (logical or) the following part codes:
*/
#define partNone	0x00	// return nothing
#define partDrive	0x01	// D:	     Vol
#define partDir 	0x02	//   dir\dir\ 	 :dir:dir:
#define partBase	0x04	//	  basename    filename
#define partExt 	0x08	//		  .ext	    <usu. nothing>
#define partAll		0xFF

/*
   max. string lengths of file names
*/
#define cchMaxPath	260	// = _MAX_PATH in <stdlib.h> (which is not #included here)

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

/*
    An FM is a magic cookie which refers to some structure describing the 
    location of a file, including the volume/drive, path, and filename.
*/

typedef struct {
	char rgch[cchMaxPath];		// Fully canonicalized pathname	
//	short wCount;			// for FM caching; number of references
} AFM;					// RAllocation of FMS
typedef AFM FAR *QAFM;

typedef HANDLE FM;			// Handle to an AFM
typedef WORD DIR;	// Help directory flag

/*****************************************************************************
*                                                                            *
*                            Variables 		                             *
*                                                                            *
*****************************************************************************/

extern RC PASCAL rcIOError;    // defined in FID.c

/*****************************************************************************
*                                                                            *
*                                Macros                                      *
*                                                                            *
*****************************************************************************/
#define FValidFm(fm)	((fm)!=fmNil)


/* The VerifyFm() macro asserts that an FM may be disposed of, without
 * actually disposing of it.
 */
#ifdef DEBUG
_public
#define VerifyFm( fm )   AssertF( fm == fmNil || FCheckGh( (GH) fm ) )
#else
_hidden
#define VerifyFm( fm )
#endif

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/
FM PASCAL FmNewSzDir ( SZ sz, DIR dir );
FM PASCAL FmNewExistSzDir ( SZ sz, DIR dir );
FM PASCAL FmNewGetExist ( HWND hwndParent, SZ szTemplate, SZ szPrompt );
FM PASCAL FmNewGetNew ( HWND hwndParent, SZ szTemplate, SZ szPrompt, SZ szName );
FM PASCAL FmNewTemp ( void );
FM PASCAL FmNewSameDirFmSz ( FM fm, SZ szName );
VOID PASCAL DisposeFm ( FM fm);
FM PASCAL FmCopyFm( FM fm );
BOOL PASCAL FExistFm( FM fm );
SHORT PASCAL CbPartsFm( FM fm, INT iPart);
SZ PASCAL SzPartsFm( FM fm, SZ szDest, INT cbDest, INT iPart );
BOOL PASCAL FSameFmFm ( FM fm1, FM fm2 );
// BOOL PASCAL FValidFm ( FM fm );
 
#ifdef DEBUG
VOID PASCAL TestFm(void);
#endif

/* EOF */
