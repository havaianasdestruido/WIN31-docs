
/***************************************************************************
 * dsudnet.c
 * created : Sep 10, 1991 (w-johny)
 *
 * This file contains all the detection code for those already known network.
 * Any addition network detection test should be added into this file with
 * the following format :
 *
 *	unsigned long DetectNETWORK_NAME( void )
 * 
 *      The return long integer is a four byte number consisting of
 *	low byte = revision (or CSD for lanman)
 *	byte 1 = minor version
 *	byte 2 = major version
 *	high byte = "option" byte 
 *		    (= 0 for basic lm, 1 for enhanced lm, 0 for other networks)
 *
 * numbers are BCD.
 *
 * Modified :
 *  9/24/91 CraigC  stuffed it into setup...
 *
 * 10/12/91 w-johny  ( M1 )
 *	    - in function ScanFile(), memmove is replaced by _fmemmove
 *	      to reflect the _far buffer that was using. (removal of
 *	      warning messagge : segment lost in coversion).
 *	    - in function Detect3Com_3_Open()
 *		. hard code for minor version only happends on 1.x but not 2.x
 *		. return minor version number is forced to 0x10 instead of 0x01
 *	    - in function Detect3Com_3_Share()
 *		. return minor version number is forced to 0x60 instead of 0x03
 *	    - Completely rewrite of DetectDOS_Lan_Requestor() because of the 
 *	      arrival of new information from IBM
 *	    - Completely rewrite of DetectPC_LAN_Program() because of the low
 *	      overhead of calling only one function
 *	    - in function DetectLanMan()
 *		. hard code for minor version only happends on 1.x but not 2.x
 *		. return minor version number is forced to 0x10 instead of 0x01
 *
 * 10/12/91 w-johny  ( M2 )
 *	    - Fix a minor bug in DetectPC_Lan_Program()
 *
 * 11/13/91 w-johny  ( M3 )
 *	    - fix bug for in searching variable in "PATH". The bug was
 * 	      not treating ';' as a seperation of "PATH"
 * 12/06/91 w-johny ( M4 )
 *	    - fix bug in TCSversion()
 * 02/14/91 marcw
 *          - Added Novell IPX version detection and warning
 *
 ***************************************************************************/

#include <io.h>           /* for file I/O  */
#include <fcntl.h>        /* for file I/O  */
#include <dos.h>          /* for file I/O  */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>        /* for null def etc. */
#include <malloc.h>
#include "dsu_hdr.h"    /* standard header for DOS portion of setup */
#include "dsuext_v.h"
#include "dsudnet.h"

extern BOOL gbIsOldNovellIPX;
extern int  GetIPXVersion(void);


/* 
 * list of redirector name and initilize their existance to be -1 (which means
 * don't know whether they exist or not
 */
static RedirInfo rgRedirInfo [] = 
{
	{ "Redir.exe",	 -1, -1 },
	{ "Netwksta.exe",-1, -1 },
	{ "Msredir.exe", -1, -1 },
};

static char szRedirExePath[128] = ""; /* full path of the redirtor file */


/***************************************************************************/
/* int FindPath( szPathname )						   */
/* 									   */
/* DESCRIPTION: given the input "szPathname". This function determine 	   */
/* 		whether the name is between two '\\' in the PATH 	   */
/*		environment variable.					   */
/* 		it return TRUE if szPathname is within two '\\' in the PATH*/
/* 									   */
/* INPUT : Path name to be found					   */
/* 									   */
/* OUTPUT : True if Path name was found in the PATH envirnment variable    */
/*	    False otw							   */
/* 									   */
/* DEPENDENCY : None							   */
/* 									   */
/***************************************************************************/
int FindPath( char * name )
{
    char * pPath;
    char sz[MAX_PATH_LEN];
    char * pTemp;

    pPath = getenv("PATH");

    if (!pPath)
	return FALSE; /* return if PATH variable not found */

    for (pTemp=sz;;pPath++)
      {
	if (*pPath == ':' || *pPath == '\\' || *pPath == ';' || /* M3 w-johny */
	    *pPath == '/' || *pPath == ' '  || *pPath == '\0')
	    /*
	     * do compare of string whenever a terminating character is reached
	     * in the PATH
	     */
	  {
	    *pTemp = 0;
	    if (!strcmpi(name,sz))
		return TRUE;	/* found the desire path */
	    pTemp = sz;
	  }
	else
	    *pTemp++ = *pPath;

	if (*pPath == '\0')/* This exist condition cannot be put into the for */
		break;	   /* for loop statement because it will then ignore  */
			   /* the last path in the PATH environment variable  */
      } 

    return FALSE; /* path not found */

} /* end FindPath () */

