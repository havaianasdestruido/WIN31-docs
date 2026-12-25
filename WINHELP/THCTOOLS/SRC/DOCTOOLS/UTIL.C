/*
 *	util.c
 *
 *	Miscellaneous utility routines
 */

#include <stdio.h>
#include <ctype.h>
#include <malloc.h>
#include <os2.h>
#include <assert.h>
#include "standard.h"
#include "buffer.h"

_subsystem( buffer )

/*
 *	Stores tab expansion context
 *		fh:		operating system file handle 
 *		cchPos:		current position mod cchTabStop
 *		cchTabStop:	width of tab stop
 */

typedef struct _tec
{
	FILE * fh ;
	int cchPos ;
	int cchTabStop ;
} TEC ;

/*
 *	Size of table of TEC's
 */

#define	itecMax	1

/*
 *	Array of TEC's to allocate from
 */

TEC	rgtec[itecMax] ;

/*
 *	Current number of TEC's allocated
 */

int itecMac ;

/*
 *	Current default tab stop setting.
 */

_public int cchTabStop = 8 ;


/*
 *	Purpose:
 *		Check if an SS is "empty"
 *
 *	Parameters:
 *		pss:	substring
 *
 *	Return Value:
 *		Boolean
 */

_public BOOL FEmptyPss( pss )
SS * pss ;
{
	return( pss == (SS *)NULL
	|| pss->pbf == (BF *)NULL
	|| pss->ibMic == pss->ibMac ) ;
}

/*
 *	Purpose:
 *		Compare two SS's 
 *
 *	Parameters:
 *		pss1:	substring
 *		pss2:	substring
 *
 *	Return Value:
 *		CM type code indicating whether greater, lesser, or equal
 */

_public CM CmCmpPss( pss1, pss2 )
SS * pss1 ;
SS * pss2 ;
{
	char * rgb1 ;
	char * rgb2 ;
	int ib1  ;
	int ib2  ;
	int w ;

	if ( pss1 == (SS *)NULL || pss1->pbf == (BF *)NULL )
		return( pss2==(SS *)NULL || pss2->pbf==(BF *)NULL ? cmEq:cmLt );
	if ( pss2 == (SS *)NULL || pss2->pbf == (BF *)NULL )
		return( cmGt ) ;
	rgb1 = pss1->pbf->rgb ;
	rgb2 = pss2->pbf->rgb ;
	ib1 = pss1->ibMic ;
	ib2 = pss2->ibMic ;
	while( ib1 < pss1->ibMac && ib2 < pss2->ibMac )
	{
		w = rgb1[ib1++] - rgb2[ib2++] ;
		if ( w < 0 )
			return( cmLt ) ;
		else if ( w > 0 )
			return( cmGt ) ;
	}
	if ( ib1 < pss1->ibMac )
		return( cmGt ) ;
	if ( ib2 < pss2->ibMac )
		return( cmLt ) ;
	return( cmEq ) ;
}

/*
 *	Purpose:
 *		Case insensitive comparison of two SS's 
 *
 *	Parameters:
 *		pss1:	substring
 *		pss2:	substring
 *
 *	Return Value:
 *		CM type code indicating whether greater, lesser, or equal
 */

_public CM CmCmpiPss( pss1, pss2 )
SS * pss1 ;
SS * pss2 ;
{
	char * rgb1 ;
	char * rgb2 ;
	int ib1  ;
	int ib2  ;
	char ch1, ch2 ;
	int w ;

	if ( pss1 == (SS *)NULL || pss1->pbf == (BF *)NULL )
		return( pss2==(SS *)NULL || pss2->pbf==(BF *)NULL ? cmEq:cmLt );
	if ( pss2 == (SS *)NULL || pss2->pbf == (BF *)NULL )
		return( cmGt ) ;
	rgb1 = pss1->pbf->rgb ;
	rgb2 = pss2->pbf->rgb ;
	ib1 = pss1->ibMic ;
	ib2 = pss2->ibMic ;
	while( ib1 < pss1->ibMac && ib2 < pss2->ibMac )
	{
		ch1 = rgb1[ib1++] ;
		ch2 = rgb2[ib2++] ;
		w = tolower( ch1 ) - tolower( ch2 ) ;
		if ( w < 0 )
			return( cmLt ) ;
		else if ( w > 0 )
			return( cmGt ) ;
	}
	if ( ib1 < pss1->ibMac )
		return( cmGt ) ;
	if ( ib2 < pss2->ibMac )
		return( cmLt ) ;
	return( cmEq ) ;
}

