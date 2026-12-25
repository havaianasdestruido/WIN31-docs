/*
 *	dbhlp.c
 *
 *	dbhlp database
 */

#include <stdio.h>
#include <ctype.h>
#include <malloc.h>
#include <string.h>
#include "standard.h"
#include "buffer.h"
#include "db.h"
#include "dbhlp.h"


/*	
 *	Top level browse sequence
 */
#define szTopLevel "xxxTopLevel:x"


/*	
 *	This macro converts a character into one useable in a context string.
 */
#define ChContextCh( ch )     (isalnum( (ch) ) || (ch) == '_' ? (ch) : '.' )


/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/
void PrintIndexHeader( void ) ;
void MakeContextString( SS *, SS *, char * ) ;
void PrintModuleHeader( SS * ) ;
void PrintFunctionHeader( UN * ) ;
void main( int, char ** ) ;
void Lookup( SS *, UT ) ;
void Display( UN ** ppun, UN ** ppunLast ) ;
SL * PslFindAll( void ) ;


_subsystem( dbhlp )

/* Global buffers for links
 */
char rgchT1[1000] ;
char rgchT2[1000] ;


/* Print a newline */
#define PrintNewline( )     PrintSz( "\n" ) 


/*
 *	Purpose:
 *		This function will create a useable context string from
 *		one or two substrings.  
 *
 *	Parameter:
 *		pss1: first substring.
 *		pss2: substring to append to pss1.  This may be NULL.
 *		rgch: Buffer to put context string into.
 *
 *	Return Value:
 *		none.
 */
void MakeContextString( pss1, pss2, rgch )
SS * pss1 ;
SS * pss2 ;
char * rgch ;
{
	int cb1 ;
	int cb2 ;
	int ich ;

	cb1 = pss1->ibMac - pss1->ibMic ;

	/* Copy the first substring, converting non-context string
	 * characters to periods.
	 */
	for (ich = 0; ich < cb1; ++ich)
		rgch[ich] = ChContextCh( pss1->pbf->rgb[ich] ) ;

	if (pss2 == (SS *) NULL)
	{
		rgch[cb1] = '\0' ;
		return ;
	}

	rgch[cb1] = '.' ;
	cb2 = pss2->ibMac - pss2->ibMic ;

	/* Copy the second substring, converting non-context string
	 * characters to periods.
	 */
	for (ich = 0; ich < cb2; ++ich)
		rgch[ich + cb1 + 1] = ChContextCh( pss2->pbf->rgb[ich] ) ;

	rgch[cb1 + cb2 + 1] = '\0' ;
}

/*
 *	Purpose:
 *      Prints out help information for module topics.
 *
 *	Parameters:
 *		pss:	API name of module.
 */
void PrintModuleHeader( pss )
SS * pss ;
{
	char szBuf[200] ;
	char * sz = SzFromPss( pss ) ;

	sprintf( szBuf, "Module '%s'.", sz ) ;
	PrintTitle( szBuf ) ;
	MakeContextString( pss, NULL, szBuf ) ;
	PrintContextString( szBuf ) ;
	PrintKeyword( sz ) ;
	PrintBrowse( szTopLevel ) ;
}

/*
 *	Purpose:
 *      Prints out help information for function, etc. topics.
 *
 *	Parameters:
 *		pun:   Pointer to database information.
 */
void PrintFunctionHeader( pun )
UN * pun ;
{
	char * szSymbol, * szSubsystem, * szContextString ;
	char szBuf[200] ;

	szSymbol = SzFromPss( pun->pssSymbol ) ;
	szSubsystem = SzFromPss( pun->pssSubsystem ) ;

	sprintf( szBuf, "Symbol '%s' in module '%s'.", szSymbol, szSubsystem ) ;
	PrintTitle( szBuf ) ;
	if (pun->fPublic)
	{
		sprintf( szBuf, "%s:x", szSubsystem ) ;
		PrintBrowse( szBuf ) ;
	}
	MakeContextString( pun->pssSubsystem, pun->pssSymbol, rgchT1 ) ;
	PrintContextString( rgchT1 ) ;
	PrintKeyword( szSymbol ) ;
}


/*
 *	Purpose: "main" routine for dbrtf.  constructs RTF file 
 *	         from the database
 *
 *	Usage:    dbhlp dbfile
 */