/***************************************************************************/
/* Scans a buffer for a matching string from a list of strings. If the	   */
/* global iIgnoreCase == FALSE the buffer and string will be converted to  */
/*	uppercase before before the search is done.			   */
/* 								   	   */
/* int MultScanBuf( char *Buf, char **apszText, unsigned uSize )	   */
/* 									   */
/* ARGUMENTS:	Buf	- Ptr to the search buffer		           */
/* 		apszText - Array of ptrs to the strings to search for	   */
/* 		uSize 	- The size of the buffer in bytes  		   */
/* RETURNS:	int	- First matched string's index value or -1 if no   */
/* 			  no match was found 				   */
/* 									   */
/* DEPENDENCY : assembly function FindString () in findstr.asm	           */
/* 									   */
/***************************************************************************/
int MultScanBuf( char far *Buf, char **apszText, unsigned uSize )
{
	char			*szString;
	char			*szStringBuf;
	register 	iMatch;
	unsigned		uCount;
	int iIgnoreCase = 1;

	szString = szStringBuf = malloc( MAX_PATH_LEN );
	if ( szString == NULL )
		return -1;
													/* Convert the buffer to upper case */
	if ( iIgnoreCase != FALSE )
	{
		for ( uCount = 0; uCount < uSize; uCount++ )
			Buf[ uCount ] = (char)toupper( Buf[ uCount ] );
	}
			/* Loop once for each string in the search list	*/

	for ( uCount = 0, iMatch = -1;
			apszText[ uCount ] != NULL && iMatch == -1;
			uCount++ )
	{
		/* This is a hard coded test for IBM PC-DOS		*/

		if ( strcmpi( apszText[ uCount ], "IBM PC-DOS" ) == 0)
			szString = "IBM PERSONAL COMPUTER";

		/* If ! case sensitive need to copy string to a */
		/* tmp buffer and convert it to upper case	*/

		else if ( iIgnoreCase != FALSE )
		{
			strcpy( szString, apszText[ uCount ] );
			strupr( szString );
		}

		else
			szString = apszText[ uCount ];

		/* Call quick buffer search function */
		if ( FindString( Buf, (char far *)szString, uSize ) == 0)
			iMatch = (int)(uCount);
	}

	free( szStringBuf );
	return( iMatch );

} /* end MultScanBuf */

/******************************************************************************/
/* int SearchRedir( iRedir )						      */
/*									      */
/* This function search through the PATH environment variable and determine   */
/* the existance of the input redirector				      */
/* For performance reason, index of redirector is used rather than the actual */
/* name of the redirector. An array of redirector names is store as a global  */
/* variable (rgRedirInfo) locate within this file.			      */
/*									      */
/* INPUT : integer index of the redirector name				      */
/*									      */
/* OUTPUT: return True if the input redirector is exist in the PATH	      */
/*	   return False otw						      */
/* 	   copy the full path for the redirector to the global variable	      */
/* 	   szRedirExePath.						      */
/*									      */
/* DEPENDENCY: Global variable szRedirExePath and rgRedirInfo		      */
/*									      */
/******************************************************************************/
int	SearchRedir( int iRedir )
{
	char szFoo[128];
	RedirInfo *pRedirInfo = rgRedirInfo + iRedir;

	if ( -1 == pRedirInfo->fExistance ) 
	{
		_searchenv( pRedirInfo->szName, "PATH", szFoo );
		if  ( szFoo[0] )
			pRedirInfo->fExistance = 1;
		else
			pRedirInfo->fExistance = 0;
		if (iRedir == 0)
		    strcpy(szRedirExePath, szFoo);
	}
	
	return (pRedirInfo->fExistance);

} /* end SearchRedir */
		

/******************************************************************************
 *
 * This function determine whether the string "HIMEM:" is exist in the current
 * redirector.
 *
 * INPUT: Global variable szRedirExePath which contain the full path for the
 *	  current redirector
 *
 * OUTPUT: return True if the string "HIMEM:" is exist in the current redirector
 *	   return False otw.
 *	   save the searching result in the global variable rgRedirInfo.
 *
 * DEPENDENCY: global variable rgRedirInfo and szRedirExePath within this file.
 *	       SearchRedir() should be finished prior to the invoke of this
 *	       function. SearchRedir() should set up the correct szRedirExePath
 *	       to be used by this function.
 *
 ******************************************************************************/
int ScanHimemStr( int iRedir )
{
	static 	char *apszSrchStr[] = { "HIMEM:", NULL };
	RedirInfo *pRedirInfo = rgRedirInfo + iRedir;

	if (-1 == pRedirInfo->fHimem)
	{
		if ( MultStrMatch(szRedirExePath, apszSrchStr ) == -1 )
			pRedirInfo->fHimem = FALSE;
		else
			pRedirInfo->fHimem = TRUE;
	}

	return (pRedirInfo->fHimem);

} /* end ScanHimemStr () */


/*****************************************************************************
 *
 * given a file name with its full path in szPath. This function determine
 * whether all the string(s) in apszText is exist inside the file.
 *
 * INPUT : szPath   - full path of the source file
 *	   apszText - array of text to be found
 *
 * OUTPUT: return True if all of the string(s) apszText are found in the source
 *	   file. return False otw.
 *
 * DEPENDENCY: C function ScafFile () within this file
 *
 *****************************************************************************/
int MultStrMatch( char *szPath, char **apszText )
{
	register 	iMatch;
	char	 far	*Buf;
	int		iFile;
	unsigned	BufSize;

	for (BufSize = 32768U; BufSize > 1024; BufSize >>= 1)
	  {
	    Buf = FALLOC(BufSize);
	    if (Buf)
		break;
	  }
	if (!Buf)
	    return -1;

	if ( _dos_open( szPath, O_RDONLY, &iFile ) == 0 )
		iMatch = ScanFile( iFile, apszText, Buf, 
				   BufSize );
	else
		iMatch = -1;
	close( iFile );

	FFREE( Buf );
	return( iMatch );

} /* end MultStrMatch */