/*
 *	Purpose:
 *		Compare an SS and sz for string equality 
 *
 *	Parameters:
 *		sz:	ASCIIZ string
 *		pss:	substring
 *
 *	Return Value:
 *		CM type code indicating whether sz > pss, sz < pss or sz == pss
 *		there is a special CM type for when sz is a substring of pss
 */

_public CM CmCmpSzPss( sz, pss )
char * sz ;
SS * pss ;
{
	BF * pbf ;
	int ib  ;
	int w ;

	if ( pss == (SS *)NULL || pss->pbf == (BF *)NULL )
		return( *sz ? cmLt : cmEq ) ;
	ib = pss->ibMic ;
	pbf = pss->pbf ;
	while( *sz && ib < pss->ibMac )
	{
		w = *sz - pbf->rgb[ib] ;
		if ( w < 0 )
			return( cmLt ) ;
		else if ( w > 0 )
			return( cmGt ) ;
		sz ++ ;
		ib ++ ;
	}
	if ( *sz )
		return( cmGt ) ;
	if ( ib < pss->ibMac )
		return( cmPre ) ;
	return( cmEq ) ;
}

/*
 *	Purpose:
 *		Change all upper case characters into lower case
 *		characters in an SS
 *
 *	Parameter:
 *		pss:	pointer to substring to be converted
 *
 *	Return Value:
 *		None
 */
_public void ToLowerPss( pss )
SS * pss ;
{
	int ib ;
	char * rgb ;

	if ( pss == (SS *)NULL || pss->pbf == (BF *)NULL )
		return ;
	ExtendPss( pss, 0, 0 ) ;
	ib = pss->ibMic ;
	rgb = pss->pbf->rgb ;
	while( ib < pss->ibMac )
	{
		if ( isalpha( rgb[ib] ) && isupper( rgb[ib] ) )
			rgb[ib] = tolower( rgb[ib] ) ;
		ib ++ ;
	}
}

/*
 *	Purpose:
 *		Change all upper case characters into lower case
 *		characters in a sz
 *
 *	Parameter:
 *		sz:	string to be converted
 *
 *	Return Value:
 *		None
 */
_public void ToLowerSz( sz )
char * sz ;
{
	while( *sz )
	{
		if ( isalpha( *sz ) && isupper( *sz ) )
			*sz = tolower( *sz ) ;
		sz ++ ;
	}
}

/*
 *	Purpose:
 *		Print out a substring token, prepending a backslash before
 *		each instance of percent sign.
 *
 *	Parameters:
 *		fh:	FILE pointer to write to
 *		pss:	string to print
 *
 *	Return Value:
 *		None
 */

_public void PrintPss( fh, pss )
FILE * fh ;
SS * pss ;
{
	int ib ;
	int ch ;

	if ( pss != (SS *)NULL && pss->pbf != (BF *)NULL
	&& pss->ibMic != pss->ibMac )
		for ( ib = pss->ibMic ; ib < pss->ibMac ; ib ++ )
		{
			ch = pss->pbf->rgb[ib] ;
			if ( ch == '%' )
				putc( '\\', fh ) ;
			putc( pss->pbf->rgb[ib], fh ) ;
		}
}

/*
 *	Purpose:
 *		Print out 50 significant characters of a comment or one line
 *		prepending a backslash before each instance of percent sign.
 *		Blanks lines or a line starting with "Purpose" is not
 *		considered significant.
 *
 *	Parameters:
 *		fh:	FILE pointer to write to
 *		pss:	string to print
 *
 *	Return Value:
 *		None
 */

