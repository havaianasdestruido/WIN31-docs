/*
** common.h - housekeeping for Lempel-Ziv compression / expansion DOS
**            command-line programs, DOS static library module, and Windows
**            DLL
**
** Author:  DavidDi
*/


// Headers
///////////

#ifdef LZA_DLL
#include <windows.h>
#include <lzexpand.h>
#else
#include <lzdos.h>
#endif

#include "translat.h"


// Set up type for function argument pointers.
#ifdef LZA_DLL
#define ARG_PTR         FAR
#else
#define ARG_PTR         // nada
#endif


// Constants
/////////////

#define chEXTENSION_CHAR      '_'
#define pszEXTENSION_STR      "_"
#define pszNULL_EXTENSION     "._"

#define MAX_FILE_SPEC_LEN     128      // maximum length of a command-line
                                       // file specification

#define NOTIFY_START_COMPRESS 0        // file processing notifications
#define NOTIFY_START_EXPAND   1        //
#define NOTIFY_START_COPY     2        //

#define BLANK_ERROR           0        // error condition requiring no error
                                       // message display


// Types
/////////

// Callback notification procedure.
typedef BOOL (*NOTIFYPROC)(char ARG_PTR *pszSource, char ARG_PTR *pszDest,
                           WORD wProcessFlag);


// Macros
//////////

#define FOREVER   for(;;)

#ifndef MAX
#define MAX(a, b)             (((a) > (b)) ? (a) : (b))
#endif

#ifndef MIN
#define MIN(a, b)             (((a) < (b)) ? (a) : (b))
#endif


// Prototypes
//////////////

// compress.c
extern int Compress(NOTIFYPROC pfnNotify, char ARG_PTR *pszSource,
                    char ARG_PTR *pszDest, BYTE byteAlgorithm,
                    BOOL bDoRename);

// expand.c
extern int Expand(NOTIFYPROC pfnNotify, char ARG_PTR *pszSource,
                  char ARG_PTR *pszDest, BOOL bDoRename);
extern int ExpandOrCopyFile(int doshSource, int doshDest);

// dosdir.asm
extern int GetCurDrive(void);
extern int GetCurDir(LPSTR lpszDirBuf);
extern int SetDrive(int wDrive);
extern int SetDir(LPSTR lpszDirName);
extern int IsDir(LPSTR lpszDir);
extern int IsRemoveable(int wDrive);

// utils.c
extern char ARG_PTR *ExtractFileName(char ARG_PTR *pszPathName);
extern char ARG_PTR *ExtractExtension(char ARG_PTR *pszFileName);
extern void MakePathName(char ARG_PTR *pszPath, char ARG_PTR *pszFileName);
extern char MakeCompressedName(char ARG_PTR *pszFileName);
extern void MakeExpandedName(char ARG_PTR *pszFileName,
                             BYTE byteExtensionChar);
extern int CopyDateTimeStamp(int doshFrom, int doshTo);
#ifndef LZA_DLL
   extern void far *MyDOSFarAlloc(unsigned int sizeLengthInBytes);
   extern void MyDOSFarFree(void far *lpOldPointer);
#endif