void main( argc, argv )
int argc ;
char ** argv ;
{
	char * szName ;
	SS * pssApiName ;
	SL * psl ;
	SL * pslT ;
	UN * pun, * punLast ;
	char * sz ;
	BOOL fAny ;
	char szBuf[200] ;

	/* Start up */

	InitError( argv[0] ) ;
	InitBuffer() ;
	InitDb() ;

	/* Handle command line arguments */

	if ( (szName = SzDbFile( &argv, &argc, ptIndex )) != (char *)NULL )
	{
		if( FtFromFile( szName ) != ftDb )
		{
			Error( errNoBdb, "dbhlp" );
			return;
		}

		/* Open it */
		else if ( FOpenDb( szName, fmRead ) )
		{
			/*  Create a list of all subsystems in database */
			psl = PslFindAll() ;
			CloseDb( fmRead ) ;

			InitHelp( szName ) ;

			/* Print out index topic */
			pslT = (SS *) NULL ;
			while((pssApiName=PssDeleteFromPsl(&psl)) != (SS *)NULL)
			{
				sz = SzFromPss( pssApiName ) ;
				MakeContextString( pssApiName, NULL, szBuf ) ;
				PrintLink( sz, szBuf ) ;
				PrintNewline() ;
				SortedInsertPsl( pssApiName, &pslT );
			}
			EndTopic( ) ;
			psl = pslT ;

			/* Print out information for each subsystem */
			while((pssApiName=PssDeleteFromPsl(&psl)) != (SS *)NULL)
			{

				/* Print out introduction */
				PrintModuleHeader( pssApiName );

				/* Print out summary text */
				FOpenDb( szName, fmRead ) ;
				Lookup( pssApiName, utSummary ) ;
				CloseDb( fmRead ) ;
		
				/* Print out the typedef's */
				FOpenDb( szName, fmRead ) ;
				Lookup( pssApiName, utTypedef ) ;
				CloseDb( fmRead ) ;
		
				/* Print out the variable declarations */
				FOpenDb( szName, fmRead ) ;
				Lookup( pssApiName, utData ) ;
				CloseDb( fmRead ) ;
		
				/* Print out the #define's */
				FOpenDb( szName, fmRead ) ;
				Lookup( pssApiName, utDefine ) ;
				CloseDb( fmRead ) ;
		
				/* Print out the functions */
				FOpenDb( szName, fmRead ) ;
				Lookup( pssApiName, utFunction ) ;
				CloseDb( fmRead ) ;

				/* Free up the pss */
				FreePss( pssApiName ) ;

				/* Page break */
				EndTopic( ) ;
			}

			/* Now print everything in database, except summaries */
			pun = PunBlank() ;
			pun->ftDatabase = ftDb ;
			punLast = (UN *) NULL ;
			fAny = fFalse ;

			FOpenDb( szName, fmRead ) ;
			while( FReadDbPro( pun ) )
			{
				if ( pun->utType != utSummary )
				{
					if ( !FReadDbEpi( pun, pun->ftDatabase ) )
						break ;
					Display( &pun, &punLast ) ;
					fAny = fTrue;
				}
				else if ( !FReadDbEpi( (UN *)NULL, pun->ftDatabase ) )
					break ;
			}
			if ( fAny )
			{
				sz = SzFromPss( punLast->pssGeneral ) ;
				PrintSz( sz ) ;
				sz = SzFromPss( punLast->pssImplement ) ;
				PrintSz( sz ) ;
				PrintNewline() ;
			}
			FreePun( pun ) ;
			if (punLast != (UN *) NULL)
				FreePun( punLast ) ;
			
			CloseDb( fmRead ) ;
			EndHelp( ) ;
		}
	}
}

/*
 *	Purpose:
 *		Lookup up the public symbols in database matching a certain
 *		API, and print them out to the module summary topic.
 *
 *	Parameters:
 *		pss:	API name
 *		ut:	select only public symbols matching this type
 */