_public void PrintComment( fh, pss )
FILE * fh ;
SS * pss ;
{
	int ib ;
	int ch ;
	BOOL fPurge = fFalse ;
	BOOL fNoWhite = fTrue ;
	int cb = 0 ;

	if ( pss != (SS *)NULL && pss->pbf != (BF *)NULL
	&& pss->ibMic != pss->ibMac )
		for ( ib = pss->ibMic ; ib < pss->ibMac && cb < 50 ; ib ++ )
		{
			ch = pss->pbf->rgb[ib] ;
			if ( fPurge )
			{
				if ( ch == '\n' )
				{
					fPurge = fFalse ;
					fNoWhite = fTrue ;
				}
				continue ;
			}
			if ( fNoWhite )
			{
				if ( !isspace( ch ) )
				{
					if ( pss->ibMac - ib >= 7
					&& strnicmp( &pss->pbf->rgb[ib],
					"purpose", 7 ) == 0 )
					{
						ib  += 6 ;
						fPurge = fTrue ;
						continue ;
					}
					fNoWhite = fFalse ;
				}
				else
					continue ;
			}
			if ( ch == '\n' )
				break ;
			if ( ch == '%' )
				putc( '\\', fh ) ;
			putc( pss->pbf->rgb[ib], fh ) ;
			cb ++ ;
		}
}

/*
 *	Purpose:
 *		Initialize tab expansion context.
 *
 *	Parameters:
 *		None
 *		
 *	Return Value:
 *		None
 */

void InitExpand()
{
	itecMac = 0 ;
}

/*
 *	Purpose:
 *		Allocate tab expansion context.
 *
 *	Parameters:
 *		fh:	file handle to write to	
 *		cch:	desired tab stop width
 *		
 *	Return Value:
 *		Index into tab expansion context.
 */
 int ItecAlloc( fh, cch )
 FILE * fh ;
 int cch ;
 {
	assert( cch > 0 && itecMac < itecMax ) ;
	rgtec[itecMac].fh = fh ;
	rgtec[itecMac].cchPos = 0 ;
	rgtec[itecMac].cchTabStop = cch ;
	return( itecMac++ ) ;
}

/*
 *	Purpose:
 *		Output one character expanding tabs.  The limit on expansion
 *		is ignored if 0 or negative.
 *
 *	Parameters:
 *		ch:	character
 *		itec:	handle to tab expansion context
 *		cchLim: limit on number of characters that can be printed
 *
 *	Return Value:
 *		Number of characters printed
 */
_public int CbPutExpand( ch, itec, cchLim )
int ch ;
int itec ;
int cchLim ;
{
	int cch ;
	int cchPrinted = 1 ;

	assert( itec >= 0 && itec < itecMax && rgtec[itec].cchTabStop > 0 );
	if ( ch != '\t' )
	{
		putc( ch, rgtec[itec].fh ) ;
		if ( ch == '\n' )
			rgtec[itec].cchPos = 0 ;
		else
			rgtec[itec].cchPos ++ ;
	}
	else
	{
		cch = (rgtec[itec].cchTabStop
			- rgtec[itec].cchPos % rgtec[itec].cchTabStop) ;
		rgtec[itec].cchPos = 0 ;
		if ( cchLim > 0 && cch > cchLim )
			cch = cchLim ;
		cchPrinted = cch ;
		while( cch -- )
			putc( ' ', rgtec[itec].fh ) ;
	}
	return( cchPrinted ) ;
}

/*
 *	Purpose:
 *		Print out a substring token with tabs expanded.
 *		Takes maximum number of characters to print from string.
 *		If this argument is 0, it is ignored.
 *
 *	Parameters:
 *		itec:	tab expansion context
 *		pss:	string to print
 *		cch:	maximum number of characters to print or 0
 *
 *	Return Value:
 *		None
 */

