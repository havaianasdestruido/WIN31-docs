/*
 *	db.c
 *
 *	Contains database access routines
 */
#include <stdio.h>
#include <ctype.h>
#include <assert.h>
#include <os2.h>
#include "standard.h"
#include "buffer.h"
#include "db.h"
#include "scan.h"

_subsystem( db )

/*
 *	These are the two database file streams available
 *	0 = read, 1 = write.  Append mode and write mode
 *	both map onto stream 1.
 */

#define	ifhRead		0
#define ifhWrite	1

static FILE * rgfhDb[2] ;

/*
 *	This array maps file modes to ASCIIZ strings for calling fopen
 */

static char * mpfmsz[3] = { "r", "w", "a" } ;

/*
 *	This array maps the three file modes to the two streams
 */

static int mpfmifh[3] = { 0, 1, 1 } ;

/*
 *	Purpose:
 *		Initialize database subsystem.
 *
 *	Parameters:
 *		None.
 *
 *	Return Value:
 *		None.
 */
void InitDb()
{
	rgfhDb[ifhRead] = rgfhDb[ifhWrite] = (FILE *)NULL ;
}

/*
 *	Purpose:
 *		Open a database file for writing.
 *
 *	Parameters:
 *	        szName:		File name
 *	        ifhStream:	which stream to open (ifhRead or ifhWrite)
 *
 *	Return Value:
 *		Boolean indicating it could be opened.
 */

_public BOOL FOpenDb( szName, fm )
char * szName ;
FM fm ;
{
	BOOL fSuccess = fFalse ;
	int ifh = mpfmifh[ fm ] ;

	assert( rgfhDb[ifh] == (FILE *)NULL ) ;
	if ( (rgfhDb[ifh] = fopen( szName, mpfmsz[fm] )) == (FILE *)NULL )
		Error( errFileOpen, szName ) ;
	else
	{
		fSuccess = fTrue ;
		if ( fm == fmRead )
			SetFile( szName ) ;
	}
	return( fSuccess ) ;
}

/*
 *	Purpose:
 *		Close database file
 *	
 *	Parameters:
 *	        None
 *	
 *	Return Value:
 *		None
 */

void CloseDb( fm )
FM fm ;
{
	int ifh = mpfmifh[ fm ] ;

	assert( rgfhDb[ifh] != (FILE *)NULL ) ;
	fclose( rgfhDb[ifh] ) ;
	SetFile( (char *)NULL ) ;
	rgfhDb[ifh] = (FILE *)NULL ;
}

/*
 *	Purpose:
 *		Write one database record
 *	
 *	Parameters:
 *	        pun:	pointer to database record that should be written
 *	
 *	Return Value:
 *		None
 */

void WriteDb( pun )
UN * pun ;
{
	FILE * fhDb = rgfhDb[ifhWrite] ;

	/* 
	 *	Since the help compiler will have problems if things don't
	 *	have module names, this code prevents them from being put
	 *	into the database.
	 */
	if( FEmptyPss( pun->pssSubsystem ) )
		return ;

	assert( fhDb != (FILE *)NULL ) ;
	if ( !pun->fHidden && (pun->ftDatabase == ftDb
	|| (pun->fPublic && pun->utType != utSummary) ))
	{
		if ( pun->ftDatabase != ftBdb )
		{
			//ToLowerPss( pun->pssSymbol ) ;
			ToLowerPss( pun->pssFileName ) ;
		}
		//ToLowerPss( pun->pssSubsystem ) ;
		ToLowerPss( pun->pssSection ) ;
		PrintPss( fhDb, pun->pssSymbol ) ;
		putc( '%', fhDb ) ;
		PrintPss( fhDb, pun->pssSubsystem ) ;
		if ( !FEmptyPss( pun->pssSection ) )
		{
			putc( '/', fhDb ) ;
			PrintPss( fhDb, pun->pssSection ) ;
		}
		putc( '%', fhDb ) ;
		putc( pun->utType + '0', fhDb ) ;
		putc( '%', fhDb ) ;
		if ( pun->ftDatabase != ftBdb )
		{
			if ( pun->fPublic )
				putc( '1', fhDb ) ;
			else
				putc( '0', fhDb ) ;
			putc( '%', fhDb ) ;
			PrintPss( fhDb, pun->pssGeneral ) ;
			putc( '%', fhDb ) ;
			PrintPss( fhDb, pun->pssImplement ) ;
			putc( '%', fhDb ) ;
			PrintPss( fhDb, pun->pssDeclare ) ;
			putc( '%', fhDb ) ;
			PrintPss( fhDb, pun->pssFileName ) ;
		}
		else
			PrintComment( fhDb, pun->pssGeneral ) ;
		putc( '%', fhDb ) ;
		putc( '\n', fhDb ) ;
	}
}