/*****************************************************************************
 * 
 * Given an array of string. This function return the length of the string
 * with maximum length.
 *
 * INPUT: Strings - arrary of string
 *
 * OUTPUT: Length of the string with maximum length
 *
 * DEPENDENCY: None
 * 
 *****************************************************************************/
unsigned MaxStrLen( char **Strings )
{
	register 		i;
	unsigned 		Len;
	unsigned 		MaxLen;

	for ( i = MaxLen = 0; Strings[i] != NULL; i++ )
	{
		Len = strlen( Strings[i] );
		if ( Len > MaxLen )
			MaxLen = Len;
	}
	return( MaxLen );

} /* end MaxStrLen () */


/***************************************************************************/
/* 									   */
/* Reads in sections of a file into a specified buffer and then scans the  */
/* the buffer for the first match in a list of strings. The scan will	   */
/* continue until the entire file has been scanned or a matching string    */
/* has been found.							   */
/* 									   */
/* int ScanFile( int iFile, char **apszText, char *Buf, unsigned BufSize ) */
/* 									   */
/* ARGUMENTS:	iFile 	- Open dos file handle from _dos_open()		   */
/* 		apszText- Array of ptrs to string to search for	   	   */
/* 		Buf		- Ptr to disk read buffer		   */
/*		BufSize	- Size of the disk read buffer in bytes		   */
/* RETURNS:	int	- First matched string's index value or -1 if no   */
/* 			  no match was found 				   */
/* 									   */
/* DEPENDENCY: C function MultScanBuf () and MaxStrLen ()		   */
/* 									   */
/***************************************************************************/
int ScanFile( int iFile, char **apszText, char far *Buf, unsigned BufSize )
{
	register 	iMatch;
	register 	iCount;
	unsigned 	uToRead;
	unsigned 	uRead;
	unsigned 	uOffset;
	char	 far	*Ptr;

	uToRead = BufSize; /* Read as much as buffer will hold on first read */

	for ( iMatch = -1, iCount = 0, uOffset = 0, Ptr = Buf; /* Loop Init   */
	      iMatch == -1 &&				       /* Condition 1 */
	     _dos_read( iFile, Ptr, uToRead, &uRead ) == 0 && /* Condition 2 */
	      uRead != 0; 				       /* Condition 3 */
	      iCount++	)				       /* Re-init     */
	{
		if ((iMatch = MultScanBuf(Buf,apszText,uRead+uOffset) ) == -1 )
		{
		/* Need to move the last portion of the buffer		*/
		/* scanned to the begining of the buffer and do the	*/
		/* next read the end of this to avoid missing		*/
		/* a match if it was split by the last read		*/

			if (iCount == 0) /* See if this was the first read */
			{
				uOffset = MaxStrLen( apszText );
				Ptr += uOffset;
				uToRead -= uOffset;
			}

			if ( uRead > uOffset )/* Make sure not at end of file */
				/* M1 w-john (10/12/91) */
				_fmemmove(Buf, Buf + (uRead-uOffset), uOffset);
			else
				Ptr = Buf, uOffset = 0; /* 
							 * Only a small peice
							 * left to do
							 */
		}
	}
	return( iMatch );

} /* end ScanFile () */

/******************************************************************************
 *
 * This function determine the existance of UB net was installed
 *
 * INPUT : None
 *
 * OUTPUT: True if UB is installed. False otw
 *
 * DEPENDENCY: None
 *
 ******************************************************************************/
int IsUbnet()
{
#if 1
	return FALSE;
#else
	union REGS inregs;
	static	int fResult=-1;

	if (-1 != fResult) /* return if this is a reapeated invoke */
		return fResult;

	inregs.x.ax = 0xdd05;
	inregs.x.bx = 0;
	int86( 0x2f, &inregs, &inregs );
	fResult = ( inregs.x.ax != 0xdd05 ) ? TRUE : FALSE;

	return fResult;
#endif
} /* end IsUbnet() */

/******************************************************************************
 *
 * This function determine the existance of IBM PCLP like redirector
 *
 * INPUT : None
 *
 * OUTPUT: True if IBM PCLP like redirector was found. False otw
 *
 * DEPENDENCY: None
 *
 ******************************************************************************/
int IsIBMLan()
{
	union REGS inregs;
	static	int fResult=-1;

	if (-1 != fResult) /* return if this is a reapeated invoke */
		return fResult;

	inregs.x.ax = 0xb800;
	int86( 0x2f, &inregs, &inregs );
	fResult = ( inregs.h.al == 0xff ) ? TRUE : FALSE;

	return fResult;

} /* end IsIBMLan() */


/******************************************************************************
 *
 * This function call the IFSCUNC_Present to determine the the existance of 
 * running "ifsfunc.exe" in the current system.
 *
 * INPUT : None
 *
 * OUTPUT: True if running "ifsfunc.exe" was found. False otw
 *
 * DEPENDENCY: assembly function IFSFUNC_Present () in deta.asm
 *
 ******************************************************************************/
