/*
 *	dbapi.c
 *
 *	dbapi database apiname 
 */

#include <stdio.h>
#include <ctype.h>
#include "standard.h"
#include "buffer.h"
#include "db.h"

void Lookup( int, SS *, UT, FT ) ;
void Display( int, UN **, UN ** ) ;
void BDisplay( int, UN * ) ;
SL * PslExpandWild( char *, FT ) ;

_subsystem( dbapi )

/*
 *	Purpose: "main" routine for dbapi.  constructs description of
 *	         API from the database
 *
 *	Usage:    dbapi dbfile api_name
 */

main( argc, argv )
int argc ;
char ** argv ;
{
	char * szName ;
	SS * pssApiName ;
	int itec;
	SL * psl ;
	FT ft ;

	/* Start up */

	InitError( argv[0] ) ;
	InitBuffer() ;
	InitDb() ;
	InitExpand() ;
	itec = ItecAlloc( stdout, cchTabStop ) ;

	/* Handle command line arguments */

	if ( (szName = SzDbFile( &argv, &argc, ptApi )) != (char *)NULL )
	{

		ft = FtFromFile( szName ) ;

		/* Check on the number of arguments */
		if ( argc != 1 )
			Error( errPUsage, (char *)NULL ) ;
	
		/* Open it */
		else if ( FOpenDb( szName, fmRead ) )
		{
			/*  Expand while cards */
			ToLowerSz( argv[0] ) ;
			psl = PslExpandWild( argv[0], ft ) ;

			/* Print out information for each wild card expansion */
			while((pssApiName=PssDeleteFromPsl(&psl)) != (SS *)NULL)
			{

				if ( ft == ftDb )
				{
					/* Print out introduction */
					PrintExpand( itec, "SUBSYSTEM '" ) ;
					PrintPssExpand( itec, pssApiName, 0 ) ;
					PrintExpand( itec, "'\n\n" ) ;

					/* Print out summary text */
					FOpenDb( szName, fmRead ) ;
					Lookup( itec,pssApiName,utSummary,ft ) ;
					CloseDb( fmRead ) ;
				}
		
				/* Print out the typedef's */
				FOpenDb( szName, fmRead ) ;
				Lookup( itec, pssApiName, utTypedef, ft ) ;
				CloseDb( fmRead ) ;
		
				/* Print out the variable declarations */
				FOpenDb( szName, fmRead ) ;
				Lookup( itec, pssApiName, utData, ft ) ;
				CloseDb( fmRead ) ;
		
				/* Print out the #define's */
				FOpenDb( szName, fmRead ) ;
				Lookup( itec, pssApiName, utDefine, ft ) ;
				CloseDb( fmRead ) ;
		
				/* Print out the functions */
				FOpenDb( szName, fmRead ) ;
				Lookup( itec, pssApiName, utFunction, ft ) ;
				CloseDb( fmRead ) ;

				/* Free up the pss */
				FreePss( pssApiName ) ;

				/* Separators */
				PrintExpand( itec, "\n\n\n\n" ) ;
			}
		}
	}
}

/*
 *	Purpose:
 *		Lookup up the public symbols in database matching a certain
 *		API.
 *
 *	Parameters:
 *		itec:	Handle on tab expansion context
 *		pss:	API name
 *		ut:	select only public symbols matching this type
 *		ft:	type of database
 */

void Lookup( itec, pss, ut, ft )
int itec ;
SS * pss ;
UT ut ;
FT ft ;
{
	UN * pun ;
	UN * punLast ;
	BOOL fAny = fFalse ;
	CM cm ;

	/*
	 *	Run through all the strings in database and match
	 */
	pun = PunBlank() ;
	pun->ftDatabase = ft ;
	if ( ft == ftDb )
	{
		Display( itec, (UN **)NULL, (UN **)NULL ) ;
		punLast = PunBlank() ;
		punLast->ftDatabase = ft ;
	}
	else
		BDisplay( itec, (UN *)NULL ) ;
	while( FReadDbPro( pun ) )
	{
		if ( pun->fPublic && pun->utType == ut )
		{
			if ( !FReadDbEpi( pun, pun->ftDatabase ) )
				break ;
			ToLowerPss( pun->pssSubsystem ) ;
			cm = CmCmpPss( pss, pun->pssSubsystem ) ;
			if ( cm == cmEq )
			{
				fAny = fTrue ;
				if ( ft == ftDb )
					Display( itec, &pun, &punLast ) ;
				else
					BDisplay( itec, pun ) ;
			}
		}
		else if ( !FReadDbEpi( (UN *)NULL, pun->ftDatabase ) )
			break ;
	}
	if ( fAny && ft == ftDb )
	{
		PrintPssExpand( itec, punLast->pssGeneral, 0 ) ;
		PrintExpand( itec, "\n" );
	}
	FreePun( pun ) ;
	if ( ft == ftDb )
		FreePun( punLast ) ;
}

