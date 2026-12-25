/* DOS macros and globals */

#pragma message("Using the DOS translation of the common macros.")

#ifndef DOSONLY
#pragma message("\n****************************************************************************\n")
#pragma message("Hey!  I think you meant to use the Windows translation of the common macros!")
#pragma message("\n****************************************************************************\n")
#endif

#include "fcntl.h"
#include "dos.h"

#ifndef NULL
   #if (_MSC_VER >= 600)
      #define NULL   ((void *)0)
   #elif (defined(M_I86SM) || defined(M_I86MM))
      #define NULL   0
   #else
      #define NULL   0L
   #endif
#endif

#define FALSE     0
#define TRUE      1

#define NEAR      _near
#define FAR       _far
#define PASCAL    _pascal
#define VOID      void

#define MAKELONG(a,b)  ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define LOWORD(l)      ((WORD)(l))
#define HIWORD(l)      ((WORD)(((DWORD)(l) >> 16) & 0xFFFF))
#define LOBYTE(w)      ((BYTE)(w))
#define HIBYTE(w)      (((WORD)(w) >> 8) & 0xFF)
#define MAKEINTRESOURCE(i)  (LPSTR)((DWORD)((WORD)(i)))


typedef long            LONG;
typedef unsigned char   BYTE;
typedef unsigned char  *PBYTE;
typedef unsigned short  WORD;
typedef unsigned long   DWORD;
typedef int             BOOL;
typedef char           *PSTR;
typedef char NEAR      *NPSTR;
typedef char FAR       *LPSTR;
typedef int  FAR       *LPINT;
typedef void FAR       *LPTR;

typedef unsigned int       UINT;


int         _ret;
unsigned    _error;

/* These macros are for near heap only */

#define FOPEN(sz)                ((_ret=-1),(_error=_dos_open(sz,O_RDONLY,&_ret)),_ret)
#define FCREATE(sz)              ((_ret=-1),(_error=_dos_creat(sz,_A_NORMAL,&_ret)),_ret)
#define FCLOSE(fh)               ((_error=_dos_close(fh)))
#define FREAD(fh,buf,len)        ((_error=_dos_read(fh,buf,len,&_ret)),_ret)
#define FWRITE(fh,buf,len)       ((_error=_dos_write(fh,buf,len,&_ret)),_ret)
#define FSEEK(fh,off,i)          lseek(fh,(long)(off),i)
#define FERROR()                 _error

#define ALLOC(n)                 malloc(n)
#define FREE(p)                  free(p)
#define SIZE(p)                  _msize(p)
#define REALLOC(p,n)             realloc(p,n)

/* here are some macros for allocating and freeing far heap space */

#define FALLOC(n)                Myfmalloc(n)
#define FFREE(p)                 Myffree(p)
#define FREALLOC(p,n)            Myfrealloc(p,n)


#define MK_FP(s,o)   ((void far *)(((WORD)(o)) | ((DWORD)((WORD)(s))) << 16))

#if 0
#define FALLOC(n)                _fmalloc(n)
#define FFREE(n)                 _ffree(n)
#define FREALLOC(p,n)            _frealloc(p,n)
#endif


/* Some common translations macros                                */
#define SPRINTF                  sprintf
#define STRUPR                   strupr















