_public void PrintPssExpand( itec, pss, cch )
int itec ;
SS * pss ;
int cch ;
{
	int ib ;

	if ( cch <= 0 )
	{
		if ( pss != (SS *)NULL && pss->pbf != (BF *)NULL )
			for ( ib = pss->ibMic ; ib < pss->ibMac ; ib ++ )
				CbPutExpand( pss->pbf->rgb[ib], itec, 0 ) ;
	}
	else
	{
		if ( pss != (SS *)NULL && pss->pbf != (BF *)NULL )
			for (ib = pss->ibMic; ib < pss->ibMac && cch > 0; ib ++)
				cch -= CbPutExpand(pss->pbf->rgb[ib], itec,cch);
		while ( cch > 0 )
			cch -= CbPutExpand( ' ', itec, cch ) ;
	}
}

/*
 *	Purpose:
 *		Print out a string with tabs expanded.
 *
 *	Parameters:
 *		itec:	tab expansion context
 *		sz:	string to print
 *
 *	Return Value:
 *		None
 */

_public void PrintExpand( itec, sz )
int itec ;
char * sz ;
{
	if ( sz != (char *)NULL )
		while( *sz )
			CbPutExpand( *(sz ++), itec, 0 ) ;
}

/*
 *	Purpose:
 *		Construct a SS from a Sz
 *
 *	Parameter:
 *		sz:	ASCIIZ string to copy
 *
 *	Return:
 *		pointer to constructed SS
 */

_public SS * PssFromSz( sz )
char * sz ;
{
	SS * pss ;

	pss = PssBlank( strlen(sz) + 1 ) ;
	strcpy( pss->pbf->rgb, sz ) ;
	pss->ibMic = 0 ;
	pss->ibMac = strlen(sz) ;
	return( pss ) ;
}

/*
 *	Purpose:
 *		Return a copy of an ASCIIZ string in new space
 *
 *	Parameter:
 *		sz:	ASCIIZ string to copy
 *
 *	Return Value:
 *		returns new ASCIIZ string
 */
_public char * SzCopy( sz )
char * sz ;
{
	char * szNew ;

	szNew = malloc( strlen( sz ) + 1 ) ;
	if ( szNew == (char *)NULL )
	{
		Error( errNoMem, (char *)NULL ) ;
		DosExit( EXIT_PROCESS, 1 ) ;
	}
	strcpy( szNew, sz ) ;
	return( szNew ) ;
}

/*
 *	Purpose:
 *		Puts the null terminator into the given substring, and
 *		returns a pointer to the string.
 *
 *	Parameter:
 *		pss: substring to copy.
 *
 *	Return Value:
 *		returns new ASCIIZ string
 */
_public char * SzFromPss( pss )
SS * pss ;
{
	pss->pbf->rgb[pss->ibMac] = '\0' ;
	return (char *) pss->pbf->rgb ;
}


/*
 *	Purpose:
 *		Return file type code derived from file name
 *
 *	Parameter:
 *		sz: ASCIIZ string giving file name
 *
 *	Return value:
 *		FT giving file extension, or ftUnknown
 */

_public FT FtFromFile( sz )
char * sz ;
{
	char * pch ;

	pch = sz + strlen( sz ) - 1 ;
	while( pch > sz && *pch != '.' )
		pch -- ;
	pch ++ ;
	if ( stricmp( pch, "c" ) == 0 || stricmp( pch, "h" ) == 0 )
		return( ftC ) ;
	else if ( stricmp( pch, "cxx" ) == 0 || stricmp( pch, "hxx" ) == 0
	|| stricmp( pch, "ilx" ) == 0 )
		return( ftCPlus ) ;
	else if ( stricmp( pch, "dtx" ) == 0 )
		return( ftTxt ) ;
	else if ( stricmp( pch, "asm" ) == 0 || stricmp( pch, "inc" ) == 0 )
		return( ftAsm ) ;
	else if ( stricmp( pch, "db" ) == 0 )
		return( ftDb ) ;
	else if ( stricmp( pch, "bdb" ) == 0 )
		return( ftBdb ) ;
	return( ftOther ) ;
}