int IFS_Present( void )
{
	static int fResult=-1;

	if (-1 != fResult) /* return if this is a reapeated invoke */
		return fResult;

	return ( fResult = IFSFUNC_Present() );

} /* end IFS_Present() */

/*****************************************************************************/
/* given a decimal input number. This function return a binary coded decimel */
/* number .								     */
/*									     */
/* Input : unsigned decimal long input					     */
/*									     */
/* Output: return the BCD of the input decimal integer			     */
/*									     */
/* Dependency : NONE							     */
/*									     */
/*****************************************************************************/
unsigned long Bcd ( unsigned long lInput )
{
	unsigned long lResult=0L;
	unsigned long lBase=1L;

	do 
	{
		lResult += (lInput % 10L) * lBase;
		lInput  /= 10L;
		lBase   *= 16L;

	} while (0L != lInput);

	return lResult;

} /* end  Bcd */

/**********************************************************************
 *
 * Determine the existance of DECNET Pathworks.
 *
 * INPUT : None
 *
 * OUTPUT: return version of Pathworks currently running. return zero
 *	   if Decnet is not found
 *
 * DEPENDENCY: Only rung in real mode
 *
 **********************************************************************/
unsigned isDecnet()
{
	static unsigned uResult=-1;
	register int i;
	char rgchMemBuf[10];
	union REGS inregs, outregs;
	struct SREGS segments;
	char far *lpReturnDos;

	if (-1 != uResult)
		return uResult;

	/*
	 * this inturrupt only works on real mode.
	 * Segment selector have to be determine in protected mode.
	 * which I didn't implement (w-johny)
	 */ 
	inregs.h.al = DECNET_DNP;
	inregs.h.ah = DECNET_GETVEC;
	segread( &segments );
	intdosx( &inregs, &outregs, &segments );

	FP_SEG (lpReturnDos) = segments.es;
	FP_OFF (lpReturnDos) = outregs.x.bx;

	for(i=0; i < 10; i++)  /* copy the memmoy content */
		rgchMemBuf[i] = *( lpReturnDos + (i-5) );

	for(i=0; i < 10; i++)
		/*
		 * Search for the string "DNP"
		 */
		if (
			('D' == toupper( rgchMemBuf[i] ) )   && 
		   	('N' == toupper( rgchMemBuf[i+1] ) ) && 
		   	('P' == toupper( rgchMemBuf[i+2] ) )
		   )
			break;  /* found the DNP signiture */

	if (10 == i)
		return ( uResult = 0 ); /* not found */
	else
		/*
		 * version number is two bytes before the DNP signiture
		 */
		return ( uResult = (
				    ( (unsigned)(rgchMemBuf[i-2]) << 8 ) |
				    ( (unsigned)(rgchMemBuf[i-1]) )
				   ) );

} /* isDecnet() */


/***************************************************************************
 *
 *	Currently (09-20-91) can only detect version 4 and 5. 
 *	The storing method of version number in the CTAB structure is
 *	different. In both version 4 and 5, the string in memory which contain 
 *	version number has the format ' M.ii.xxx'
 *	M   is the major version number ie. 4 or 5
 *	ii  is the minor version number
 *	xxx is the revision level
 *	NOTE that the string is not NULL terminated.
 *
 *	In released 4 a near pointer to the actual 9-byte version string can
 *	be found at offset -54 from the begining of CTAB.
 *
 *	In released 5, the version string itself is at offset 36 from the 
 *	begining of CTAB.
 *
 *  INPUT : None
 *
 *  OUTPUT: BCD format of the version number in the second and thrid byte
 *	    in the return long integer.
 *
 *			 b3 b2 b1 b0     <-------- return unsigned long integer
 *		   	    ^   ^
 *		      	    |   |
 *     		Major version   Minor version
 *
 *	    If nether version 4 nor version 5 found. A 0 will be return
 *
 *  DEPENDENCY: C function Bcd
 *
 ***************************************************************************/
