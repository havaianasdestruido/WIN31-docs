/*
 *	index.h
 *
 *	database routines
 */

_subsystem( index )

/*
 *	Type symbol being stored
 */

_public typedef int	CMP ;

_public
#define cmpEq 		0 
_public
#define cmpGt 		1
_public
#define cmpLt 		-1

_hidden
#define cbOffset		12
_hidden
#define cbLineNumber	12
_public
#define cbFixedOverhead	(cbOffset+cbLineNumber+1)

/*
 * 	Functions
 */
void InitSklst() ;
BOOL FInsertSklst( long ) ;
BOOL FRemoveSklst( long * ) ;
BOOL FSearch( char *, BOOL, FILE *, long, int ) ;
		
