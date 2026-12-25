/* winenv.h
 *
 * Standard Windows environment types, macros etc.
 *
 * This file includes (and therefore replaces) <windows.h> and an analog of
 * <winexp.h>.  The following macros are also defined:
 *    dprintf(), WinAssert(), WinEval()
 *
 */

#define NOKANJI		/* Kanji support stuff. */
#define NOKEYBOARDINFO	/* keyboard information functions */
#define NOLANGUAGE	/* 3.0 language-dependent text functions */
#define NOMETAFILE	/* typedef METAFILEPICT */
#define NOREGION	/* typedef HRGN and associated routines */
#define NOSOUND		/* Sound driver routines */

#define WIN31		1

#include "windows.h"

typedef unsigned long ULONG;

#ifdef DEBUG
        BOOL    __f;
        extern  int FAR _Assert(PSTR,int);
	extern  BOOL fDebug;
        #define dprintf if (fDebug) WinPrintf
        #define WinAssert(exp)                          \
                ((exp) ? 0 : _Assert(__FILE__,__LINE__))
        #define WinEval(exp) (__f=(exp),WinAssert(__f),__f)
#else
        #define dprintf if (0) ((int (*)(char *, ...)) 0)
        #define WinAssert(exp) 0
        #define WinEval(exp) (exp)
#endif

/*
 *  macros used to define functions:
 *
 *	EXPORT	    - This function can be called from external to this DLL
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
