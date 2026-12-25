/*
 *      File:   utils.c
 *
 * $Revision:   1.4  $
 *
 *     $Date:   07 Nov 1989 12:00:54  $
 *
 *   $Author:   robinm  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/utils.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/utils.c_v  $
 * 
 *    Rev 1.4   07 Nov 1989 12:00:54   robinm
 * 
 * 	Removed conditionally compiled code that contained references to hMd handle
 * 
 *    Rev 1.3   30 Oct 1989  9:40:18   steved
 * 
 * 	Added debug info.
 * 
 *    Rev 1.2   16 Aug 1989 16:08:54   steved
 * 
 * 	Made convert visible to other files by removing "static" and adding
 * 	"FAR PASCAL".
 * 
 *    Rev 1.1   29 Jul 1989 12:19:16   robinm
 * 
 * 	Moved MakeAppName30 from devmode.c to here
 * 
 *    Rev 1.0   18 Feb 1989 18:24:20   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */


#include "generic.h"
#include "resource.h"
#include "utils.h"
#undef LASERJET

void FAR PASCAL MakeAppName30( LPSTR, LPSTR, LPSTR, int);

static int reverse(LPSTR);
#ifdef DEBUG
	static void debugEsc(LPSTR, short);
	#undef LOCAL_DEBUG
#endif

#ifdef LOCAL_DEBUG
	#define DBGtrace(msg)        DBMSG(msg)
	#define DBGerr(msg)          DBMSG(msg)
#else
	#define DBGtrace(msg)        /* null */
	#define DBGerr(msg)          /* null */
#endif

#define topofpath(s,lpFileName) \
	for (s = lpFileName + lstrlen(lpFileName); \
		(s > lpFileName) && (s[-1] != ':') && (s[-1] != '\\'); --s)


/*	labdivc
 *
 *	Long (A*B)/C:  this an auxilary routine used to access the
 *	long arithmetic library functions as a FAR procedure.
 */
long FAR PASCAL labdivc(lval1, lval2, lval3)
long lval1;
long lval2;
long lval3;
    {
    return((lval1 * lval2) / lval3);
    }


/*	lmul
 *
 *	Long multiply:  this an auxilary routine used to access the
 *	long arithmetic library functions as a FAR procedure.
 */
long FAR PASCAL lmul(lval1, lval2)
long lval1;
long lval2;
    {
    return(lval1 * lval2);
    }


/*	ldiv 
 *
 *	Long divide:  this an auxilary routine used to access the
 *	long arithmetic library functions as a FAR procedure.
 */
long FAR PASCAL ldiv(lval1, lval2)
long lval1;
long lval2;
    {
    return(lval1/lval2);
    }


/*	itoa
 *
 *	Convert integer to ascii text.
 */
int FAR PASCAL itoa(n, s)
int n;
LPSTR s;
{
    int i, sign;

    if ((sign = n) < 0)
        n = -n;
    i = 0;
    do          /* generate digits in reverse order */
    {
        s[i++] = (char)(n % 10 + '0');
    } while (n /= 10);
    if (sign < 0)
        s[i++] = '-';
    s[i] = '\0';
    reverse(s);
    return i;
}


/*	atoi
 *
 *	Convert ascii to integer.
 */
int FAR PASCAL atoi(s)
LPSTR s;
{
    short n, i;

    for (i = n = 0;; n *= 10)
        {
        n += s[i] - '0';
        if (!s[++i])
            break;
        }
    return n;
}

long FAR PASCAL convert(n, s)
long n;
LPSTR s;
{		     
    long i, sign, temp;

    if ((sign = n) < 0)
        n = -n;
    i = 0;
    do          /* generate digits in reverse order */
    {		      
	temp = n % 10;	    
        s[i++] = (char) ((short) temp + '0');
    } while (n /= 10);
    if (sign < 0)
        s[i++] = '-';
    s[i] = '\0';				    

    reverse(s);
    return i;
}

/*	myWriteSpool
 *
 *	Dump the contents of the epSpool buffer into the output channel.
 */
int FAR PASCAL myWriteSpool(lpDevice)
	register LPDEVICE lpDevice;
	{
	short n;

	DBGtrace(("IN myWriteSpool\n"));

	if (!lpDevice->epPtr || lpDevice->epDoc != TRUE)
		return 0;
	if ((n = WriteSpool(lpDevice->epJob, (LPSTR)lpDevice->epSpool,
			lpDevice->epPtr)) != lpDevice->epPtr)
		lpDevice->epDoc = n;

	lpDevice->epPtr = 0;
	return n;
	}

