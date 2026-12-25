/***************************************************************************
 *  VERPRIV.H
 *
 *		Private include file for the version stamping API.  Includes
 *		WINDOWS.H if this is being made to be a DLL.
 *
 ***************************************************************************/

#ifndef VERPRIV_H
#define VERPRIV_H

#include <stdlib.h>

#ifndef LIB
#undef NULL
#define NOCOMM
#include <windows.h>
#else
#undef NULL
#define NULL		0
#undef TRUE
#define TRUE		1
#undef FALSE
#define FALSE		0
#endif

#include "ver.h"

/* ----- Symbols ----- */
#ifndef NOEXPORT
#define NOEXPORT static
#endif

/* ----- FileOpen/FileSeek symbols ----- */
#ifdef LIB
#define O_RDONLY		0x00
#define O_DENYNONE		0x20
#endif

#define SEEK_START		0
#define SEEK_CURRENT	1
#define SEEK_END		2

/* ----- Function prototypes ----- */
#ifdef LIB

typedef void VOID;
typedef WORD FAR * LPWORD;

	int PASCAL FileOpen(				/* Opens existing files */
		char FAR *lpstrName,
		WORD wMode);

	int PASCAL FileClose(				/* Closes open files */
		int fh);

	SHORT PASCAL FileRead(				/* Reads into far buffer <64K */
		int fh,
		void FAR *pData,
		WORD cBytes);

	LONG PASCAL FileSeek(				/* Same as lseek() */
		int fh,
		LONG lOffset,
		int pType);
#else
#define FileClose(a) 		LZClose(a)
#define FileRead(a, b, c)	LZRead((a), (b), (c))
#define FileSeek(a, b, c)	LZSeek((a), (b), (c))

extern HANDLE hInst;

extern WORD (FAR PASCAL *lpfnIsROMModule)(LPSTR, BOOL);
#define IsROMModule(theName,theSelector) (lpfnIsROMModule ? (*lpfnIsROMModule)((theName), (theSelector)) : FALSE)
#endif

#endif /* VERPRIV_H */


