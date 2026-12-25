/*
 *	buffer.c
 *
 *	Controls allocation and deallocation of I/O buffers
 */


#include <stdio.h>
#include <ctype.h>
#include <malloc.h>
#include <assert.h>
#include <os2.h>
#include "standard.h"
#include "buffer.h"

SS * PssNew() ;

_subsystem( buffer )

/*
 *	Number of bytes to add to buffer if we run out of room
 */

#define	cbAddToBuffer		512

/*
 *	Pointer to start of free list of SS nodes.
 */

SS * pssFree ;

/*
 -	void InitBuffer()
 -
 *  	Purpose:
 *		Initialize buffer management
 *
 *	Parameters:
 *		None
 *
 *	Return Value:
 *		None
 */

_public void InitBuffer()
{
	pssFree = (SS *)NULL ;
}

/*
 -	SS * PssBlank( cb )
 -
 *	Purpose:
 *		Allocate new, empty substring with specified buffer space
 *
 *	Parameters:
 *		cb:	buffer space required
 *
 *	Return Value:
 *		pointer to new substring
 */

_public SS * PssBlank( cb )
int cb ;
{
	SS * pss ;

	pss = PssNew() ;
	pss->pbf = (BF *)malloc( sizeof(BF) + cb - 1 ) ;
	if ( pss->pbf == (BF *)NULL )
	{
		Error( errNoMem, (char *)NULL ) ;
		DosExit( EXIT_PROCESS, 1 ) ;
	}
	pss->pbf->cRef = 1 ;
	pss->pbf->cb = cb ;
	pss->ibMic = pss->ibMac = 0 ;
	return( pss ) ;
}

/*
 -	SS * PssBuild( pss, ibMic, ibMac )
 -
 * 	Purpose:
 *		Build a substring reference from existing string and indices.
 *
 *	Parameters:
 *		pss:	substring to copy, must be non-NULL, as its buffer
 *		ibMic:	beginning index in buffer
 *		ibMac:	one more than final index in buffer
 *
 *	Return Value:
 *		new substring that was constructed
 */

_public SS * PssBuild( pss, ibMic, ibMac )
SS * pss ;
int ibMic ;
int ibMac ;
{
	SS * pssNew ;

	assert( pss != (SS *)NULL && pss->pbf != (BF *)NULL ) ;
	assert( pss->pbf->cRef > 0 ) ;
	pssNew = PssNew() ;
	pssNew->pbf = pss->pbf ;
	pss->pbf->cRef ++ ;
	pssNew->ibMic = ibMic ;
	pssNew->ibMac = ibMac ;
	return( pssNew ) ;
}

/*
 -	void CopyPss( ppss, pss )
 -
 * 	Purpose:
 *		Copy a substring reference incrementing reference
 *		count on buffer is increased. 
 *
 *	Parameters:
 *		ppss:	pointer to be filled in with new substring
 *			substring it points to will be freed.
 *		pss:	old substring, can be NULL
 *
 *	Return Value:
 *		None
 */

_public void CopyPss( ppss, pss )
SS ** ppss ;
SS * pss ;
{
	SS * pssNew ;

	FreePss( *ppss ) ;
	if ( pss == (SS *)NULL )
		*ppss = (SS *)NULL ;
	else
	{
		*ppss = pssNew = PssNew() ;
		pssNew->ibMic = pss->ibMic ;
		pssNew->ibMac = pss->ibMac ;
		if ( (pssNew->pbf = pss->pbf) != (BF *)NULL )
			pssNew->pbf->cRef ++ ;
	}
}

/*
 -	void FreePss( pss )
 -
 *	Purpose:
 *		Deallocate storage occupied by a substring.  Buffer
 *		is dereferenced.
 *
 *	Parameters:
 *		pss:	substring to be deallocated, can be NULL
 *
 *	Return Value:
 *		None
 *	
 */

