/*
 *	dbhlp.h
 *
 */

_subsystem( dbhlp )

/*
 *	The following routines as implemented in dbrtf.c will create
 *	an RTF file which may be compiled into a windows help file.
 *	
 */

void InitHelp( char * szName ) ;

void PrintTitle( char * szTitle ) ;
void PrintKeyword( char * szKeyword ) ;
void PrintBrowse( char * szBrowse ) ;
void PrintContextString( char * szContextString ) ;
void MakeAlias( char * szAlias, char * szContextString ) ;

void PrintSz( char * sz ) ;
void PrintBoldSz( char * sz ) ;
void PrintLink( char * szString, char * szContextString ) ;

void EndTopic( void ) ;
void EndHelp( void ) ;
