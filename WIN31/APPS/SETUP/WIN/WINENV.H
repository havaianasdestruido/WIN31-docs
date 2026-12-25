/* winenv.h
 *
 * Standard Windows environment types, macros etc.
 *
 * This file includes (and therefore replaces) <windows.h> and an analog of
 * <winexp.h>.  The following macros are also defined:
 *    dprintf(), WinAssert(), WinEval()
 *
 */

#define WIN31 TRUE  // needed for  SystemParametersInfo() call.

#define USECOMM
#define NOCREATESTRUCT	/* typedef CREATESTRUCT */
#define NOFONT		/* typedef FONT and associated routines */
#define NOGDICAPMASKS	/* CC_*, LC_*, PC_*, CP_*, TC_*, RC_ */
#define NOKANJI		/* Kanji support stuff. */
#define NOKEYBOARDINFO	/* keyboard information functions */
#define NOLANGUAGE	/* 3.0 language-dependent text functions */
#define NOMETAFILE	/* typedef METAFILEPICT */
#define NOREGION	/* typedef HRGN and associated routines */
#define NOSOUND		/* Sound driver routines */

#include <windows.h>
#include "wprintf.h"


#ifndef NOLSTRING
    LPSTR	far PASCAL lstrbscan( LPSTR, LPSTR );
    LPSTR	far PASCAL lstrbskip( LPSTR, LPSTR );
#endif

#ifndef NOLFILEIO
    int 	far PASCAL OpenPathname( LPSTR, int );
#endif

/* flags for _lseek */
#define  SEEK_CUR 1
#define  SEEK_END 2
#define  SEEK_SET 0

#ifdef DEBUG
   BOOL    __f;
   extern  int FAR _Assert(PSTR,int);
	extern  BOOL fDebug;
   #define DPRINTF(fstr) {if (fDebug) WinPrintf fstr;}
   #define WinAssert(exp) ((exp) ? 0 : _Assert(__FILE__,__LINE__))
   #define WinAssertE(exp) ((exp) ? 0 : _Assert(__FILE__,__LINE__))
   #define WinEval(exp) (__f=(exp),WinAssert(__f),__f)
#else
   #define DPRINTF(fstr) ;
   #define WinAssert(exp)   0
   #define WinAssertE(exp)  (exp)
   #define WinEval(exp)     (exp)
#endif

#ifdef DEBUG
   #define INT1()    _asm { int 1 }
#else
   #define INT1()
#endif

/*
 *  macros used to define functions:
 *
 *	EXPORT	    - This function can be called from external to this DLL
 *		      but be sure to list it in you DEF file!
 *
 *	PUBLIC	    - This function can be called from another file
 *
 *	PRIVATE     - This function can only be called from inside this file
 *
 *  eg	  int EXPORT foo();
 */

#define EXPORT	    FAR  PASCAL
#define PUBLIC	    FAR  PASCAL
#define PRIVATE     NEAR PASCAL