_public void FreePss( pss )
SS * pss ;
{
	BF * pbf ;

	if ( pss != NULL )
	{
		pss->pssNext = pssFree ;
		pssFree = pss ;
		if ( (pbf = pss->pbf) != (BF *)NULL )
		{
			assert( pbf->cRef > 0 ) ;
			if ( --pbf->cRef == 0 )
				free( pbf ) ;
		}
	}
}

/*
 -	void ExtendPss( pss, cbExtra, dbShift )
 -
 *	Purpose:
 *		Replace current buffer of substring with a new, possibly
 *		larger one.  Recopy contents dropping first DBSHIFT bytes.
 *
 *	Parameter:
 *		pss:		candidate for buffer transplant
 *		cbExtra:	number of additional bytes to add to buffer
 *		dbShift:	number of bytes at beginning to drop 
 *
 *	Return Value:
 *		None
 */

_public void ExtendPss( pss, cbExtra, dbShift )
SS * pss ;
int cbExtra ;
int dbShift ;
{
	BF * pbf ;
	BF * pbfNew ;
	int ib ;

	pbf = pss->pbf ;
	if ( cbExtra > 0 || pbf->cRef > 1 )
	{
		pss->pbf = pbfNew = malloc( sizeof(BF) + pbf->cb + cbExtra - 1);
		if ( pbfNew == (BF *)NULL )
		{
			Error( errNoMem, (char *)NULL ) ;
			DosExit( EXIT_PROCESS, 1 ) ;
		}
		pbfNew->cRef = 1 ;
		pbfNew->cb = pbf->cb+cbExtra ;
		-- pbf->cRef ;
	}
	else if ( dbShift == 0 )
		return ;
	else
		pbfNew = pbf ;
	for ( ib = dbShift ; ib < pss->ibMac ; ib ++ )
		pbfNew->rgb[ib-dbShift] = pbf->rgb[ib] ;
	pss->ibMic -= dbShift ;
	pss->ibMac -= dbShift ;
	if ( pbf->cRef == 0 )
		free( pbf ) ;
}

/*
 -	BOOL FGetLine( fh, pss, ibMic )
 -
 *	Purpose:
 *		Read one line from file into buffer.  This routine discards any
 *		backslash-newline character combinations and folds in one line.
 *
 *	Parameters:
 *		fh:	FILE pointer to read from
 *		pss:	Substring buffer to read into.  Assumes that buffer
 *			is attached.
 *		ibMic:  starting index of text up to pss->ibMax-1 that must
 *			remain in buffer because it is marked or unread.
 *
 *	Return value:
 *		Boolean value telling whether any input was read.
 */

_public BOOL FGetLine( fh, pss, ibMic )
FILE * fh ;
SS * pss ;
int ibMic ;
{
	int ch ;

	assert( pss != (SS *)NULL && pss->pbf != (BF *)NULL ) ;
	assert( pss->pbf->cRef > 0 ) ;
	/*
	 *	Get reference count = 1 buffer, shifting out bytes not needed
	 */
	ExtendPss( pss, 0, ibMic ) ;

	/*
	 *	Now read line, extending buffer when necessary
	 */
	ch = getc( fh ) ;
	while( ch != EOF )
	{
		while ( ch == '\\' )
		{
			ch = getc( fh ) ;
			if ( ch != '\n' )
			{
				if ( pss->ibMac == pss->pbf->cb ) 
					ExtendPss( pss, cbAddToBuffer, 0 ) ;
				pss->pbf->rgb[pss->ibMac++] = '\\' ;
				break ;
			}
			else
				ch = getc( fh ) ;
		}
		if ( pss->ibMac == pss->pbf->cb ) 
			ExtendPss( pss, cbAddToBuffer, 0 ) ;
		pss->pbf->rgb[pss->ibMac++] = ch ;
		if ( ch == '\n' )
			break ;
		ch = getc( fh ) ;
	}
	return( pss->ibMic != pss->ibMac ) ;
}

