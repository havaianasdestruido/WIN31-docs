/*
 *	file.c
 *
 *	File I/O 
 */

#include <stdio.h>
#include <assert.h>
#include "standard.h"
#include "buffer.h"
#include "token.h"

_subsystem( token )


/*
 *	Contains information about currently open file.
 *		fh:		operating system file handle (NULL if file
 *				not open)
 *		fBOL:		whether we have read nonwhite chars on current
 *				line yet
 *		pssBuffered:    buffered image of the current line
 *		rgibMark[3]:	array of indices within buffer marking start
 *				of tokens. if index is -1, not marking a token
 *		ibMarkMic:	if rgibMark[0], rgibMark[1], and rgibMark[2] are
 *				non-negative this is minimum of the three.
 *				if one of them is non-negative, it's that
 *				value.  otherwise -1
 */

typedef struct _fs
{
	FILE * fh ;
	BOOL fBOL ;
	SS * pssBuffered ;
	int rgibMark[3] ;
	int ibMarkMic ;
} FS ;

/*
 *	Contains information about currently open file
 */

FS fsOpen ;

/*
 *	Purpose:
 *		Initialize file I/O.  This routine should be called before
 *		doing any file processing.
 *
 *	Parameters:
 *		None.
 *
 *	Return value:
 *		None.
 */

_public void InitFile()
{
	fsOpen.fh = (FILE *)NULL ;
}

/*
 *	Purpose:
 *		Prepare a file for input using the input processing routines
 *		in this subsystem.
 *
 *	Parameters:
 *		sz:	pathname of file.
 *
 *	Return value:
 *		Returns whether it was successful in opening the file.
 *
 *	Impl:
 *		The file name is copied into a new data area, so the caller
 *		may free it up if desired.
 */

_public BOOL FOpenFile( sz )
char * sz ;
{
	/* Buffer size used for reads */
#define		cbBufMax	512
	FILE * fh ;

	assert( fsOpen.fh == (FILE *)NULL ) ;
	if ( (fsOpen.fh =  fopen( sz, "r" )) == (FILE *)NULL )
	{
		Error( errFileOpen, sz ) ;
		return( fFalse ) ;
	}
	SetFile( sz ) ;
	fsOpen.fBOL = fTrue ;
	fsOpen.pssBuffered = PssBlank( cbBufMax ) ;
	fsOpen.ibMarkMic = fsOpen.rgibMark[0]
			 = fsOpen.rgibMark[1] = fsOpen.rgibMark[2] = -1 ;
	return( fTrue ) ;
}

/*
 *	Purpose:
 *		Close the current file.
 *
 *	Parameters:
 *		None.
 *
 *	Return value:
 *		None.
 */

_public void CloseFile()
{
	assert( fsOpen.fh != (FILE *)NULL ) ;
	FreePss( fsOpen.pssBuffered ) ;
	fclose( fsOpen.fh ) ;
	fsOpen.fh = (FILE *)NULL ;
	SetFile( (char *)NULL ) ;
}

/*
 *	Purpose:
 *		Get next character from the file.
 *
 *	Parameters:
 *		None.
 *
 *	Return value:
 *		The character read, or else EOF indicating we're at end of file.
 */

_public int ChGet()
{
	SS * pss = fsOpen.pssBuffered ;
	int ibMic ;
	int ch ;

	assert( fsOpen.fh != (FILE *)NULL ) ;
	assert( pss != (SS *)NULL ) ;
	assert( pss->pbf != (BF *)NULL ) ;

	/* The buffer is empty, refill it */
	if ( pss->ibMic == pss->ibMac )
	{
		if ( fsOpen.ibMarkMic >= 0 )
		{
			ibMic = fsOpen.ibMarkMic ;
			if ( fsOpen.rgibMark[0] >= 0 )
				fsOpen.rgibMark[0] -= ibMic ;
			if ( fsOpen.rgibMark[1] >= 0 )
				fsOpen.rgibMark[1] -= ibMic ;
			if ( fsOpen.rgibMark[2] >= 0 )
				fsOpen.rgibMark[2] -= ibMic ;
			fsOpen.ibMarkMic -= ibMic ;
		}
		else
			ibMic = pss->ibMic ;
		if ( !FGetLine( fsOpen.fh, pss, ibMic ) )
			return( EOF ) ;
	}

	/* Take character from the buffer */
	ch = pss->pbf->rgb[pss->ibMic++] ;
	if ( fsOpen.fBOL = (ch == '\n') )
		ChgLineCount( 1 ) ;
	return( ch ) ;
}

/*
 * 	Purpose:
 *		Read past the the next new line mark
 *
 *	Parameters:
 *		None
 *	
 *	Return Value:
 *		If hit EOF before end of line, return fFalse,
 *		otherwise return fTrue
 */

BOOL FReadln()
{
	SS * pss = fsOpen.pssBuffered ;

	assert( fsOpen.fh != (FILE *)NULL ) ;
	assert( pss != (SS *)NULL ) ;
	assert( pss->pbf != (BF *)NULL ) ;
	if ( fsOpen.fBOL = (pss->pbf->rgb[pss->ibMac-1] == '\n') )
		ChgLineCount( 1 ) ;
	pss->ibMic = pss->ibMac ;
	return( fsOpen.fBOL ) ;
}