void Lookup( pss, ut )
SS * pss ;
UT ut ;
{
	UN * pun ;
	CM cm ;
	BOOL fNeedHeader = fTrue ;
	char * szSymbol, * sz ;

	/*
	 *	Run through all the strings in database and match
	 */
	pun = PunBlank() ;
	pun->ftDatabase = ftDb ;

	while( FReadDbPro( pun ) )
	{
		if ( pun->fPublic && pun->utType == ut )
		{
			if ( !FReadDbEpi( pun, pun->ftDatabase ) )
				break ;
			cm = CmCmpiPss( pss, pun->pssSubsystem ) ;
			if ( cm == cmEq )
			{
				if ( fNeedHeader )
				{
					switch( ut )
					{
					case utTypedef :
						PrintBoldSz( "\nEXPORTED TYPES\n" ) ;
						break ;
					case utFunction :
						PrintBoldSz( "\nEXPORTED FUNCTIONS\n" ) ;
						break ;
					case utData :
						PrintBoldSz( "\nEXPORTED VARIABLES\n" ) ;
						break ;
					case utDefine :
						PrintBoldSz( "\nEXPORTED CONSTANTS AND MACROS\n");
						break ;
					}
					fNeedHeader = fFalse ;
				}
				if (ut == utSummary)
				{
					sz = SzFromPss( pun->pssGeneral ) ;
					PrintSz( sz ) ;
					PrintNewline() ;
				}
				else
				{
					/* Create appropriate link string */
					szSymbol = SzFromPss( pun->pssSymbol ) ;
					MakeContextString( pun->pssSubsystem, pun->pssSymbol, rgchT1 ) ;
					PrintLink( szSymbol, rgchT1 ) ;
					PrintNewline() ;
				}
			}
		}
		else if ( !FReadDbEpi( (UN *)NULL, pun->ftDatabase ) )
			break ;
	}
	FreePun( pun ) ;
}


/*
 *	Purpose:
 *		Display current record, compare general comments of this
 *		record to previous record.  If different, or if ppunLast
 *		is null, it will print the general comment of the last
 *		one, and a page break.  If it is the same, add the new
 *		context string to the alias map.
 *
 *	Parameter:
 *		ppun:		Pointer to current record
 *		ppunLast:	Pointer to previous record
 *
 *	Return Value:
 *		None
 */

void Display( ppun, ppunLast )
UN ** ppun ;
UN ** ppunLast ;
{
	UN * pun = *ppun ;
	UN * punLast = *ppunLast ;
	char * sz ;

	if ( punLast == (UN *) NULL ||
		CmCmpPss( pun->pssGeneral, punLast->pssGeneral ) != cmEq ||
        CmCmpPss( pun->pssImplement, punLast->pssImplement ) != cmEq )
	{
		if ( punLast != (UN *) NULL )
		{
			sz = SzFromPss( punLast->pssGeneral ) ;
			PrintSz( sz ) ;
			sz = SzFromPss( punLast->pssImplement ) ;
			PrintSz( sz ) ;
			PrintNewline() ;
			EndTopic( ) ;
		}
		else
		{
			punLast = PunBlank( ) ;
			punLast->ftDatabase = ftDb ;
		}
		PrintFunctionHeader( pun ) ;
		sz = SzFromPss( pun->pssDeclare ) ;
		PrintBoldSz( sz ) ;
		PrintNewline() ;
		*ppun = punLast ;
		*ppunLast = pun ;
	}
	else
	{
		sz = SzFromPss( pun->pssSymbol ) ;
		PrintKeyword( sz ) ;
		if ( CmCmpPss( pun->pssDeclare, punLast->pssDeclare ) != cmEq )
		{
			sz = SzFromPss( pun->pssDeclare ) ;
			PrintBoldSz( sz ) ;
			PrintNewline() ;
		}
		MakeContextString( pun->pssSubsystem, pun->pssSymbol, rgchT1 ) ;
		MakeContextString( punLast->pssSubsystem, punLast->pssSymbol, rgchT2 ) ;
		MakeAlias( rgchT1, rgchT2 ) ;
	}
}

/*
 *	Purpose:
 *		Produce a list of all the subsystems in the database.
 *
 *	Parameters:
 *		None.
 *	
 *	Return Value:
 *		Pointer to sorted list of subsystems, possibly empty.
 *
 *	Assumes:
 *		Database file has just been opened for reading.
 */
SL * PslFindAll( )
{
	SL * psl = (SL *)NULL ;
	UN * pun ;

	/*
	 *	Run through all the strings in database and insert unique
	 *  subsystem names.
	 */
	pun = PunBlank() ;
	pun->ftDatabase = ftDb ;
	while( FReadDbPro( pun ) )
	{
		if ( !FReadDbEpi( (UN *)NULL, ftDb ) )
			break ;
		if ( pun->fPublic )
			SortedInsertPsl( pun->pssSubsystem, &psl );
	}
	FreePun( pun ) ;
	return( psl ) ;
}
