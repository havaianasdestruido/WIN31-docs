/*
 * $Revision:   1.1  $
 *
 *     $Date:   02 Apr 1989 14:22:14  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   P:/deskjet/inc/vcs/debug.h_v  $
 *
 *      $Log:   P:/deskjet/inc/vcs/debug.h_v  $
 * 
 *    Rev 1.1   02 Apr 1989 14:22:14   steved
 * 
 * 	Removed "undef DEBUG" from beginning of file.
 * 
 * 
 *    Rev 1.0   18 Feb 1989 14:56:54   steved
 * 
 *              This is the A.01.01 release of the DeskJet driver.  This
 *              will be the starting point for the DeskJet PLUS driver.
 */


#ifdef DEBUG
extern int FAR PASCAL GimmeDBGfile(void);
extern LPSTR FAR PASCAL DoFormat(int, LPSTR, LPSTR far *);
extern LPSTR FAR PASCAL PutDec(int, int, BOOL, LPSTR);
extern LPSTR FAR PASCAL PutHex(int, int, BOOL, LPSTR);
extern LPSTR FAR PASCAL MyPutChar(int, int far *);
extern LPSTR FAR PASCAL PutString(int, BOOL, LPSTR);
extern void FAR PASCAL CharToFile(int, char);
extern LPSTR FAR PASCAL GetDigits(LPSTR, int far *);

static void cdecl DBGprint(LPSTR,);
static void cdecl DBGprint(lsz)
	LPSTR lsz;
    {
	int fhDebug;
    char bCh;
    LPSTR lpbParams;

	if ((fhDebug = GimmeDBGfile()) < 0)
	    return;

    lpbParams = ((LPSTR)&lsz) + sizeof(LPSTR);

    while (*lsz)
		{
		bCh = *lsz++;
		if (bCh=='%')
		    {
		    lsz = DoFormat(fhDebug, lsz, (LPSTR far *) &lpbParams);
		    }
		else
		    {
		    if (bCh=='\\')
				{
				switch(bCh = *lsz++)
				    {
				    case 'n':
						bCh = 0x0a;
						break;
				    case 't':
						bCh = 0x09;
						break;
				    case 0:
						return;
				    default:
						break;
				    }
				}
		    CharToFile(fhDebug, bCh);
		    }
		}
    }

#define DBMSG(msg) DBGprint msg
#else
#define DBMSG(msg) /*null*/
#endif