unsigned long TCSVersion( void )
{
	char szMemBuf[10];	/* buffer to hold the string about version */
	char near * far *lpnpbMem;
	char far *lpbMem;
	register int i;
	unsigned long ulMajor=0L;
	unsigned long ulMinor=0L;
	char *pchMajor, *pchMinor;
	union REGS inregs, outregs;

	inregs.x.ax = 0xB800;		/* test of NOS */
	inregs.x.cx = TCS_CTAB_COOKIE;
	int86( 0x2F, &inregs, &outregs );

	if (0 == outregs.h.al)	/* this should never happen becasue prior     */
		return (0L);	/* the calling of this function (TCSVersion)  */
				/* we should already detected the existance of*/
				/* TCS network with the use of the function   */
				/* (Is10NetInstall). We should have some NOS  */
				/* running 				      */
				/*					      */

	 /*
	  * Try version 5 first becauses version 4 has one more level of 
	  * indirection of addressing
	  */

	/* get address at the memmory contain string of version 5 */
	FP_SEG(lpbMem) = outregs.x.dx;
	FP_OFF(lpbMem) = outregs.x.cx + (unsigned)(TCS_VER5_OFF);

	if ( '5' == *(lpbMem+1) )
		/*
		 * found version 5. Then copy the memory to buffer
		 */
		for (i=0; i < 9; i++, lpbMem++)
			szMemBuf[i] = *lpbMem;
	else 
	{
		/* 
		 * get address which contain address of the string of version 4 
		 */
		FP_SEG(lpnpbMem) = outregs.x.dx;
		FP_OFF(lpnpbMem) = outregs.x.cx + (unsigned)(TCS_VER4_OFF);

		/* get address which contain the string of version 4 */
		FP_SEG(lpbMem) = outregs.x.dx;
		FP_OFF(lpbMem) = (unsigned)(*lpnpbMem);

		if ( '4' == *(lpbMem+1) )	
			/*
		 	 * found version 4. Then copy the memory to buffer
		 	 */
			for (i=0; i < 9; i++, lpbMem++)
				szMemBuf[i] = *lpbMem;

		else {
			return (0L); /* neither version 5 nor 4 is found */
		}
	}

	szMemBuf[i] = '\0';	/* Null terminate the string buffer */

	/*
	 * Extract the major version number (m) in " m.nn.xxx" 
	 */
	pchMajor = strchr( szMemBuf, '.');
	if ('\0' == *pchMajor)
		return (0L);
	*pchMajor = '\0';
		ulMajor = atol( (pchMajor-1) );
	*pchMajor = '.';

	/*
	 * Extract the minor version number (nn) in " m.nn.xxx" 
	 */
	pchMinor = strchr( (pchMajor+1), '.' );
	if ('\0' != *pchMinor)
	{	
		*pchMinor = '\0';
			ulMinor = atol( (pchMajor+1) );
		*pchMinor = '.';
	}

	return (( Bcd( ulMajor ) << 16 ) | ( Bcd( ulMinor ) << 8 ));

} /* TCSVersion () */


/***************************************************************************
 *
 *	Ths function is the Run-time testing for the existance 
 *      LANtastic NOS for all Version.
 *
 *	INPUT : None
 *
 *	OUTPUT : return TRUE if LANtistic is installed and running, False otw
 *
 *	DEPENDENCY: None
 *	
 ***************************************************************************/
int IsLantistic()
{
	static int fResult=-1;
	union REGS inregs, outregs;

	if (-1 != fResult) /* return result if this is a repeated calling */
		return fResult;

	/* see is there a NOS runnning (may not be a lantistic) */
	inregs.x.ax = 0xB800;
	int86( 0x2F, &inregs, &outregs );

	if (0 == outregs.h.al)		
		return ( fResult = FALSE ); /* NOS not found */

	/*
	 * distinguish between LANtastic and other NOS by issuing one of
	 * thier extened DOS Calls
	 */
	inregs.x.ax = 0x5F9A;
	inregs.x.cflag &= 0xFFFE;	/* clear carry flag */
	int86( 0x21, &inregs, &outregs );

	if (0x0001 & outregs.x.cflag)   /* not Lantistic if carry was set */
		return ( fResult = FALSE );
	else
		return ( fResult = TRUE );

} /* end IsLantistic () */


/***************************************************************************
 *
 * INPUT : None
 *
 * OUTPUT: return True if the string "3COM" exist in the PATH ENV. return
 *	   False otw.
 *	   The result of searching is store as static variable for repeating
 *	   invoke of this function.
 *
 * DEPENDENCY: C function FindPath () in util.c
 *	   
 ***************************************************************************/
int Find3COM()
{
    static int fResult = -1;

    if (fResult == -1)
      {
	if (FindPath("3COM"))
	    fResult = 1;
	else
	    fResult = 0;
      }
    return fResult;

} /* end Find3COM () */

/***************************************************************************
 *
 * INPUT : None
 *
 * OUTPUT: return True if the string "3OPEN" exist in the PATH ENV. return
 *	   False otw.
 *	   The result of searching is store as static variable for repeating
 *	   invoke of this function.
 *
 * DEPENDENCY: C function FindPath () in util.c
 *	   
 ***************************************************************************/
int Find3OPEN()
{
    static int fResult = -1;

    if (fResult == -1)
      {
	if (FindPath("3OPEN"))
	    fResult = 1;
	else
	    fResult = 0;
      }
    return fResult;

} /* end Find3OPEN () */

/**************************************************************************
* Ok, here we have a wonderful hack. I know your going to love this.
* Our friends at IBM created this thing called ifsfunc.exe. If this
* is installed (allways under dos 4 and usually with IBM PCLP redir)
* there is a good chance you will never return from an int 21h/5fh
* call if that call is not supported by IBM. Case in point,
* int21h/5f30h this is supported by lanman. IFSFUNC will jump into
* hyperspace if this call is made. What we do is first test for
* IFSFUNC and if it's found, we tread lightly.
**************************************************************************/