/* #define DBGEscapes    */
/*	myWrite
 *
 *	Copy the output string into our spool buffer, if the string overflows
 *	the spool buffer, then dump it first.
 */
int FAR PASCAL myWrite(lpDevice, str, n)
	LPDEVICE lpDevice;
	LPSTR str;					/*string of character to write*/
	short n;					/*length of string*/
	{
	LPSTR p, pstr;
	register short i;

	#ifdef DBGEscapes
	if (*str == '\033' && n < 20)
		{
		DBGtrace(("IN myWrite "));
		#ifdef DEBUG
		DBMSG(("string: "));

		for (i = 0, pstr = str; i < n; i++, pstr++)
			if (*pstr == '\033')
				DBMSG(("ESC"));
			else		     
				DBMSG(("%c", *pstr));

		DBMSG(("\n"));
		#endif	
		}
	else {
		DBGtrace(("myWrite(%lp,%lp,%d)\n", lpDevice, str, n));
		}
	#endif
			
	if (lpDevice->epDoc != TRUE)  
		return ERROR;

	p = &lpDevice->epSpool[i = lpDevice->epPtr]; /*end of current spool buf*/
				
	if ((i += n) >= SPOOL_SIZE)
		{
		if (myWriteSpool(lpDevice) < 0)	/*write out spool buffer*/
			return ERROR;

		p = lpDevice->epSpool;
		i = n;
		}	

	lpDevice->epPtr = i;		/*update spool count*/
	lmemcpy(p, str, (WORD)n);	/*add new characters to spool buffer*/
	}


/*	MakeEscape
 *
 *	Build an escape string.
 */
int FAR PASCAL MakeEscape(lpEsc, start1, start2, end, n)
	lpESC lpEsc;
	char start1, start2, end;
	short n;
	{
	lpEsc->esc = '\033';
	lpEsc->start1 = start1;
	lpEsc->start2 = start2;
	n = itoa(n, lpEsc->num);
	lpEsc->num[n] = end;
	lpEsc->num[n + 1] = '\0';
/*	debugEsc((LPSTR)lpEsc, n + 4); */

	return n + 4;
	}

#ifdef DEBUG
static void debugEsc(pstr, count)
	LPSTR pstr;
	short count;
	{
	int i = 0;
	short escflag;
	DBMSG(("string: "));

	for (i = 0; i < count; i++, pstr++)
		if (*pstr == '\033')
			DBMSG(("ESC"));
		else
			DBMSG(("%c", *pstr));

	DBMSG(("\n"));
	}
#endif




/*	xmoveto
 *
 *	x value is in 300 dpi and is converted to decipts
 */
int FAR PASCAL xmoveto(lpDevice, x)
	LPDEVICE lpDevice;
	WORD x;
	{
	ESCtype escape;	
	long n, rem;
	char dec;
	int err = SUCCESS;
	DBGtrace(("IN xmoveto,x=%d\n", x));

#ifdef LASERJET

/*	if (lpDevice->epCurx != x)  */
		if (!(lpDevice->epCaps & HPJET))
			err = myWrite(lpDevice, (LPSTR) &escape,
				MakeEscape(&escape, DOT_HCP, x));
		else
			{
			short pos;
			lpDevice->epCurx = x;
			x *= 12;
			lpDevice->epXerr = x % 5;
			pos = x / 5;

			if (lpDevice->epXerr)
				{
				pos++;
				lpDevice->epXerr -= 5;
				}

			err = myWrite(lpDevice, (LPSTR) &escape,
				MakeEscape(&escape, HP_HCP, pos));
			}
#endif

	escape.esc = '\033';
	escape.start1 = '&';
	escape.start2 = 'a';

	n = ((long) x * 24) / 10;
	rem = ((long) x * 24) % 10;
	n = convert(n, (LPSTR)escape.num);
	dec = (char)((short) rem + '0');
	escape.num[n++] = '.';
	escape.num[n++] = dec;
	escape.num[n++] = 'H';
	escape.num[n] = '\0';

	err = myWrite(lpDevice, (LPSTR) &escape, (short)n + 3);


	return (err);
	}


/*	ymoveto
 *
 *	y value is in 300dpi and is converted to decipts
 */