/*
 *	Purpose:
 *		Move back one character in the input stream.  This character
 *		must be on the current line.  It is impossible to move back to
 *		the previous line.
 *
 *	Parameters:
 *		None.
 *
 *	Return value:
 *		None
 */

_public void UngetCh()
{
	SS * pss = fsOpen.pssBuffered ;

	assert( fsOpen.fh != (FILE *)NULL ) ;
	assert( pss != (SS *)NULL ) ;
	assert( pss->pbf != (BF *)NULL ) ;
	assert( pss->ibMic > 0 ) ;
	pss->ibMic -- ;
	if ( pss->ibMic == 0 )
		fsOpen.fBOL = fTrue ;
	else
		fsOpen.fBOL = ( pss->pbf->rgb[pss->ibMic-1] == '\n' ) ;
	if ( pss->pbf->rgb[pss->ibMic] == '\n' )
		ChgLineCount( -1 ) ;
}

/*
 *	Purpose:
 *		Move back in the input stream to the mark indicated.  
 *
 *	Parameters:
 *		iMark:	Mark to move back to
 *
 *	Return value:
 *		None
 */

_public void UngetToMark( iMark )
int iMark ;
{
	SS * pss = fsOpen.pssBuffered ;
	int ib ;
	int cLines ;

	assert( fsOpen.fh != (FILE *)NULL ) ;
	assert( pss != (SS *)NULL ) ;
	assert( pss->pbf != (BF *)NULL ) ;
	assert( iMark >= 0 && iMark < 3 ) ;
	assert( fsOpen.rgibMark[iMark] >= 0 ) ;
	assert( fsOpen.rgibMark[iMark] <= pss->ibMic ) ;
	cLines = 0 ;
	ib = pss->ibMic-1 ;
	while ( ib >= fsOpen.rgibMark[iMark] ) 
		if ( pss->pbf->rgb[ib--] == '\n' )
			cLines ++ ;
	pss->ibMic = fsOpen.rgibMark[iMark] ;
	if ( pss->ibMic == 0 )
		fsOpen.fBOL = fTrue ;
	else
		fsOpen.fBOL = ( pss->pbf->rgb[pss->ibMic-1] == '\n' ) ;
	ChgLineCount( -cLines ) ;
}

/*
 *	Purpose:
 *		Return whether we have read any non-white space on the current
 *		line.
 *
 *	Parameters:
 *		None.
 *
 *	Return value:
 *		Boolean value.
 */

_public BOOL FBOL()
{
	assert( fsOpen.fh != (FILE *)NULL ) ;
	return( fsOpen.fBOL ) ;
}

/*
 *	Purpose:
 *		Record the position of the character just read as the beginning
 *		of a token.  After reading to the end of the token, PssEndMark
 *		can be called to return the token we have read.
 *
 *	Parameters:
 *		iMark:	There are three marks available (0, 1, 2), this 
 *			parameter indicates the mark we are positioning.
 *
 *	Return value:
 *		None
 */

_public void Mark( iMark )
int iMark ;
{
	assert( fsOpen.fh != (FILE *)NULL ) ;
	assert( fsOpen.pssBuffered != (SS *)NULL ) ;
	fsOpen.rgibMark[iMark] = fsOpen.pssBuffered->ibMic - 1 ;
	if ( fsOpen.ibMarkMic < 0 )
		fsOpen.ibMarkMic = fsOpen.pssBuffered->ibMic -1 ;
}

/*
 *	Purpose:
 *		Construct a substring representing a token which starts at the
 *		"Mark"'ed position up to the current position.
 *
 *	Parameters:
 *		iMark:	There are two marks available (0 or 1), this parameter
 *			indicates the mark we are positioning.
 *
 *	Return value:
 *		SS style substring giving the token constructed.
 */

_public SS * PssEndMark( iMark )
int iMark ;
{
	SS * pss = fsOpen.pssBuffered ;
	int ibMark = fsOpen.rgibMark[iMark] ;

	assert( fsOpen.fh != (FILE *)NULL ) ;
	assert( fsOpen.pssBuffered != (SS *)NULL ) ;
	assert( ibMark >= 0 ) ;
	fsOpen.rgibMark[iMark] = -1 ;
	if ( fsOpen.rgibMark[(iMark+1)%3] == -1 )
		fsOpen.ibMarkMic = fsOpen.rgibMark[(iMark+2)%3] ;
	else if ( (fsOpen.rgibMark[(iMark+2)%3] == -1)
	       || (fsOpen.rgibMark[(iMark+1)%3] < fsOpen.rgibMark[(iMark+2)%3]))
		fsOpen.ibMarkMic = fsOpen.rgibMark[(iMark+1)%3] ;
	else
		fsOpen.ibMarkMic = fsOpen.rgibMark[(iMark+1)%3] ;
	return( PssBuild( pss, ibMark, fsOpen.pssBuffered->ibMic ) ) ;
}