/*
 *	Purpose:
 *		Read first half of next database record, print error message
 *		if we only can read part of a record or there is some syntax
 *		error in record.
 *	
 *	Parameters:
 *	        pun:	symbol, subsystem, type, and visibility fields
 *			are read into this record.  the symbol and
 *			subsystem must be non-NULL pointers with
 *			non-NULL buffers as well
 *	
 *	Return Value:
 *		whether a record is read successfully.
 */

_public BOOL FReadDbPro( pun )
UN * pun ;
{
	FILE * fhDb = rgfhDb[ifhRead] ;
	int ch ;

	if ( (ch = getc( fhDb )) == EOF )
		return( fFalse ) ;
	ungetc( ch, fhDb ) ;
	if ( !FGetField( fhDb, pun->pssSymbol )
	|| !FGetField( fhDb, pun->pssSubsystem ) )
		goto SyntaxError ;
	pun->utType = getc( fhDb ) - '0' ;
	if ( pun->utType < utMin || pun->utType >= utMax
	|| getc( fhDb ) != '%' )
		goto SyntaxError ;
	pun->fHidden = fFalse ;
	if ( pun->ftDatabase == ftDb )
	{
		pun->fPublic = (getc( fhDb ) == '1') ;
		if ( getc( fhDb ) != '%' )
			goto SyntaxError ;
	}
	else
		pun->fPublic = fTrue ;
	return( fTrue ) ;
SyntaxError:
	Error( errDbRec, (char *)NULL ) ;
	return( fFalse ) ;
}

/*
 *	Purpose:
 *		Read second half of database record, print error message
 *		if we only can read part of a record or there is some syntax
 *		error in record.  Depending the argument we can either discard
 *		or save the record portion that we read.
 *	
 *	Parameters:
 *	        pun:	if NULL, simply read and discard the fields
 *			else set the declaration and comment fields for this
 *			record.  The fields should be non-NULL pointers with
 *			non-NULL buffers as well
 *		ft:	used to pass whether ".db" or ".bdb" record in case
 *			when first argument is a NULL
 *	
 *	Return Value:
 *		whether a record is read successfully.
 */

_public BOOL FReadDbEpi( pun, ft )
UN * pun ;
FT ft ;
{
	FILE * fhDb = rgfhDb[ifhRead] ;
	int cPercent ;
	int ch ;

	if ( pun == (UN *)NULL )
	{
		cPercent = (ft == ftDb) ? 4 : 1 ;
		for ( ; cPercent > 0 ; cPercent -- )
		{
			ch = getc( fhDb ) ;
			while( ch != EOF )
			{
				if ( ch == '%' )
					break ;
				else if ( ch == '\\' )
				{
					ch = getc( fhDb ) ;
					if ( ch != '%' )
						continue ;
				}
				if ( ch == '\n' )
					ChgLineCount( 1 ) ;
				ch = getc( fhDb ) ;
			}
			if ( ch == EOF )
				goto Incomplete ;
		}
	}
	else if ( pun->ftDatabase == ftDb )
	{
		if ( !FGetField( fhDb, pun->pssGeneral ) 
		|| !FGetField( fhDb, pun->pssImplement )
		|| !FGetField( fhDb, pun->pssDeclare )
		|| !FGetField( fhDb, pun->pssFileName ) )
			goto Incomplete ;
	}
	else if ( !FGetField( fhDb, pun->pssGeneral ) )
		goto Incomplete ;
	if ( getc( fhDb ) != '\n' )
		goto Incomplete ;
	ChgLineCount( 1 ) ;
	return( fTrue ) ;
Incomplete:
	Error( errDbRec, (char *)NULL ) ;
	return( fFalse ) ;
}

/*
 -	LibTellDb
 *
 * 	Purpose:
 *		Return current offset into file.
 *	Return Value:
 *		offset
 *
 */

long LibTellDb()
{
	FILE * fhDb = rgfhDb[ifhRead] ;

	return( ftell( rgfhDb[ifhRead] ) ) ;
}

/*
 -	SeekDb
 *
 * 	Purpose:
 *		Perform a seek on the database file
 *	Parameter:
 *		Seek position
 *
 */

void SeekDb( lib )
long lib ;
{
	FILE * fhDb = rgfhDb[ifhRead] ;

	fseek( fhDb, lib, SEEK_SET ) ;
}

