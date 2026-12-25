/*
 *	error.c
 *
 *	Error message module
 */

#include <stdio.h>
#include <assert.h>
#include "standard.h"
#include "buffer.h"

/*
 *	Name program was invoked with
 */

static char * szProgram ;
static char * szFile ;
static int wLine ;

/*
 *	Purpose:
 *		Store name of program away for printing error messages.
 *
 *	Parameter:
 *		sz:	name program was invoked with
 *
 *	Return Value:
 *		None
 */

void InitError( sz )
char * sz ;
{
	szProgram = SzCopy( sz ) ;
	szFile = (char *)NULL ;
}

/*
 *	Purpose:
 *		Store name of file that is currently being scanned.
 *		If called with NULL, it indicates no file currently being
 *		scanned.  Set line number count to 1
 *
 *	Parameter:
 *		sz:	name of current file.
 *
 *	Return Value:
 *		None
 */

void SetFile( sz )
char * sz ;
{
	if ( szFile != (char *)NULL )
		free( szFile ) ;
	if ( sz != (char *)NULL )
		szFile = SzCopy( sz ) ;
	else
		szFile = (char *)NULL ;
	wLine = 1 ;
}


/*
 *	Purpose:
 *		Increment/decrement line count by the amount indicated
 *
 *	Parameter:
 *		Value to add to line count.
 *
 *	Return Value:
 *		None
 */

void ChgLineCount( wIncr )
int wIncr ;
{
	assert( szFile != (char *)NULL ) ;
	wLine += wIncr ;
}

/*
 *	Purpose:
 *		Print an error message
 *
 *	Parameter:
 *		err:	error code (defined in standard.h)
 *		sz:	accessory string, sometimes NULL
 *
 *	Return Value:
 *		None
 */

void Error( err, sz )
ERR err ;
char * sz ;
{
	if ( err == errAUsage || err == errDUsage )
	{
		fprintf(stderr,"Usage: %s [dbfile] file1 file2 ...\n",
								szProgram) ;
		return ;
	}
	if ( err == errPUsage )
	{
		fprintf(stderr,"Usage: %s [dbfile] api\n", szProgram) ;
		return ;
	}
	if ( err == errQUsage )
	{
		fprintf(stderr,"Usage: %s [dbfile] [/mftv] file1 file2 ...\n",
		szProgram) ;
		return ;
	}
	if ( err == errIUsage )
	{
		fprintf(stderr,"Usage: %s [dbfile]\n", szProgram) ;
		return ;
	}
	fprintf( stderr, "%s: ", szProgram ) ;
	if ( err == errNoBdb )
	{
		fprintf(stderr,"can only be used with a '.db' file.\n");
		return ;
	}
	if ( szFile != (char *)NULL )
		fprintf( stderr, "file '%s', line %d, ", szFile, wLine ) ;
	switch( err )
	{
		case errDbExt:
			fprintf( stderr, "database file type incorrect\n" ) ; 
			break ;
		case errFileOpen:
			fprintf( stderr, "can't open '%s'\n", sz ) ;
			break ;
		case errIndexCreate:
			fprintf( stderr, "can't create index file " ) ;
			fprintf( stderr, "'%s'\n", sz ) ;
			break ;
		case errFt :
			fprintf( stderr, "'%s' invalid file extension\n",sz) ;
			break ;
		case errTxtFile :
			fprintf(stderr,"text file must specify subsystem\n");
			break ;
		case errEOF:
			fprintf(stderr,"EOF reached unexpectedly\n");
			break ;
		case errTooVis:
			fprintf(stderr,"incorrect placement of visibility ") ;
			fprintf(stderr,"specifier\n") ;
			break ;
		case errSyntax:
			fprintf(stderr,"syntax error\n") ;
			break ;
		case errSubsystem:
			fprintf(stderr,"subsystem declaration incorrent\n") ;
			break ;
		case errString:
			fprintf(stderr,"string not terminated\n");
			break ;
		case errDbRec:
			fprintf(stderr,"database file has incomplete " ) ;
			fprintf( stderr, "record\n");
			break ;
		case errDelete:
			fprintf(stderr, "couldn't remove original database ");
			fprintf(stderr,"file '%s', new one in 'xxxxx.db'\n",sz);
			break ;
		case errMove:
			fprintf(stderr, "couldn't rename new database ");
			fprintf(stderr, "file, new one in 'xxxxx.db'\n",sz);
			break ;
		case errNoMem:
			fprintf(stderr,"program fails due to lack of memory\n");
			break ;
		case errNoDb:
			fprintf(stderr,"no valid database file specified\n");
			break ;
		case errSwitch:
			fprintf(stderr,"unrecognized switch '%s'\n", sz ) ;
			break ;
		default:
			assert( fFalse )  ;
	}
}
