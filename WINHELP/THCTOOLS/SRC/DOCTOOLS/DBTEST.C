/*
 *	dbtest.h
 *
 */

#include <stdio.h>
#include "standard.h"
#include "dbhlp.h"

_subsystem( dbhlp )

/*
 *	
 */

void InitHelp( char * szName ) 
{
	printf( "Initializing help with file %s.\n", szName ) ;
}

void PrintTitle( char * szTitle ) 
{
	printf( "Title: %s\n", szTitle ) ;
}

void PrintKeyword( char * szKeyword ) 
{
	printf( "Keyword: %s\n", szKeyword ) ;
}

void PrintBrowse( char * szBrowse ) 
{
	printf( "Browse: %s\n", szBrowse ) ;
}

void PrintContextString( char * szContextString ) 
{
	printf( "Context string: %s\n", szContextString ) ;
}

void MakeAlias( char * szAlias, char * szContextString ) 
{
	printf( "Alias: %s to %s\n", szAlias, szContextString ) ;
}


void PrintSz( char * sz ) 
{
	printf( "String: %s\n", sz ) ;
}

void PrintBoldSz( char * sz ) 
{
	printf( "Bold String: %s\n", sz ) ;
}

void PrintLink( char * szString, char * szContextString ) 
{
	printf( "Link: From %s to %s\n", szString, szContextString ) ;
}


void EndTopic( void ) 
{
	printf( "\nEnd of Topic.\n\n" ) ;
}

void EndHelp( void ) 
{
	printf( "\nEnd of Help file.\n" ) ;
}