int FAR PASCAL ymoveto(lpDevice, y)
	LPDEVICE lpDevice;
	WORD y;
	{
	ESCtype escape;		
	long n, rem;
	char dec;
	int err = SUCCESS;

	DBGtrace(("IN ymoveto,y=%d\n", y));

#ifdef LASERJET
/*	if (lpDevice->epCury != y) */
		/* vertical cursor positioning in dots doesn't work correctly
		 *	if (!(lpDevice->epCaps & HPJET))
		 *		err=myWrite(lpDevice,(LPSTR) &escape,
		 *			MakeEscape((lpESC)&escape,DOT_VCP,y));
		 *	else
		 */
/*		{  */
		lpDevice->epCury = y;
		err = myWrite(lpDevice, (LPSTR) &escape, MakeEscape(&escape,
			HP_VCP, trans(y)));
/*		}  */
#endif

	escape.esc = '\033';
	escape.start1 = '&';
	escape.start2 = 'a';

	n = ((long) y * 24) / 10;
	rem = ((long) y * 24) % 10;
	n = convert(n, (LPSTR)escape.num);
	dec = (char)((short) rem + '0');
	escape.num[n++] = '.';
	escape.num[n++] = dec;
	escape.num[n++] = 'V';
	escape.num[n] = '\0';

	err = myWrite(lpDevice, (LPSTR) &escape, (short)n + 3);

	return (err);
	}


/*	_lopenp
 *
 *	Attempt to open a file at lpFileName.  If that fails, then try to 
 *	append the file name to the same path the driver is on and attempt
 *	to open the file again.
 */
int FAR PASCAL _lopenp(lpFileName, IOflag)
	LPSTR lpFileName;
	WORD IOflag;
	{
	OFSTRUCT ofStruct;
	int hFile;

	if ((hFile = OpenFile(lpFileName, (LPOFSTRUCT)&ofStruct, IOflag)) > 0)
		return (hFile);
	else
		{
		char modFileName[128];
		LPSTR s, t;

		if (!GetModuleFileName(GetModuleHandle(MODULENAME), (LPSTR)modFileName,
			sizeof(modFileName)))
			{
			DBGerr(("_lopenp(): could not get module file name\n"));
			return (0);
			}

		/*	Merge the name of the file with the path of the
		 *	driver executable file.
		 */
		topofpath(s, ((LPSTR)modFileName));
		topofpath(t, lpFileName);

		/*	Failure if name is too long.
		 */
		if ((lstrlen(t) + lstrlen(s)) > sizeof(modFileName))
			{
			DBGerr(("_lopenp(): path name too long, abort\n"));
			return (0);
			}

		/*	Merge path + name.
		 */
		lstrcpy(s, t);

		DBGerr(("_lopenp(): could not open %ls, trying %ls\n",
			lpFileName, (LPSTR)modFileName));

		/*	Open file.
		 */
		return (OpenFile((LPSTR)modFileName, (LPOFSTRUCT)&ofStruct, IOflag));
		}
	}


/***************************************************************************/
/********************************   Local   ********************************/



/*  reverse() -
    s1 points to the end of the string and moves toward the beginning
    s points to the beginning and moves to the end until s >= s1
*/
static int reverse(s)
LPSTR s;
{
    register char c, far *s1;

    s1 = s;
    while (*s1)
        s1++;
    for (--s1; s < s1; s++, s1--)
    {
        c = *s;
        *s = *s1;
        *s1 = c;
    }
	return (0);
}

/****************************************************************************\
 *
 *  name: MakeAppName30
 *
 *	 description:
 *
 *  Build the application name that heads up the section for the printer
 *  driver in the win.ini file.
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

void FAR PASCAL MakeAppName30(lpModNm, lpPortNm, lpAppNm, nmsz)
    LPSTR lpModNm;
    LPSTR lpPortNm;
    LPSTR lpAppNm;
    int nmsz;
    {
    LPSTR s;

    lstrcpy(lpAppNm,lpModNm);

	/*-------------------------------------------*\
     *  Strip off the extension to the file name.
    \*-------------------------------------------*/

    for (s = lpAppNm; *s && (*s != '.');  ++s)
        ;
    *s = '\0';

    if (lstrlen(lpPortNm) + lstrlen(lpAppNm) + 1 < nmsz)
        {
        lstrcat(lpAppNm, (LPSTR)",");
        lstrcat(lpAppNm, lpPortNm);

		/*-----------------------------------------------------*\
         *  Remove colon from end of port name if there is one.
    	\*-----------------------------------------------------*/

        s = lpAppNm + lstrlen(lpAppNm);
        if (*(--s) == ':')
            *s = '\0';
        }
    }


