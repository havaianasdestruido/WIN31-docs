/*
 *	dbquery.c
 *
 *	dbquery datbase symbol1 symbol2 ...
 */

#include <stdio.h>
#include <os2.h>
#include <assert.h>
#include "standard.h"
#include "buffer.h"
#include "db.h"
#include "index.h"

void Lookup( int, char *, char **, int ) ;
void Display( int, UN **, UN ** ) ;
BOOL FUseIndex( int, char *, char **, BOOL *, int, UT ) ;

_subsystem( dbquery )

/*
 *	Purpose: "main" routine for dbquery.  looks up information on
 *	         each symbol listed in database file.
 *
 *	Usage:    dbquery [dbfile] [/mftv] symbol1 symbol2 ...
 */

main( argc, argv )
int argc ;
char * argv[] ;
{
	char * szName ;
	int itec ;

	/* Start up */

	InitError( argv[0] ) ;
	InitBuffer() ;
	InitDb() ;
	InitExpand() ;
	itec = ItecAlloc( stdout, cchTabStop ) ; 

	/* Handle command line arguments */

	if ( (szName = SzDbFile( &argv, &argc, ptQuery )) != (char *)NULL )
	{
		if ( FtFromFile( szName ) == ftBdb )
			Error( errNoBdb, (char *)NULL ) ;
		else if ( FOpenDb( szName, fmRead ) )
		{
			Lookup( itec, szName, argv, argc ) ;
			CloseDb( fmRead ) ;
		}
	}
}

/*
 *	Purpose:
 *		Lookup up the symbols in database and print out information
 *		found.  Symbol names can be prefixes of longer symbols.
 *
 *	Parameters:
 *		itec:	handle on tab expansion context
 *		szName: name of database file
 *		rgsz:	array of ASCIIZ strings which are the symbol names\
 *		iszMac:	size of this array
 */

void Lookup( itec, szName, rgsz, iszMac )
int itec ;
char * szName ;
char ** rgsz ;
int iszMac ;
{
	UN * punLast ;
	UN * pun ;
	UN * punUse ;
	CM cm ;
	int isz ;
	BOOL * rgfExact ;
	char * pch ;
	UT ut = utMax ;

	/*
	 *	Convert each search string to lower case
	 */
	if ( iszMac > 0 )
	{
		rgfExact = (BOOL *)malloc( iszMac * sizeof(BOOL) ) ;
		if ( rgfExact == (BOOL *)NULL )
		{
			Error( errNoMem, (char *)NULL ) ;
			DosExit( EXIT_PROCESS, 1 ) ;
		}
		for ( isz = 0 ; isz < iszMac ; isz ++ )
		{
			ToLowerSz( rgsz[isz] ) ;
			rgfExact[isz] = fTrue ;
			for ( pch = rgsz[isz] ; *pch != '\0' ; pch ++ )
				if ( *pch == '*' )
				{
					*pch = '\0' ;
					rgfExact[isz] = fFalse ;
					break ;
				}
		}
	}

	/*
	 *	Check for a flag argument at the beginning 
	 */
	if ( iszMac > 0 && (rgsz[0][0] == '/' || rgsz[0][0] == '-')  )
	{
		if ( rgsz[0][1] != '\0' || rgsz[0][2] == '\0' )
		{
			switch( rgsz[0][1] )
			{
			case 't' :
				ut = utTypedef ;
				break ;
			case 'f' :
				ut = utFunction ;
				break ;
			case 'm' :
				ut = utDefine ;
				break ;
			case 'v' :
				ut = utData ;
				break ;
			default :
				goto BadSwitch ;
			}
		}
		else
		{
BadSwitch:
			Error( errSwitch, rgsz[0] ) ;
			return ;
		}
		iszMac -- ;
		rgsz ++ ;
		rgfExact ++ ;
	}
	
	/*
	 *	Use the index if possible, otherwise run through all the
	 *	strings in the database
	 */
	if ( iszMac == 0 || !FUseIndex(itec,szName,rgsz,rgfExact,iszMac,ut))
	{
		pun = PunBlank() ;
		punLast = PunBlank() ;
		pun->ftDatabase = punLast->ftDatabase = ftDb ;
		while( FReadDbPro( pun ) )
		{
			if ( ut != utMax && pun->utType != ut )
				punUse = (UN *)NULL ;
			else if ( iszMac != 0 )
			{
				punUse = (UN *)NULL ;
				ToLowerPss( pun->pssSymbol ) ;
				for ( isz = 0 ; isz < iszMac ; isz ++ )
				{
					cm=CmCmpSzPss(rgsz[isz],pun->pssSymbol);
					if ( cm == cmEq
					|| (!rgfExact[isz] && cm == cmPre ))
						punUse = pun ;
				}
			}
			else
				punUse = pun ;
			if ( !FReadDbEpi( punUse, ftDb ) )
				return ;
			if ( punUse != (UN *)NULL )
				Display( itec, &pun, &punLast ) ;
		}
		PrintPssExpand( itec, punLast->pssGeneral, 0 ) ;
		PrintPssExpand( itec, punLast->pssImplement, 0 ) ;
		PrintExpand( itec, "\n" );
	}
}

