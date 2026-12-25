/******************************Module*Header*******************************\
* Module Name: fd_file.h
*
* Created: 05-Dec-1989 10:58:34
* Author: Jean-francois Peyroux [jeanp]
*
* Copyright (c) 1989 Microsoft Corporation
*
*
* Simulation of stdio.h
*
\**************************************************************************/
#ifdef    M_I386

#define   APISHORT	  ULONG

#else

#define   APISHORT        USHORT

#endif

// Library

#define  EOF	 (-1)

#define	 SEEK_SET 0
#define  SEEK_CUR 1
#define  SEEK_END 2

#define  O_RDONLY 0x0000  /* open for reading only */
#define  O_WRONLY 0x0001  /* open for writing only */
#define  O_RDWR   0x0002  /* open for reading and writing */
#define  O_APPEND 0x0008  /* writes done at eof */

#define  OF_SHARE_DENY_WRITE 0x0020
#define  OF_SHARE_EXCLUSIVE  0x0010

#define  O_CREAT  0x0100  /* create and open file */
#define  O_TRUNC  0x0200  /* open and truncate */
#define  O_EXCL   0x0400  /* open only if file doesn't already exist */

#ifndef  WINDOWS

/*
* OS2 file managment
*/

#define  PFILE	 HFILE

static APISHORT usAction;
static HFILE	hfClient;
static APISHORT uscBytes;
static ULONG	ulCurOffset;

#define OPEN_FLAGS(Flags)          ((Flags == O_RDONLY | OF_SHARE_DENY_WRITE) ? FILE_OPEN : FILE_OPEN | FILE_CREATE)
#define OPEN_MODE(Flags)           ((Flags == O_RDONLY | OF_SHARE_DENY_WRITE) ? OPEN_ACCESS_READONLY : OPEN_ACCESS_WRITEONLY) | OPEN_SHARE_DENYWRITE | OPEN_FLAGS_NOINHERIT

#define GetPSP()                   0
#define SetPSP(a)
#define open(pszFile,Flags)        (hfClient = NULL, DosOpen (pszFile, &hfClient, &usAction, 0L, 0, OPEN_FLAGS(Flags), OPEN_MODE(Flags), 0L) ? -1 : hfClient)
#define close(fp)		   (DosClose (fp) ? EOF : 0)
#define read(fp,p,c)		   (DosRead  (fp, p, c, &uscBytes), uscBytes)
#define write(fp,p,c)		   (DosWrite (fp, p, c, &uscBytes), uscBytes)
#define lseek(fp,lOffset,fsMethod) (DosChgFilePtr (fp, lOffset, fsMethod, &ulCurOffset))
#define tell(fp)                   (DosChgFilePtr (fp, 0, SEEK_END, &ulCurOffset) ? -1L : ulCurOffset)
#define remove(pszFile) 	   (DosDelete (pszFile, 0) ? -1 : 0)

#else

/*
* Windows file managment
*/

#define  PFILE	 int

typedef     void far   *LPSTR;
#define     FAR        far
#define     PASCAL     pascal

int         FAR PASCAL _lopen( LPSTR, int );
int         FAR PASCAL _lclose( int );
long	    FAR PASCAL _llseek( int, long, int );
unsigned    FAR PASCAL _lread( int, LPSTR, int );
unsigned    FAR PASCAL _lwrite( int, LPSTR, int );
short       FAR GetPSP (void);
void        FAR SetPSP (short);


#define open(pszFile,Flags)	   _lopen(pszFile,Flags)
#define close(fp)		   _lclose(fp)
#define read(fp,p,c)		   _lread(fp,p,c)
#define write(fp,p,c)		   _lwrite(fp,p,c)
#define lseek(fp,lOffset,fsMethod) _llseek(fp,lOffset,fsMethod)
#define tell(fp)		   _llseek(fp,0,SEEK_END)
#define remove(pszFile) 	   0			 // not yet supported

#endif
