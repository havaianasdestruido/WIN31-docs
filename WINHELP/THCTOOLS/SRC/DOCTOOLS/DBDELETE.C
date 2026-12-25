/*
 *	dbdelete.c
 *
 *	dbdelete datbase file1 file2 ...
 */

#include <stdio.h>
#include <os2.h>
#include "standard.h"
#include "buffer.h"
#include "db.h"

void Filter( char **, int ) ;

_subsystem( dbdelete )

/*
 *	Purpose: "main" routine for dbdelete.  reads the database file
 *	         examines each symbol.  if belongs to any of the files
 *		 in the list, this symbol will be discarded.  otherwise
 *		 writes the record back out to xxxxxx.db.  when finished
 *		 this file is renamed to the original file
 *	
 *	Usage:    dbdelete dbfile file1 file2 ...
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

	/* Handle command line arguments */

	if ( (szName = SzDbFile( &argv, &argc, ptDelete )) != (char *)NULL )
	{
		if ( argc < 1 )
			Error( errDUsage, (char *)NULL ) ;
		else if ( FtFromFile( szName ) == ftBdb )
			Error( errNoBdb, (char *)NULL ) ;
		else if ( FOpenDb( szName, fmRead )
		&& FOpenDb( "xxxxx.db", fmWrite ))
		{
			Filter( argv, argc ) ;
			CloseDb( fmRead ) ;
			CloseDb( fmWrite ) ;
			if ( DosDelete( szName, 0L ) != 0 )
				Error( errDelete, szName ) ;
			else if ( DosMove( "xxxxx.db", szName, 0L ) != 0 )
				Error( errMove, szName ) ;
		}
	}
}

/*
 *	Purpose:
 *		Read each record and decide whether to write it out or to
 *		ignore it.
 *
 *	Parameters:
 *		rgsz:	array of ASCIIZ strings which are the file names
 *		iszMac:	size of this array
 */

void Filter( rgsz, iszMac )
char ** rgsz ;
int iszMac ;
{
	UN * pun ;
	int isz ;

	/*
	 *	Convert each file name to lower case
	 */
	for ( isz = 0 ; isz < iszMac ; isz ++ )
		ToLowerSz( rgsz[isz] ) ;

	/*
	 *	Run through all the strings in database and match
	 */
	pun = PunBlank() ;
	pun->ftDatabase = ftDb ;
	while( FReadDbPro( pun ) && FReadDbEpi( pun, ftDb ) )
		for ( isz = 0 ; isz < iszMac ; isz ++ )
			if ( CmCmpSzPss( rgsz[isz], pun->pssFileName ) != cmEq )
				WriteDb( pun ) ;
}