unsigned long Detect3Com_3_Open ()
{
	int   	NetID;
	unsigned long   fMsNetVer;
	unsigned long 	fVersion = 0L;

	if ( IFS_Present() ) 
		return (-1L);

	NetID = GetMS_Net_ID(&fMsNetVer);

	if (
		( NetID == N_LM_MSNET_BASIC )   && 
		( SearchRedir( 0 ) )  &&
		( ScanHimemStr( 0 ) ) &&
		( Find3OPEN() )
	   )
		/*
		 * Lanman 1.1 Basic  or MS Net 1.1 Basic
		 */
		// return ( Bcd( fMsNetVer ) << 8 );
		/* M1 w-johny (10/21/91) */
		return (0x00011000);

	if (
		( NetID == N_LANMAN_BASIC )    &&
		( SearchRedir( 0 ) ) &&
		( Find3OPEN() )
	   )
		/*
		 * Lanman 2.0 basic
		 */
		// return ( Bcd( fMsNetVer ) << 8 );
		return (0x00020000);
		

	if ( 
		( NetID == N_LANMAN_ENHANCED || NetID == N_LM1X_ENHANCED ) &&
		( SearchRedir( 1 ) )			      &&
		( Find3OPEN() )
	   )
	{
		fVersion = 0x01000000; 	  	      /* ehnahced byte set */
		fVersion |= ( Bcd( fMsNetVer ) << 8); /* get version number */

		/* 
		 * since the return minor version is uncertain for 1.x
		 * we hard code it to one if it is not zero (09-19-91)
		 */
		if ((0x00FF0000 & fVersion) == 0x00010000)
		    if (0x0000FF00 & fVersion) /* M1 w-johny (10/21/91) */
		    {
			fVersion &= 0xffff00ff;
			fVersion |= 0x00001000;
		    }

		return fVersion;
	}

	return (-1L);	/* not found */

} /* end Detect3Com_3_Open */


unsigned long Detect3Com_3_Share ()
{
	int   	NetID;
	unsigned long   fMsNetVer;
	unsigned long 	fVersion = 0L;

	if ( IFS_Present() )
		return (-1L);

	NetID = GetMS_Net_ID(&fMsNetVer);

	if ( 
		(NetID == N_MS_NET)		||
		(NetID == N_LM_MSNET_BASIC) 	|| 
		(NetID == N_LANMAN_BASIC) 	||
		(NetID == N_LM1X_ENHANCED) 	||
		(NetID == N_LANMAN_ENHANCED)
	   )

	{
		if ( 

			( SearchRedir( 2 ) ) &&
			( Find3COM() )
	   	   )
		/*
		 * Since the specification does not require the version
		 * number of the 3 Share platform. Furthermore, the return
		 * version is uncertained if a MS net 1.0 exist. Therefore
		 * we hardcoded the version number to be 1.3 (base on the 
		 * spec that was written by terrib)
		 */
			//return ( Bcd( fMsNetVer ) << 8 );
			return (0x00016000);	/* M1 w-johny (10/21/91) */
	}

	return (-1L); /* not found */

} /* end Detect3Com_3_Share () */


unsigned long DetectLANtastic ()
{
	union REGS inregs, outregs;

	if ( IsIBMLan() )
		/*
		 * the call to Lantastic_chk will be hung if PCLP exist
		 * so we have to check whether is PCLP is exist first
		 */
		return (-1L);

	if ( !IsLantistic() )
		return (-1L);	/* LANtistic not installed */

	/* get version number */
	inregs.x.ax = 0xB809;
	int86( 0x2F, &inregs, &outregs );

	/*
	 * major and minor version number are store in AH and AL respectively
	 * as the result of the interrupt call
	 */
	return (
		( Bcd((unsigned long)outregs.h.ah) << 16 ) |
		( Bcd((unsigned long)outregs.h.al) << 8 )
	       );

} /* end Lantistic_Ver */


unsigned long DetectBanyan ()
{
	unsigned long   fBanVer;
	unsigned long 	fVersion = 0L;
	unsigned long	lMajor, lMinor, lRev;

	if ( 0 == banyan_chk( &fBanVer ) )
		return (-1L);


	lMajor =  fBanVer / 10000;
	lMinor =  (fBanVer / 100) % 100;
	lRev   =  fBanVer - ((fBanVer /100) * 100);
	lRev   = (lRev < 50) ? lRev : 0;

	fVersion =  ( Bcd( lMajor ) << 16) ;
	fVersion |= ( Bcd( lMinor ) << 8);
	fVersion |= ( Bcd( lRev ) );

	return fVersion;

} /* end DetectBanyan () */