/*
 -	BOOL FGetField( fh, pss )
 -
 *	Purpose:
 *		Read one database field from file into buffer.  The terminating
 *		% is read but discarded.  Recognizes \% combination as an
 *		escape.
 *
 *	Parameters:
 *		fh:	FILE pointer to read from
 *		pss:	Substring buffer to read into.  Assumes that buffer
 *			is attached and its reference count is 1
 *
 *	Return value:
 *		Boolean value telling if could read field successfully.
 */

_public BOOL FGetField( fh, pss )
FILE * fh ;
SS * pss ;
{
	int ch ;

	assert( pss != (SS *)NULL && pss->pbf != (BF *)NULL ) ;
	assert( pss->pbf->cRef == 1 ) ;

	pss->ibMic = pss->ibMac = 0 ;
	ch = getc( fh ) ;
	while( ch != EOF )
	{
		if ( ch == '%' )
			return( fTrue ) ;
		else if ( ch == '\\' )
		{
			ch = getc( fh ) ;
			if ( ch != '%' )
			{
				if ( pss->ibMac == pss->pbf->cb ) 
					ExtendPss( pss, cbAddToBuffer, 0 ) ;
				pss->pbf->rgb[pss->ibMac++] = '\\' ;
				continue ;
			}
		}
		if ( ch == '\n' )
			ChgLineCount( 1 ) ;
		if ( pss->ibMac == pss->pbf->cb ) 
			ExtendPss( pss, cbAddToBuffer, 0 ) ;
		pss->pbf->rgb[pss->ibMac++] = ch ;
		ch = getc( fh ) ;
	}
	return( fFalse ) ;
}

/*
 -	void SplitComment( pssComment, ppssGeneral, ppssImplement )
 -
 *	Purpose:
 *		Split comment string into two parts.  The first part
 *	        is the general comment, and optionally if +++ appears
 *	        in the string, the remainder of the +++ line is removed
 *		and the lines which follow are kept as an implementation
 *	        comment.  The start and end of comments, and initial * or
 *		; substrings are removed.
 *
 *		After removing the initial *, ;, or comment portions, if
 *		the next character is a "-" or "***" the line will deleted.
 *
 *	Parameters:
 *	        pssComment:	original comment
 *	        ppssGeneral:	newly constructed general comment
 *	        ppssImplement:	newly constructed implementation comment
 *
 *	Return Value:
 *	        None
 */