/*
 -	LCountLinesDb
 *	
 *		Purpose:
 *			Counts the number of line in a database entry, for use
 *			in the index.
 *	
 *		Arguments:
 *			libFrom			in		seek offset of beginning of entry
 *			libTo			in		seek offset of end
 *	
 *		Returns:
 *			number of lines in the entry
 */
long LCountLinesDb( libFrom, libTo )
long libFrom ;
long libTo ;
{
	FILE * fhDb = rgfhDb[ifhRead] ;
	long lLines = 0L ;
	int cChars = (int)(libTo - libFrom) ;

	assert( cChars > 0 );
	fseek( fhDb, libFrom, SEEK_SET ) ;
	while ( cChars-- > 0 )
		if ( fgetc( fhDb ) == '\n' )
		{
			++lLines ;
			--cChars ;		/* hack for text mode */
		}

	libFrom = ftell( fhDb ) ;
	assert( libFrom == libTo ) ;
	return lLines ;
}


/*
 *	Purpose:
 *		Make record with non-NULL fields to pass to read in routine
 *
 *	Parameters:
 *		None
 *
 *	Return Value:
 *		Pointer to the record that was constructed
 */

UN * PunBlank()
{
	UN * pun ;

	pun = (UN *)malloc( sizeof( UN ) ) ;
	if ( pun == (UN *)NULL )
	{
		Error( errNoMem, (char *)NULL ) ;
		DosExit( EXIT_PROCESS, 1 ) ;
	}
	pun->pssSymbol = PssBlank( 128 ) ;
	pun->pssSubsystem = PssBlank( 50 ) ;
	pun->pssSection = PssBlank( 25 ) ;
	pun->pssGeneral = PssBlank( 512 ) ;
	pun->pssImplement = PssBlank( 256 ) ;
	pun->pssDeclare = PssBlank( 256 ) ;
	pun->pssFileName = PssBlank( 64 ) ;
	return( pun ) ;
}

/*
 *	Purpose:
 *		Get the name of the database file.  It will either be the
 *		second argument of the program or we use the value of
 *		the environment variable DOCDB.  
 *
 *	Parameter:
 *		pargv:	pointer to argv vector from main
 *		pargc:	pointer to argc from main
 *
 *	Return Value:
 *		Pointer to filename or NULL.
 */

char * SzDbFile( pargv, pargc, pt )
char *** pargv;
int * pargc;
PT pt ;
{
	char * sz ;
	FT ft ;

	/* If only one argument, print error message and return */
	if ( (*pargc) == 1 && pt != ptQuery && pt != ptIndex )
	{
		switch( pt )
		{
		case ptAppend :
			Error( errAUsage, (char *)NULL ) ;
			break ;
		case ptDelete :
			Error( errDUsage, (char *)NULL ) ;
			break ;
		case ptApi :
			Error( errPUsage, (char *)NULL ) ;
			break ;
		}
		return( (char *)NULL ) ;
	}
	(*pargv) ++ ;
	(*pargc) -- ;

	/* If the argument has the correct extension, we take this one */
	if ( *pargc > 0 )
	{
		ft = FtFromFile( (*pargv)[0] ) ;
		if ( ft == ftDb || ft == ftBdb )
		{
			(*pargc) -- ;
			return( ((*pargv) ++)[0] ) ;
		}
	}

	/* Otherwise look in the environment */
	if ( (sz = SzScanEnv( "DOCDB" )) == (char *)NULL )
	{
		if ( *pargc == 0 )
			Error( errQUsage, (char *)NULL ) ;
		else
			Error( errNoDb, (char *)NULL ) ;
		return( (char *)NULL ) ;
	}

	/* Check to see if extension is correct */
	ft = FtFromFile( sz ) ;
	if ( ft != ftDb && ft != ftBdb )
	{
		Error( errNoDb, (char *)NULL ) ;
		free( sz ) ;
		sz = (char *)NULL ;
	}
	return( sz ) ;
}

/*
 *	Purpose:
 *		Free up record allocated with PunBlank.  Frees the
 *		fields as well.
 *
 *	Parameters:
 *		pun:	pointer to record to deallocate
 *
 *	Return Value:
 *		None
 */

void FreePun( pun )
UN * pun ;
{
	if( pun != (UN *)NULL )
	{
		FreePss( pun->pssSymbol ) ;
		FreePss( pun->pssSubsystem ) ;
		FreePss( pun->pssSection ) ;
		FreePss( pun->pssGeneral );
		FreePss( pun->pssImplement ) ;
		FreePss( pun->pssDeclare ) ;
		FreePss( pun->pssFileName ) ;
	}
}
