/*
 *	index.c
 *
 *	This file contains routines for searching an index built for fast
 *	searching of the doctools database.
 */

#include <stdio.h>
#include <assert.h>
#include "standard.h"
#include "index.h"

/*
 *	Purpose:
 *		Search a string in a file based index.  It will insert
 *		all seek offsets that it finds into the seek list.
 *	Parameters:
 *		szName		name to search for
 *		fPrefixOk	whether we accept prefix match
 *		fh		file to search
 *		lcNames		number of names in index
 *		cbEntry		size of a single entry in index
 *	Return Value:
 *		fTrue if search completed
 *		fFalse if we ran out of array space
 */		

BOOL FSearch( szName, fPrefixOk, fh, lcNames, cbEntry )
char * szName ;
BOOL fPrefixOk ;
FILE * fh ;
long lcNames ;
int cbEntry ;
{
	long lcNamesMic = 0 ;
	long lcNamesMac = lcNames ;
	long lcNamesMid ;
	long lc ;
	long lpos ;
	CMP cmp ;

	/*  This loop finds the first match if any using binary search */
	while( 1 )
	{
		if ( lcNamesMic == lcNamesMac )
			return( fTrue ) ;
		lcNamesMid = (lcNamesMic + lcNamesMac)/2 ;
		cmp = CmpCompare(szName,fPrefixOk,fh,lcNamesMid,cbEntry,&lpos);
		if ( cmp == cmpLt )
			lcNamesMac = lcNamesMid ;
		else if ( cmp == cmpGt )
		{
			if ( lcNamesMic == lcNamesMid )
				return( fTrue ) ;
			lcNamesMic = lcNamesMid ;
		}
		else if ( FInsertSklst( lpos ) )
			break ;
		else
			return( fFalse ) ;
	}
	/* This loop looks forward for more matches if any */
	lc = lcNamesMid ;
	while ( ++lc < lcNamesMac )
	{
		cmp = CmpCompare( szName, fPrefixOk, fh, lc, cbEntry, &lpos);
		if ( cmp == cmpLt )
			break ;
		else
		{
			assert( cmp == cmpEq ) ;
			if ( !FInsertSklst( lpos ) )
				return( fFalse ) ;
		}
	}
	/* This loop looks backward for more matches if any */
	lc = lcNamesMid ;
	while ( --lc >= lcNamesMic )
	{
		cmp = CmpCompare( szName, fPrefixOk, fh, lc, cbEntry, &lpos);
		if ( cmp == cmpGt )
			break ;
		else
		{
			assert( cmp == cmpEq ) ;
			if ( !FInsertSklst( lpos ) )
				return( fFalse ) ;
		}
	}
	return( fTrue ) ;
}

/*
 *	Purpose:
 *		Compare a string against an entry in a file based
 *		index.
 *
 *	Parameters:
 *		szString:   string to compare against index entry
 *		fPrefixOk:  indicates whether a prefix match is ok
 *		fh:	    handle on the file
 *		liEntry:    index of the entry to check
 *		cbEntry:    size of each entry in bytes
 *		plpos:      seek position in the database
 *
 *	Return Value:
 *		cmpEq, cmpGt, or cmpLt indicating whether the
 *		string "szString" matches, is greater, or is less
 *		the entry string.
 */

CMP CmpCompare( szString, fPrefixOk, fh, liIndex, cbEntry, plpos )
char * szString ;
BOOL fPrefixOk ;
FILE * fh ;
long liIndex ;
int cbEntry ;
long * plpos ;
{
	long lpos ;
	char * pch ;
	int ich ;
	int db ;
	int ch ;

	lpos = 20 /*header length*/ + liIndex * cbEntry ;
	fseek( fh, lpos, SEEK_SET ) ;
	pch = szString ;
	ich = 0 ;
	while ( *pch && ich++ < cbEntry-cbFixedOverhead /*size of entry devoted to string*/ )
	{
		ch = getc( fh ) ;
		/*
			This is to compensate for an evil bug in seek.  We may seek to
			one position before where we are supposed to go!
		*/
		if ( ich == 1 && ch == '\n' )
			ch = getc( fh ) ;
		db = *( pch ++ ) - ch ;
		if ( db > 0 )
			return( cmpGt ) ;
		else if ( db < 0 )
			return( cmpLt ) ;
	}
	if ( *pch )
		return( cmpGt ) ;
	ch = getc( fh ) ;
	if ( !fPrefixOk && ch != ' ' )
		return( cmpLt ) ;
	while ( ich++ < cbEntry-cbFixedOverhead )
		getc( fh ) ;
	fscanf( fh, "%ld", plpos ) ;
	return( cmpEq ) ;
}



#define	clposMax	10

typedef struct _sklst
{
	int ilposMic ;
	int ilposMac ;
	long rglpos[clposMax] ;
} SKLST ;

SKLST sklst ;

/*
 *	Purpose:
 *		Initialize the list of seek entries to empty.
 *	Parameter:
 *		None
 *	Return Value:
 *		None
 */

void InitSklst()
{
	sklst.ilposMic = sklst.ilposMac = 0 ;
}

/*
 *	Purpose:
 *		Insert a seek position into the list in sorted
 *		order.  Duplicates not inserted.
 *	Parameter:
 *		lpos:	seek position
 *	Return Value:
 *		fTrue if successful, fFalse if list full
 */

BOOL FInsertSklst( lpos )
long lpos ;
{
	int ilpos ;
	long lposSave;

	if ( sklst.ilposMac == clposMax )
	{
		if( sklst.ilposMic == 0 )
			return( fFalse ) ;
		assert( fFalse ) ;
		/* we haven't put in code to push out the array
		   since we don't need it.  This will catch this
		   case if we try to use the API differently*/
	}
	ilpos = sklst.ilposMic ;
	while ( ilpos < sklst.ilposMac )
	{
		if ( lpos == sklst.rglpos[ilpos] )
			return( fTrue ) ;
		else if ( lpos <= sklst.rglpos[ilpos] )
		{
			lposSave = sklst.rglpos[ilpos] ;
			sklst.rglpos[ilpos] = lpos ;
			lpos = lposSave ;
		}
		ilpos ++ ;
	}
	sklst.rglpos[sklst.ilposMac++] = lpos ;
	return( fTrue ) ;
}

/*
 *	Purpose:
 *		Take out the next seek position from the list 
 *	Parameter:
 *		plpos:	seek position
 *	Return Value:
 *		fTrue if successful, fFalse if list empty
 */

BOOL FRemoveSklst( plpos )
long * plpos ;
{
	if ( sklst.ilposMic == sklst.ilposMac )
		return( fFalse ) ;
	*plpos = sklst.rglpos[sklst.ilposMic++] ;
	return( fTrue ) ;
}