_public void SplitComment( pssComment, ppssGeneral, ppssImplement )
SS * pssComment ;
SS ** ppssGeneral ;
SS ** ppssImplement ;
{
	BOOL fStartLine ;
	BOOL fPurgeLine ;
	BOOL fFirstChar ;
	BOOL fPastGenl ;
	char * rgbOld ;
	char * rgbNew ;
	SS ** ppss ;
	int ib ;
	int db ;
	int ibStartLine ;
	int cPlus ;

	/*
	 *	Get our own buffer to muck with, trim off begin and end
	 */
	ExtendPss( pssComment, 0, 0 ) ;
	if ( pssComment->pbf->rgb[pssComment->ibMic] == '/' )
	/* C comment: */
	{
		pssComment->ibMic += 2 ;
		pssComment->ibMac -= 2 ;
	}
	else  /* ASM comment: */
	{
		pssComment->ibMic += 1 ;
	}

	/*
	 *	Initialize everything
	 */
	CopyPss( ppssGeneral, (SS*)NULL ) ;
	CopyPss( ppssImplement, (SS*)NULL ) ;
	rgbOld = pssComment->pbf->rgb ;
	ppss = (SS **)NULL ;
	cPlus = 0 ;
	fStartLine = fTrue ;
	fPastGenl = fFalse ;
	fPurgeLine = fFalse ;

	/*
	 *	Until the first character has been reached, asterisks and
	 *	semi-colons will be replaced by spaces.
	 */
	fFirstChar = fFalse ;

	/* 
	 *	db represents the number of characters in rgbOld that 
	 *	have been skipped over.
	 */
	db = 0 ;     

	for ( ib = pssComment->ibMic ; ib < pssComment->ibMac ; ib ++ )
	{
		if ( fPurgeLine )
		{
			db ++ ;
			if ( rgbOld[ib] == '\n' )
			{
				fStartLine = fTrue ;
				fPurgeLine = fFalse ;
				fFirstChar = fFalse ;
			}
			continue ;
		}

		/*
		 *	This code with handle the +++ sequence
		 *	used to separate general and implementation comments
		 */
		if ( rgbOld[ib] != '+' )
			cPlus = 0 ;
		else
		{
			cPlus ++ ;
			if ( cPlus == 3 && !fPastGenl )
			{
				fPastGenl = fTrue ;
				fStartLine = fTrue ;
				(*ppssGeneral)->ibMac = ibStartLine-1 ;
				ppss = (SS **)NULL ;
				db += 3 ;
				continue ;
			}
		}
		
		/*
		 *	These two code block handle a blank
		 *	and non-blank at start of a line
		 */
		if ( rgbOld[ib] == '\n' )
		{
			fStartLine = fTrue ;
			fPurgeLine = fFalse ;
			fFirstChar = fFalse ;
			if ( ppss == (SS **)NULL )
			{
				db ++ ;
				continue ;
			}
		}
		else if ( fStartLine )
		{
			/*
			 *	First, we must determine whether or not we will purge
			 *	this line.
			 */
			char * pch, * pchEnd;

			pch = rgbOld + ib ;
			pchEnd = rgbOld + pssComment->ibMac ;
			while ( pch < pchEnd && isspace ( *pch ) )
				pch ++ ;

			/*
			 *	Check for various purging conditions.
			 */
			if (( pch < pchEnd && pch[0] == '-' ) ||
			    ( pch+1 < pchEnd && pch[0] == '*' && pch[1] == '-' ) ||
			    ( pch+1 < pchEnd && pch[0] == '\\' && pch[1] == '*' ) ||
				( pch+2 < pchEnd && pch[0] == '*' && pch[1] == '*' &&
				  pch[2] == '*' ))
			{
				fPurgeLine = fTrue ;
				db ++ ;
				continue ;
			}
			fStartLine = fFalse ;

			if ( ppss == (SS **)NULL )
			{
				if ( !fPastGenl )
					ppss = ppssGeneral ;
				else
					ppss = ppssImplement ;
				CopyPss( ppss, pssComment ) ;
				(*ppss)->ibMic = ib - db ;
				rgbNew = (*ppss)->pbf->rgb ;
			}
		}
		ibStartLine = ib-db ;
		if ( !fFirstChar )
		{
			if ( rgbOld[ib] == '*' || rgbOld[ib] == ';')
			{
				rgbNew[ib-db] = ' ' ;
				continue ;
			}
			if (!isspace( rgbOld[ib] ))
				fFirstChar = fTrue ;
		}
		rgbNew[ib-db] = rgbOld[ib] ;
	}
	if ( ppss != (SS **)NULL )
		(*ppss)->ibMac = ibStartLine+1 ;
}

/*
 -	SS * PssNew()
 -
 *	Purpose:
 *		Return new substring node.
 *
 *	Parameter:
 *		None
 *
 *	Return Value:
 *		New node
 */

SS * PssNew()
{
	SS * pss ;

	if ( pssFree != (SS *)NULL )
	{
		pss = pssFree ;
		pssFree = pssFree->pssNext ;
	}
	else
	{
		pss = malloc( sizeof( SS ) ) ;
		if ( pss == (SS *)NULL )
		{
			Error( errNoMem, (char *)NULL ) ;
			DosExit( EXIT_PROCESS, 1 ) ;
		}
	}
	return( pss ) ;
}
