/*
 *	standard.h
 *
 *	Standard declarations
 */

/*
 *  Document tools macros
 */

#define	_subsystem( ssname )
#define	_public
#define _private
#define _hidden

_subsystem( standard )

/*
 *  Boolean values
 */

_public typedef	unsigned short BOOL ;

_public
#define	fTrue		1
_public
#define fFalse		0

/*
 *  Error codes
 */

_public typedef int ERR ;

_public
#define errDbExt		1
_public
#define errFileOpen		2
_public
#define errFt			3
_public
#define errTxtFile		4
_public
#define errSyntax		5
_public
#define errEOF			6
_public
#define errTooVis		7
_public
#define errSubsystem		8
_public
#define errString		9
_public
#define errDbRec		10
_public
#define errAUsage		11
_public
#define errDUsage		12
_public
#define errPUsage		13
_public
#define	errQUsage		14
_public
#define	errDelete		15
_public
#define errMove			16
_public
#define errNoMem		17
_public
#define errNoDb			18
_public
#define errSwitch		19
_public
#define errNoBdb		20
_public
#define errIUsage		21
_public
#define errIndexCreate		22

/*
 *  Unsigned character value
 */

_public typedef unsigned char BYTE ;


/*
 *  Error message routine
 */

void InitError( char * ) ;
void SetFile( char * ) ;
void ChgLineCount( int ) ;
void Error( ERR, char * ) ;
