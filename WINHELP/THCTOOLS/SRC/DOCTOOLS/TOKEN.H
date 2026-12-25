/*
 *	token.h
 *
 *	Token interface
 */

_subsystem( token )

/*
 *	Each token returned by TknGet has a type associated.  TKN is this
 *	type.  Compound tokens have special types, tokens consisting of one
 *	non-letter or digit use their ASCII code for the token type.
 */

_public typedef	int	TKN ;

_public
#define		tknBeginHide		'C'
_public
#define		tknCBegin		'D'
_public
#define		tknCEnd			'E'
_public
#define		tknCProc		'F'
_public
#define		tknClass		'G'
_public
#define		tknComment		'H'
_public
#define		tknDb			'I'
_public
#define		tknDd			'J'
_public
#define		tknDefine		'K'
_public
#define		tknDf			'L'
_public
#define		tknDirective		'M'
_public
#define		tknDq			'N'
_public
#define		tknDt			'O'
_public
#define		tknDw			'P'
_public
#define		tknEndHide		'Q'
_public
#define		tknEnds			'R'
_public
#define		tknEqu			'S'
_public
#define		tknExtern		'T'
_public
#define		tknHidden		'U'
_public
#define		tknId			'V'
_public
#define		tknLabel		'W'
_public
#define		tknNumber		'X'
_public
#define		tknPrivate		'Y'
_public
#define		tknPublic		'Z'
_public
#define		tknSection		'a'
_public
#define		tknStruc		'b'
_public
#define		tknStruct		'c'
_public
#define		tknSubsystem		'd'
_public
#define		tknString		'e'
_public
#define		tknTypedef		'f'
_public
#define		tknUnion		'g'

/*
 *	Language type.  Used to tell token fetcher which type of tokens
 *	to recognize
 *
 */

_public typedef	int	LT ;

_public
#define		ltC		0
_public
#define		ltCPlus		1
_public
#define		ltAsm		2
_public
#define		ltTxt		3

/*
 *	Interface routines
 */

/* In token.c */
TKN TknGet( SS **, LT ) ;
void MarkTkn( BOOL ) ;
SS * PssEndTkn( BOOL ) ;
/* In file.c */
void InitFile() ;
BOOL FOpenFile( char * ) ;
void CloseFile() ;
int ChGet() ;
void UngetCh() ;
void UngetToMark( int ) ;
BOOL FReadln() ;
BOOL FBOL() ;
void Mark( int ) ;
SS * PssEndMark( int ) ; 
