/*
 * $Revision:   1.2  $
 *
 *     $Date:   16 Aug 1989 16:45:42  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/utils.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/utils.h_v  $
 * 
 *    Rev 1.2   16 Aug 1989 16:45:42   steved
 * 
 * 	Added extern prototype for convert.
 * 
 *    Rev 1.1   17 Jul 1989  8:14:14   robinm
 * 
 * 	Added definition for MakeAppName30.  This is temporary.
 * 
 *    Rev 1.0   18 Feb 1989 15:34:52   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

extern long FAR PASCAL labdivc(long, long, long);
extern long FAR PASCAL lmul(long, long);
extern long FAR PASCAL ldiv(long, long);
extern long FAR PASCAL convert(long, LPSTR);
extern int FAR PASCAL itoa(int, LPSTR);
extern int FAR PASCAL atoi(LPSTR);

#ifdef WINDOWS_30
    extern void FAR PASCAL MakeAppName30(LPSTR, LPSTR, LPSTR, int);
#endif

#ifndef NO_OUTUTIL
extern int FAR PASCAL myWriteSpool(LPDEVICE);
extern int FAR PASCAL myWrite(LPDEVICE, LPSTR, short);
extern int FAR PASCAL MakeEscape(lpESC, char, char, char, short);
extern int FAR PASCAL xmoveto(LPDEVICE, WORD);
extern int FAR PASCAL ymoveto(LPDEVICE, WORD);
extern int FAR PASCAL _lopenp(LPSTR, WORD);
#endif

/* Constants for data compaction routines */
#define	INITIAL		0
#define	LITERAL		1
#define	UNDECIDED	2