/*
 *	Purpose:
 *		Display record
 *
 *	Parameter:
 *		itec:		Handle on tab expansion context
 *		ppun:		Pointer to record
 *		ppunLast:	Pointer to previous record
 *
 *	Return Value:
 *		None
 */

void Display( itec, ppun, ppunLast )
int itec ;
UN ** ppun ;
UN ** ppunLast ;
{
	static BOOL fHavePrinted = fFalse ;
	UN * pun = *ppun ;
	UN * punLast = *ppunLast ;

	ToLowerPss( pun->pssSubsystem ) ;
	ToLowerPss( punLast->pssSubsystem ) ;
	if ( CmCmpPss( pun->pssSubsystem, punLast->pssSubsystem ) != cmEq
	|| CmCmpPss( pun->pssFileName, punLast->pssFileName ) != cmEq
	|| CmCmpPss( pun->pssGeneral, punLast->pssGeneral ) != cmEq
	|| CmCmpPss( pun->pssImplement, punLast->pssImplement ) != cmEq
	|| pun->fPublic != punLast->fPublic )
	{
		PrintPssExpand( itec, punLast->pssGeneral, 0 ) ;
		PrintPssExpand( itec, punLast->pssImplement, 0 ) ;
		if ( fHavePrinted )
			PrintExpand( itec, "\n------\n" );
		else
			fHavePrinted = fTrue ;
		if ( pun->fPublic )
			PrintExpand( itec, "Part of the API for subsystem '") ;
		else
			PrintExpand( itec, "Part of subsystem '") ;
		PrintPssExpand( itec, pun->pssSubsystem, 0 ) ;
		PrintExpand( itec, "' defined in file '") ;
		PrintPssExpand( itec, pun->pssFileName, 0 ) ;
		PrintExpand( itec, "'\n\n" ) ;
	}
	PrintPssExpand( itec, pun->pssDeclare, 0 ) ;
	PrintExpand( itec, "\n") ;
	*ppun = punLast ;
	*ppunLast = pun ;
}

/*
 *	Purpose:
 *		Look for an index file.  If it is exists, then
 *		use it to scan for the names and build up a list
 *		of seek offsets.  Then seek to those offsets in
 *		the file and display those records
 *	Parameters:
 *		itec:	   tab expansion context
 *		szName:    file name of database
 *		rgsz:      array of query strings
 *		rgfExact:  flags indicating whether we want exact match
 *		iszMac:    length of "rgsz"
 *		ut:	   type of object being searched
 *	Return Value:
 *		fTrue if we could use the index file
 *		fFalse if not
 */
BOOL FUseIndex( itec, szName, rgsz, rgfExact, iszMac, ut )
int itec ;
char * szName ;
char ** rgsz ;
BOOL * rgfExact ;
int iszMac ;
UT ut ;
{
	char * szIndex ;
	int isz ;
	long lib ;
	UN * pun ;
	UN * punLast ;
	char * pch ;
	FILE * fh ;
	long lcNames ;
	int cbEntry ;

	/* Build the file name */
	szIndex = (char *)malloc( strlen( szName ) ) ;
	assert( szIndex != NULL ) ;
	pch = szIndex ;
	while( (*(pch++) = *(szName++)) != '.' )
		;
	*(pch++) = 'x' ;
	*pch = '\0' ;

	/* Open the index file */
	fh = fopen( szIndex, "r" ) ;
	free( szIndex ) ;
	if ( fh == NULL
	|| fscanf( fh, "%ld %d", &lcNames, &cbEntry ) != 2 )
		return( fFalse ) ;

	/* Search the index */
	InitSklst() ;
	for ( isz = 0 ; isz < iszMac ; isz ++ )
		if ( !FSearch(rgsz[isz], !rgfExact[isz], fh, lcNames, cbEntry) )
			return( fFalse ) ;

	/* Now go through the seek indices */
	pun = PunBlank() ;
	punLast = PunBlank() ;
	pun->ftDatabase = punLast->ftDatabase = ftDb ;
	while( FRemoveSklst( &lib ) )
	{
		SeekDb( lib ) ;
		if( !FReadDbPro( pun ) )
			assert( fFalse ) ;
		if ( ut != utMax && pun->utType != ut )
			continue ;
		if ( !FReadDbEpi( pun, ftDb ) )
			assert( fFalse ) ;
		Display( itec, &pun, &punLast ) ;
	}
	PrintPssExpand( itec, punLast->pssGeneral, 0 ) ;
	PrintPssExpand( itec, punLast->pssImplement, 0 ) ;
	PrintExpand( itec, "\n" );
	return( fTrue ) ;
}