/*
 *	Purpose:
 *		Display current record, compare general comments of this
 *		record to previous record.  If different will print
 *		general comment of last one, and possibly dashes before
 *		printing current one.
 *
 *		This should be called with ppun = NULL whenever you start
 *		a new section of the API.
 *
 *	Parameter:
 *		itec:		Handle on tab expansion context
 *		ppun:		Pointer to current record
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
	UN * pun = *ppun ;
	UN * punLast = *ppunLast ;
	static BOOL fNeedHeader ;
	static BOOL fUseDashes ;

	if ( ppun == (UN **)NULL )
	{
		fNeedHeader = fTrue ;
		fUseDashes = fFalse ;
		return ;
	}
	if ( fNeedHeader )
	{
		switch( (*ppun)->utType )
		{
		case utTypedef :
			PrintExpand( itec, "\n\nEXPORTED TYPES\n\n" ) ;
			break ;
		case utFunction :
			PrintExpand( itec, "\n\nEXPORTED FUNCTIONS\n\n" ) ;
			break ;
		case utData :
			PrintExpand( itec, "\n\nEXPORTED VARIABLES\n\n" ) ;
			break ;
		case utDefine :
			PrintExpand( itec,
				"\n\nEXPORTED CONSTANTS AND MACROS\n\n");
			break ;
		}
		fNeedHeader = fFalse ;
	}
	if ( CmCmpPss( pun->pssGeneral, punLast->pssGeneral ) != cmEq )
	{
		PrintPssExpand( itec, punLast->pssGeneral, 0 ) ;
		if ( fUseDashes )
			PrintExpand( itec, "\n------\n") ;
		else
			fUseDashes = fTrue ;
	}
	PrintPssExpand( itec, pun->pssDeclare, 0 ) ;
	PrintExpand( itec, "\n") ;
	*ppun = punLast ;
	*ppunLast = pun ;
}

/*
 *	Purpose:
 *		Display record of a .bdb file as 20 characters for
 *		symbol (right padded with blanks, + used for truncation)
 *		2 space gap, and then the comment. 
 *
 *		When called with pun = NULL, it marks that a header is
 *		needed.
 *
 *	Parameter:
 *		itec:		Handle on tab expansion context
 *		pun:		Pointer to current record
 *
 *	Return Value:
 *		None
 */

void BDisplay( itec, pun )
int itec ;
UN * pun ;
{
	static BOOL fNeedHeader ;

	if ( pun == (UN **)NULL )
	{
		fNeedHeader = fTrue ;
		return ;
	}
	if ( fNeedHeader )
	{
		PrintExpand( itec, "\n\n[" ) ;
		PrintPssExpand( itec, pun->pssSubsystem, 0 ) ;
		switch( pun->utType )
		{
		case utTypedef :
			PrintExpand( itec, ",types]\n\n" ) ;
			break ;
		case utFunction :
			PrintExpand( itec, ",functions]\n\n" ) ;
			break ;
		case utData :
			PrintExpand( itec, ",variables]\n\n" ) ;
			break ;
		case utDefine :
			PrintExpand( itec, ",macros]\n\n" ) ;
			break ;
		}
		fNeedHeader = fFalse ;
	}
	PrintPssExpand( itec, pun->pssSymbol, 20 ) ;
	PrintExpand( itec, "  " ) ;
	PrintPssExpand( itec, pun->pssGeneral, 0 ) ;
	PrintExpand( itec, "\n") ;
}

/*
 *	Purpose:
 *		Produce list of subsystem names from typed one by searching
 *		database for wild card matches.  If no wild card, we just
 *		check for its existence.  If no, list is empty; if yes, we
 *		produce list of one
 *
 *	Parameters:
 *		sz:	string
 *		ft:	type of the database file
 *	
 *	Return Value:
 *		Pointer to sorted list of matches, possibly empty
 */
SL * PslExpandWild( sz, ft )
char * sz ;
FT ft;
{
	SL * psl = (SL *)NULL ;
	UN * pun ;
	BOOL fWild = fFalse ;
	CM cm ;
	char * pb = sz ;

	/*
	 *	Remove wildcard from string and take note of it
	 */
	while( *pb )
	{
		if ( *pb == '*' )
		{
			*pb = '\0' ;
			fWild = fTrue ;
			break ;
		}
		pb ++ ;
	}

	/*
	 *	Run through all the strings in database and find matches
	 */
	pun = PunBlank() ;
	pun->ftDatabase = ft;
	while( FReadDbPro( pun ) )
	{
		if ( !FReadDbEpi( (UN *)NULL, ft ) )
			break ;
		if ( pun->fPublic )
		{
			ToLowerPss( pun->pssSubsystem ) ;
			cm = CmCmpSzPss( sz, pun->pssSubsystem ) ;
			if ( cm == cmEq || (fWild && cm == cmPre) )
				SortedInsertPsl( pun->pssSubsystem, &psl );
		}
	}
	FreePun( pun ) ;
	CloseDb( fmRead ) ;
	return( psl ) ;
}

