/*
 *	dbindex.c
 *
 *	dbindex datbase
 */

#include <stdio.h>
#include <os2.h>
#include <assert.h>
#include "standard.h"
#include "buffer.h"
#include "db.h"
#include "index.h"

void Index( char * ) ;

_subsystem( dbindex )

/*
 *	Purpose: "main" routine for dbindex.  generates symbol name, seek
 *	         position cross reference for database
 *
 *	Usage:    dbindex [dbfile]
 */

main( argc, argv )
int argc ;
char * argv[] ;
{
	char * szName ;

	/* Start up */

	InitError( argv[0] ) ;
	InitBuffer() ;
	InitDb() ;
	InitExpand() ;

	/* Handle command line arguments */

	if ( (szName = SzDbFile( &argv, &argc, ptIndex )) != (char *)NULL )
	{
		if ( argc > 0 )
			Error( errIUsage, (char *)NULL ) ;
		else if ( FtFromFile( szName ) == ftBdb )
			Error( errNoBdb, (char *)NULL ) ;
		else
			Index( szName ) ;
	}
}

/*
 *	Purpose:
 *		Build an index for the symbols in the database.
 *
 *	Parameters:
 *		szName		Name of database file
 */

void Index( szName )
char * szName ;
{
	UN * pun ;
	long lib ;
	long libPrev ;
	long lLine;
	FILE * fh ;
	char * szIndex ;
	char * pch ;
	long lcSymbols ;
	int cbMac;
	int cb ;
	int itec ;

	/*
	 *	Open database file
	 */
	if ( !FOpenDb( szName, fmRead ) )
		return ;

	/*
	 *	Open index file for writing
	 */
	szIndex = (char *)malloc( strlen( szName )+1 ) ;
	assert( szIndex != (char *)NULL ) ;
	strcpy( szIndex, szName ) ;
	pch = szIndex ;
	while( *(pch++) != '.' )
		;
	*(pch++) = 'x' ;
	*pch = '\0' ;
	fh = fopen( szIndex, "w" ) ;
	if ( fh == (FILE *)NULL )
	{
		Error( errIndexCreate, szIndex ) ;
		return ;
	}
	itec = ItecAlloc( fh, 1 ) ;
	printf( "Scanning database...\n" ) ;

	/*
	 *	Run through all the strings in database count them
	 *	and the find maximum length
	 */
	lcSymbols = 0 ;
	cbMac = 0 ;
	pun = PunBlank() ;
	pun->ftDatabase = ftDb ;
	while( FReadDbPro( pun ) )
	{
		if ( pun->utType != utSummary )
		{
			lcSymbols ++ ;
			assert( pun->pssSymbol != (SS*)NULL ) ;
			cb = pun->pssSymbol->ibMac - pun->pssSymbol->ibMic ;
			if ( cb > cbMac )
				cbMac = cb ;
		}
		if ( !FReadDbEpi( (UN *)NULL, ftDb ) )
			return ;
	}
	CloseDb( fmRead ) ;

	/*
	 *	Now rescan the database file and create the
	 *	index file
	 */
	printf( "Creating index file %s...\n", szIndex ) ;
	fprintf( fh, " %11ld %6d\n", lcSymbols, cbMac+cbFixedOverhead ) ;
	if ( !FOpenDb( szName, fmRead ) )
		return ;
	pun = PunBlank() ;
	pun->ftDatabase = ftDb ;
	lib = LibTellDb() ;
	lLine = 1L;
	while( FReadDbPro( pun ) )
	{
		if ( pun->utType != utSummary )
		{
			ToLowerPss( pun->pssSymbol ) ;
			PrintPssExpand( itec, pun->pssSymbol, cbMac );
			fprintf( fh, "%11ld %11ld\n", lib, lLine ) ;
		}
		if ( !FReadDbEpi( (UN *)NULL, ftDb ) )
			return ;
		libPrev = lib ;
		lib = LibTellDb() ;
		lLine += LCountLinesDb( libPrev, lib ) ;
	}
	CloseDb( fmRead ) ;
	printf( "processing complete, now sort the index\n" ) ;
}

