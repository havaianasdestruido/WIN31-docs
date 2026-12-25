/*
 *	db.h
 *
 *	database routines
 */

_subsystem( db )

/*
 *	Type symbol being stored
 */

_public typedef int	UT ;

_public
#define utMin		0
_public
#define	utTypedef	0
_public
#define utFunction	1
_public
#define utData		2
_public
#define utDefine	3
_public
#define utSummary	4
_public
#define utMax		5

/*
 *	Modes of opening a file
 */
_public typedef	int	FM ;

_public
#define	fmRead		0
_public
#define	fmWrite		1
_public
#define	fmAppend	2

/*
 *	Indicates which program is calling routine
 */

_public typedef int	PT ;

_public
#define	ptAppend	0
_public
#define ptDelete	1
_public
#define ptQuery		2
_public
#define ptApi		3
_public
#define ptIndex		4

/*
 *	Stores information necessary to write database record
 *	    pssSubsystem:	name of current subsystem
 *	    pssSection:		pathname from subsystem root
 *	    pssSymbol:          name of symbol
 *	    pssGeneral:         general comment
 *	    pssImplement:       implementation comment
 *	    pssDeclare:         declaration in source
 *	    utType:             type of symbol being stored
 *	    fPublic:	        whether this symbol was declared _public
 *	    fHidden:            whether this symbol was declared _hidden
 *          ftDatabase:		type of database (ftDb or ftBdb)
 *
 *	Note if ftDatabase = ftBdb, then only pssSubsystem, pssSection,
 *	pssSymbol, pssGeneral, and pssType are used.  Furthermore pssGeneral
 *	will contain the first 50 characters of comment or first line after
 *	"Purpose".  Another important difference is that PssSymbol is NOT
 *	converted to lower case.
 */
_public typedef struct _un
{
	SS * pssSymbol ;
	SS * pssSubsystem ;
	SS * pssSection ;
	SS * pssGeneral ;
	SS * pssImplement ;
	SS * pssDeclare ;
	SS * pssFileName ;
	UT   utType ;
	BOOL fPublic ;
	BOOL fHidden ;
	FT ftDatabase ;
} UN ;

/*
 *	Interface routines
 */

void InitDb( void ) ;
BOOL FOpenDb( char *, FM ) ;
void CloseDb( FM ) ;
void WriteDb( UN * ) ;
BOOL FReadDbPro( UN * ) ;
BOOL FReadDbEpi( UN *, FT ) ;
UN * PunBlank( void ) ;
void FreePun( UN * ) ;
char * SzDbFile( char ***, int *, PT ) ;
long LibTellDb( void ) ;
void SeekDb( long ) ;
