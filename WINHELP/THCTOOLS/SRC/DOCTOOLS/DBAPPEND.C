/*
 *	dbappend.c
 *
 *	Usage: dbappend database file1 file2 ...
 */

#include <stdio.h>
#include "standard.h"
#include "buffer.h"
#include "db.h"
#include "token.h"
#include "parse.h"

_subsystem( dbappend )

extern int cPss ;
extern int count() ;
/*
 *	Purpose: "main" routine for dbappend.  dbappend extracts information
 *	         about symbols in the source files and appends database records
 *	         to the database file given.
 *
 *	Usage:    dbappend dbfile file1 file2 ...
 *
 */

main( argc, argv )
int argc ;
char * argv[] ;
{
	char * szName ;
	FT ft ;

	/* Start up */

	InitError( argv[0] ) ;
	InitBuffer() ;
	InitFile() ;
	InitDb() ;

	/* Handle command line arguments */

	if ( (szName = SzDbFile( &argv, &argc, ptAppend )) != (char *)NULL )
	{
		if ( argc < 1 )
			Error( errAUsage, (char *)NULL ) ;
		else if ( FOpenDb( szName, fmAppend ) )
		{
			ft = FtFromFile( szName ) ;
			do
			{
				Parse( argv[0], ft ) ;
				argc -- ;
				argv ++ ;
			} while( argc > 0 ) ;
			CloseDb( fmAppend ) ;
		}
	}
}