/* M1 w-johny (10/12/91) */
unsigned long DetectDOS_LAN_Requestor ()
{
  	union      REGS inregs, outregs;
  	char near *pBuffer;
  	char       rgchMem[512];  
	unsigned long ulMajor, ulMinor;
	int	   fSupposedToBeAPI = FALSE;

  	if ( !IsIBMLan() )	/* don't need to do addition work if network */
		return ( -1L ); /* was not installed 			     */

  	/* Set a pointer to the place in the structure */
  	pBuffer = (char near *)rgchMem;

  	/* interrupt to Get Start parameter */
  	inregs.x.ax = 0xB80F;
  	inregs.x.di = (unsigned)pBuffer;
  	inregs.x.cx = 512;
  	int86 ( 0x2F, &inregs, &outregs );

 
  	if (0 == outregs.x.ax) 	/* ax=0 indicate DLR is running */
  	{
		/*
		 * version number is the first two bytes return from the 
		 * Get Parm function call
		 */
		ulMajor = rgchMem[0];
		ulMinor = rgchMem[1];

		/* will this work?  who knows?	the squeaky wheel gets the
		 * last minute hack-o-matic feature request to support what
		 * only IBM cares about just before we ship.  Since we only do
		 * this if the above INT 2F works hopefully if this breaks
		 * the damage will be limited to DLR networks, and I can
		 * live with that.
		 */
		if (rgchMem[2] & 0x04)
		    fSupposedToBeAPI = TRUE;

		/*
		 * the version number can also be found by int 2F func B809
		 * AH = minor version , AL = major version
		 * note that this method is only vaild when invoke after
		 * the success of int 2F func B800
		 */

		if ( (ulMajor == 1) && (ulMinor == 40) )
		{
			char szPathNetapi[MAX_PATH_LEN];

			/* 
	 	 	 * path for the lanroot is located at offset
	 	 	 * 104 at the trace buffer and is Null terminated
	 	 	 */
		        pBuffer = (char near *)(rgchMem + 104);

		        strcpy(szPathNetapi, pBuffer);
		        strcat(szPathNetapi, "\\netapi.dll");

		        /*
		         * if netapi.dll exist in lanroot, thus it is either 
		         * 1.2 w/CSD or 1.3 or Beta ...
		         * BUGBUG we can't distinguish and thus we hard code 1.3
		         * for it
		         */
		        if ( 0 == access(szPathNetapi, 0) )
		 	        ulMinor = 30;
		        else
			        ulMinor = 20;
		}

  	} 
	else	/* ax !=0 indicate DLR is not running */
		return ( -1L );

   /* DANGER WILL ROBINSON.  Here is that flag we know absolutely nothing
    * about.  don't whine to me if it doesn't work.
    */
   return ( (Bcd( ulMajor ) << 16) | (Bcd( ulMinor ) << 8) |
	    (fSupposedToBeAPI ? 0x01000000L : 0L) );

} /* end DetectDOS_LAN_Requestor () */


/* M1 w-johny (10/12/91) */
unsigned long DetectPC_LAN_Program () 
{
  	union    REGS inregs, outregs;
	char     szRedirifs[MAX_PATH_LEN];
	
	/* installation check of the IBM PCLP redirifs.exe */
	inregs.x.ax = 0xBF00;
	int86( 0x2F, &inregs, &outregs );

	/*
	 * BUGBUG
	 * currently (09/12/91) have no idea about the verion number
	 * of the IBM PC Lan program
	 */
	if (0xFF == outregs.h.al)  /* AL == FF if installed */
		return (0L);
	else
	{
		if ( IsIBMLan() )
		{	/* M2 w-johny (10/16/91) */
			_searchenv( "redirifs.exe", "PATH", szRedirifs );
			if  ( szRedirifs[0] )
				return (0L);
		}
	}

	return (-1L);

} /* end DetectPC_LAN_Program */

unsigned long DetectLanMan ()
{
	int   	NetID;
	unsigned long   fMsNetVer;
	unsigned long 	fVersion = 0L;

	if ( IFS_Present() ) 
		return (-1L);
		
	NetID = GetMS_Net_ID(&fMsNetVer); 

	if ( 
		( NetID == N_LM_MSNET_BASIC ) && 
		( SearchRedir( 0 ) )   	      &&
		( ScanHimemStr( 0 ) )  	      &&
		( !Find3OPEN( ) )	      &&
		( !IsIBMLan() )
   	   )
		/*
		 * LanMan basic 1.1  or Ms Net basic 1.1 can't tell the diff
		 * Since the minor version number is uncertain for 1.x. We
		 * hard coded it to be 1.1
		 */
		// return ( Bcd( fMsNetVer ) << 8 );
		return (0x00011000);	/* M1 w-johny (10/12/91) */

	if ( NetID == N_LANMAN_BASIC ) 
	{
		if ( IsUbnet() )
			/*
			 * Lanman 2.x basic
			 */
			return ( Bcd( fMsNetVer ) << 8 );
		else if (
				(SearchRedir(0) ) &&
				( !Find3OPEN() )  &&
				( !Find3COM() )
			)
			/*
			 * Lanman 2.x basic
			 */
			return ( Bcd( fMsNetVer ) << 8 );
	}

	if ( NetID == N_LANMAN_ENHANCED || NetID == N_LM1X_ENHANCED )
	{
		if (
		      ( IsUbnet() ) ||
		      ( (SearchRedir( 1 ) ) && ( !Find3OPEN() ) )
		   )
		{
		   /*
		    * Lanman Enhance 2.x or 1.x 
		    */
			fVersion = 0x01000000; 	      /* ehnahced byte set */
			fVersion |= ( Bcd( fMsNetVer ) << 8); /* get version */

			/* 
		 	* since the return minor version is uncertain for 1.x
		 	* we hard code it to one if it is not zero (09-19-91)
		 	*/
			if ((0x00FF0000 & fVersion) == 0x00010000)
			    if (0x0000FF00 & fVersion)
			    {
				fVersion &= 0xffff00ff;
				fVersion |= 0x00001000; // M1 w-johny (10/12/91
			    }

			return fVersion;
		}
	}

	return (-1L);	/* not found */

} /* DetectLanman () */


