/* Windows macros */

#pragma message("Using the Windows translation of the common macros.")

#ifdef DOSONLY
#pragma message("\n************************************************************************\n")
#pragma message("Hey!  I think you meant to use the DOS translation of the common macros!")
#pragma message("\n************************************************************************\n")
#endif

#define FOPEN(sz)                _lopen(sz,READ)
#define FCREATE(sz)              _lcreat(sz,0)
#define FCLOSE(fh)               _lclose(fh)
#define FREAD(fh,buf,len)        _lread(fh,buf,len)
#define FWRITE(fh,buf,len)       _lwrite(fh,buf,len)
#define FSEEK(fh,off,i)          _llseek(fh,(DWORD)off,i)
#define FERROR()                 0

#define ALLOC(n)                 (VOID *)LocalAlloc(LPTR,n)
#define FREE(p)                  LocalFree((HANDLE)p)
#define SIZE(p)                  LocalSize((HANDLE)p)
#define REALLOC(p,n)             LocalRealloc((HANDLE)p,n,LMEM_MOVEABLE)

/* here are some macros for allocating and freeing far heap space */

#define FALLOC(n)                (VOID FAR *)MAKELONG(0, GlobalAlloc(GPTR, (DWORD)n))
#define FFREE(n)                 GlobalFree((HANDLE)HIWORD((LONG)n))
#define FREALLOC(p,n)            (VOID FAR *)MAKELONG(0, GlobalReAlloc((HANDLE)HIWORD((LONG)p),n,GPTR))

#define SPRINTF                  wsprintf
#define STRUPR                   AnsiUpper

/* Externs used only in the windows code. */

extern char *pszSPACE;