unsigned long DetectMS_Network ()
{
	int   	NetID;
	unsigned long   fMsNetVer;
	unsigned long 	fVersion = 0L;

	if ( IFS_Present() ) 
	{
		union REGS inregs;

		inregs.x.ax = 0x00ff;		/* check if network installed */
		int86( 0x2A, &inregs, &inregs );
		if( 0x00 == inregs.h.ah )      /* 0 in AH if net not installed*/
			return (-1L);
		else
		       /*
			* a network was installed and it is 
			* probably a Standard MS Net 1.0
			*/
			return (0x00010000);
	}

	NetID = GetMS_Net_ID(&fMsNetVer); 

	if ( (NetID == N_LM_MSNET_BASIC) || (NetID == N_MS_NET) )
	{
		if ( !IsLantistic() )
			if (
		   		( (SearchRedir( 0 )) && (!ScanHimemStr(0)) ) ||
		   		( (SearchRedir( 2 )) && (!Find3COM()) )     
		   	   )
				/*
				 * MS Net 1.1
				 */
				 return (NetID == N_MS_NET) ? (0x00010000)
							    : (0x00011000);
	}


	return (-1L);	/* not found */


} /*  DetectMS_Network */

unsigned long DetectNovell_Netware ()
{
	union REGS inregs, outregs;
	struct SREGS segments;
	unsigned long lResult=0L;
	char Novell_ReplyBuffer[141];
	char far *lpNovell_ReplyBuffer;

	/* 141 bytes of reply buffer from the intruppt call */
	lpNovell_ReplyBuffer = (char far *)Novell_ReplyBuffer;

	inregs.h.ah = 0xDC;  
	inregs.x.cx = 0;
	int86( 0x21, &inregs, &outregs );

	if (0 == outregs.x.cx) 
		/*
		 * Novell not found
		 */
		 return (-1L);
	else
	{
		/*
		 * get version number
		 */
		inregs.x.ax = 0xEA01;
		inregs.x.bx = 0x0000;
		segread( &segments );
		segments.es = (unsigned int) FP_SEG (lpNovell_ReplyBuffer);
		inregs.x.di = (unsigned int) FP_OFF (lpNovell_ReplyBuffer);
		int86x( 0x21, &inregs, &outregs, &segments );

		lResult |= ( Bcd( (unsigned long)outregs.h.bh ) << 16 );
		lResult |= ( Bcd( (unsigned long)outregs.h.bl ) << 8 );
		lResult |=   Bcd( (unsigned long)outregs.h.cl ) ;

                gbIsOldNovellIPX = GetIPXVersion() < 7;

		return (lResult);
	}

} /* end DetectNovell_Newtare () */

unsigned long DetectTCS_10Net ()
{

	if ( Is10NetInstalled() )
		return ( TCSVersion() );
	else
		return (-1L);
	
} /* DetectTCS_10Net () */

unsigned long DetectDEC_Pathworks ()
{
	unsigned long ulDECver;

	if ( ulDECver = isDecnet() )
		return ( ulDECver << 8 );
	else
		return (-1L);
}

#ifdef WINBALL
/* Detect a previous MS Winball installation
 * Look for vredir.386 or vserver.386 in
 * [386Enh]network= line
 * Only valid for 386 installation.
 */
unsigned long DetectMS_Winball()
{
    unsigned long   ulWBVer = -1L;
    int             nField;
    char szTmpBuf[MAX_INF_LINE_LEN];  /* temp storage for strings    */
    char szField[FILEMAX];

    // Winball must be 386 machine
    if (!gbIs386)
        return (-1L);

    // Winball must have [386Enh]network line
    // IPG: BUGBUG does this entry name get translated?
    strcpy(szTmpBuf,NETWORK);
    if (!fnIniEdit(GPSZSYSINI, GPSZSYSTEM_SECT_INI, RETURN, szTmpBuf))
        return (-1L);

    // Winball must have either vredir or vserver on network line
    for (nField=1, ulWBVer = (-1L);
        (ulWBVer == (-1L))
        && infParseField(szTmpBuf,nField,szField,sizeof(szField));
        nField++)
    {
        if (!strcmpi(szField,WBVREDIR) ||
           !strcmpi(szField,WBVSERVER) )
            ulWBVer = 0x00031000L;  /* Detect Version 3.1 */
    }

    return ulWBVer;

} // DetectMS_Winball

#endif // WINBALL

/* int GetNetID(LONG * pVersion)
 *
 * Function determines network type by looking through network detection list.
 * Version number returned in pVersion
 */

int GetNetID(unsigned long * pVersion)
{
    int id;
    unsigned long version;
    for (id = 0; NetType[id]; id++)
      {
	if (!NetDetect[id])
	    continue;

	version = (*NetDetect[id])();
	if (version != 0xFFFFFFFF)
	  {
	    *pVersion = version;
	    return id;
	  }
      }

#ifdef WINBALL
    // On a 386 machine with no net detected, default to Winball
    if (gbIs386)
    {
        *pVersion = 0x00031000;
        return IDNET_WINBALL;
    }
#endif // WINBALL

    return 0;
}
