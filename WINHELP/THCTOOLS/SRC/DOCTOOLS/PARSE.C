/*
 *	parse.c
 */

#include <stdio.h>
#include <ctype.h>
#include <assert.h>
#include "standard.h"
#include "buffer.h"
#include "token.h"
#include "db.h"
#include "parse.h"

BOOL FParseCUnit( UN *, LT ) ;
BOOL FParseAsmUnit( UN * ) ;
BOOL FParseTxt( UN * ) ;
BOOL FParseAsmProc( UN * ) ;
BOOL FReadAsmStruct( UN * ) ;
TKN  TknUnNest( TKN, TKN, LT ) ;
void ReadSubsystem( LT, SS ** ) ;
void HandleVisible( TKN, UN *, BOOL  ) ;
void InitParse() ;
BOOL FEmpty() ;
void Push( SS **, UT ) ;
void Pop( SS **, UT * ) ;

_subsystem( parse )

/*
 *	Purpose:
 *		 build information records from a file and write to database
 *
 *	Parameters:
 *	        sz:		name of source file
 *		ftDatabase:	file type (ftDb or ftBdb)
 *
 *	Return Value:
 *		None
 */

_public void Parse( sz, ftDatabase )
char * sz ;
FT ftDatabase ;
{
	UN un ;
	FT ft ;

	/*
	 *	Try to open the file for reading
	 */
	ft = FtFromFile( sz ) ;
	if ( ft != ftC && ft != ftCPlus && ft != ftAsm && ft != ftTxt )
	{
		Error( errFt, sz ) ;
		return ;
	}
	if ( !FOpenFile( sz ) )
		return ;
	
	/*
	 *	Initialize database record
	 */
	un.ftDatabase = ftDatabase ;
	un.pssSymbol = (SS *)NULL ;
	un.pssSubsystem = (SS *)NULL ;
	un.pssSection = (SS *)NULL ;
	un.pssGeneral = (SS *)NULL ;
	un.pssImplement = (SS *)NULL ;
	un.pssDeclare = (SS *)NULL ;
	un.pssFileName = PssFromSz( sz ) ;

	/*
	 *	Loop reading records
	 */
	InitParse() ;
	switch( ft )
	{
	case ftC :
		while( FParseCUnit( &un, ltC ) )
			WriteDb( &un ) ;
		break ;
	case ftCPlus :
		while( FParseCUnit( &un, ltCPlus ) )
			WriteDb( &un ) ;
		break ;
	case ftAsm :
		while( FParseAsmUnit( &un ) )
			WriteDb( &un ) ;
		break ;
	case ftTxt :
		if ( FParseTxt( &un ) )
			WriteDb( &un ) ;
		break ;
	}
	CloseFile() ;

	/*
	 *	Free up the fields
	 */
	FreePun( &un ) ;
}

/*
 *	Purpose:
 *		Read one unit of a C program and fill in data
 * 	        structure with information about symbol
 *
 *	Parameters:
 *		pun:	pointer to data structure to be filled in
 *		lt	language type = either ltC or ltCPlus
 *
 *	Return Value:
 *		fTrue if unit read, fFalse if reached EOF
 */

BOOL FParseCUnit( pun, lt )
UN * pun ;
LT lt ;
{
	SS * pss ;
	SS * pssId ;
	SS * pssInside ;
	TKN tkn ;
	BOOL fVisSeen ;
	BOOL fExtern ;	
	UT ut ;
	char * rgb ;
	int cNest ;

	/*
	 *	If we have already found a token, pop off the stack
	 *	and return it.  We assume the caller hasn't munged
	 *	pun->pssDeclare or the flags, so all we have to fill
	 *	in is the symbol name and the type.
	 *	
	 */
	if ( !FEmpty() )
	{
		Pop( &pun->pssSymbol, &pun->utType ) ;
		return( fTrue ) ;
	}

	/*
	 *	Initialize
	 */
	pss = (SS *)NULL ;
	pssId = (SS *)NULL ;
	fVisSeen = fFalse ;
	fExtern = fFalse ;
	ut = utData ;
	pun->fPublic = fFalse ;
	pun->fHidden = fFalse ;
	MarkTkn( fTrue ) ;

	/*
	 *	Now process tokens one by one until you get a full record
	 */
	while( fTrue )
	{
		switch( tkn = TknGet( &pss, lt ) )
		{
		case tknId :
			/*
			 *	Save id in case we see , # or = just after
			 *	it.  This may be a variable, typedef name,
			 *	or function id.
			 */
			CopyPss( &pssId, pss ) ;
			continue ;
			break ;
		case '[' :
			/*
			 *	If id before left bracket and no extern keyword
			 *	we have a declaration of a variable.  Save it
			 *	and to matching bracket or EOF
			 */
			if ( !fExtern && pssId != (SS *)NULL )
				Push( &pssId, utData ) ;
			tkn = TknUnNest( '[', ']', lt ) ;
			break ;
		case ',' :
			/*
			 *	If id before comma and no extern keyword
			 *	we have a declaration of a variable or typedef
			 *	name.  Save it
			 */
			if ( !fExtern && pssId != (SS *)NULL )
				Push( &pssId, ut ) ;
			break ;
		case '=' :
			/*
			 *	If id before = then we have a variable
			 *	declaration.  Discard everything after = until
			 *	semicolon or comma
			 */

			cNest = 0 ;
			if ( pssId != (SS *)NULL )
				Push( &pssId, utData ) ;
			while( fTrue )
			{
				tkn = TknGet( &pss, lt ) ;
NoReFetch:
				if ( tkn == EOF )
				{
					Error( errEOF, (char *)NULL ) ;
					break ;
				}
				else if ( tkn == '{' )
				{
					tkn = TknUnNest( '{', '}', lt ) ;
					goto NoReFetch ;
				}
				else if ( tkn == '(' )
					cNest ++ ;
				else if ( tkn == ')' )
					cNest -- ;
				else if ( cNest == 0
				&& (tkn == ',' || tkn == ';' ))
					break ;
			}
			if ( tkn == ';' )
			{
				CopyPss( &pssId, (SS *)NULL ) ;
				goto HitSemi ;
			}
			break ;
		case ';' :
HitSemi :
			/*
			 * 	This must be the end of a global declaration
			 */
			if ( !fExtern && pssId != (SS *)NULL )
				Push( &pssId, ut ) ;
			CopyPss( &pss, (SS *)NULL ) ;
			CopyPss( &pssId, (SS *)NULL ) ;
			if ( !FEmpty() )
			{
				FreePss( pun->pssDeclare ) ;
				pun->pssDeclare = PssEndTkn( fTrue ) ;
				Pop( &pun->pssSymbol, &pun->utType ) ;
				return( fTrue ) ;
			}
			fExtern = fFalse ;
			MarkTkn( fTrue ) ;
			break ;
		case '(' :
			/*
			 *	WARNING: our handling of parentheses will
			 *	fail in obscure cases like when you say
			 *	"int (x)".  This appears to be legal in
			 *	ANSI C but I think its use is relegated to
			 *	Most Obfuscated C Program contests.
			 */

			pssInside = (SS *)NULL ;
			cNest = 1 ;
			/*
			 *	Read until matching ')'.  Save id inside
			 *	in case this is a pointer to a function of
			 *	an array of pointers or the like
			 */
			while( fTrue )
			{
				tkn  = TknGet( &pss, lt ) ;
				if ( tkn == tknId )
					CopyPss( &pssInside, pss ) ;
				else if ( tkn == '(' )
					cNest ++ ;
				else if ( tkn == ')' && --cNest == 0 )
					break ;
				else if ( tkn == EOF )
					break ;
			}
			if ( tkn == EOF )
			{
				Error( errEOF, (char *)NULL ) ;
				FreePss( pssInside ) ;
				CopyPss( &pssId, (SS *)NULL ) ;
				continue ;
			}
			tkn = TknGet( &pss, lt ) ;
			/*
			 *	It's a function declaration, read and
			 *	discard until comma, semi or EOF
			 */
			if ( tkn == ',' )
			{
				FreePss( pssInside ) ;
				CopyPss( &pssId, (SS *)NULL ) ;
				continue ;
			}
			else if ( tkn == ';' )
			{
				FreePss( pssInside ) ;
				if ( fVisSeen )
				{
					pun->utType = utFunction ;
					CopyPss( &pun->pssSymbol, pssId ) ;
					FreePss( pun->pssDeclare ) ;
					FreePss( pssId ) ;
					FreePss( pss ) ;
					pun->pssDeclare = PssEndTkn( fTrue ) ;
					pss = pun->pssDeclare ;
					rgb = pss->pbf->rgb ;
					while( isspace( rgb[pss->ibMac-1] ) )
						pss->ibMac -- ;
					return( fTrue ) ;
				}
				CopyPss( &pssId, (SS *)NULL ) ;
				goto HitSemi ;
			}
			/*
			 *	It's a function definition, read over
			 *	and return it.
			 */
			if ( tkn == tknId || tkn == tknComment )
			{
				while ( fTrue )
				{
					tkn = TknGet( &pss, lt );
					if ( tkn == '{' || tkn == EOF )
						break ;
				}
			}
			if ( tkn == '{' )
			{
				pun->utType = utFunction ;
				CopyPss( &pun->pssSymbol, pssId ) ;
				FreePss( pun->pssDeclare ) ;
				FreePss( pssInside ) ;
				FreePss( pssId ) ;
				FreePss( pss ) ;
				pun->pssDeclare = PssEndTkn( fTrue ) ;
				pss = pun->pssDeclare ;
				rgb = pss->pbf->rgb ;
				while( isspace( rgb[pss->ibMac-1] ) 
				|| rgb[pss->ibMac-1] == '{' )
					pss->ibMac -- ;
				tkn = TknUnNest( '{', '}', lt ) ;
				return( tkn == '}' ) ;
			}
			/*
			 *	It's one of the more difficult cases
			 *	may be pointer to function, or array
			 *	of pointers
			 */
			if ( tkn == '(' )
			{
				tkn = TknUnNest( '(', ')', lt ) ;
				if ( !fExtern )
					Push( &pssInside, utData ) ;
			}
			else if ( tkn == '[' )
			{
				tkn = TknUnNest( '[', ']', lt ) ;
				if ( !fExtern )
					Push( &pssInside, utData ) ;
			}
			else if ( tkn == EOF )
				Error( errEOF, (char *)NULL ) ;
			FreePss( pssInside ) ;
			break ;
		case tknDefine :
			/*
			 *	Get symbol just after define,
			 *	extract whole declaration line
			 *	return completed record
			 */
			pun->utType = utDefine ;
			tkn = TknGet( &pun->pssSymbol, lt ) ;
			if ( tkn != tknId && tkn != tknPrivate
			&& tkn != tknPublic && tkn != tknHidden
			&& tkn != tknSubsystem && tkn != tknSection
			&& tkn != tknBeginHide && tkn != tknEndHide)
				Error( errSyntax, (char *)NULL ) ;
			if ( FReadln() )
			{
				FreePss( pun->pssDeclare ) ;
				FreePss( pss ) ;
				FreePss( pssId ) ;
				pun->pssDeclare = PssEndTkn( fTrue ) ;
				return( fTrue ) ;
			}
			Error( errSyntax, (char *)NULL ) ;
			break ;
		case tknTypedef :
			ut = utTypedef ;
			break ;
		case tknExtern :
			fExtern = fTrue ;
			break ;
		case tknStruct :
		case tknUnion :
		case tknClass :
			/*
			 *	If our language is C++ and there is
			 *	a name after this guy, we save it like
			 *	it is a typedef
			 */
			tkn = TknGet( &pss, lt ) ;
			if ( fExtern )
			{
				/*
				 * Special case for Barry where you
				 * have to say "extern struct WIN ..;"
				 * because file compiled under C and
				 * C++
				 * We're just reading away the decl
				 */
				cNest = 0 ;
				while( fTrue )
				{
					if ( tkn == '(' )
						cNest ++ ;
					else if ( tkn == ')' )
						--cNest ;
					else if ( tkn == EOF )
					{	
						Error( errEOF, (char *)NULL ) ;
						break ;
					}
					else if ( tkn == ';' && cNest == 0 )
						break ;
					tkn  = TknGet( &pss, lt ) ;
				}
			}
			else
			{
				if ( tkn == tknId )
				{
					SS * pssExtra = (SS *)NULL ;

					tkn = TknGet( &pssExtra, lt ) ;
					if ( lt == ltCPlus && tkn != ';' ) 
						Push( &pss, utTypedef ) ;
					FreePss( pss ) ;
					pss = pssExtra ;
					if ( tkn == ';' )
						goto HitSemi ;
				}
				while( tkn != '{' && tkn != EOF )
					tkn = TknGet( &pss, lt ) ;
				if ( tkn != '{' )
					Error( errSyntax, (char *)NULL ) ;
				else
					tkn = TknUnNest( '{', '}', lt ) ;
			}
			break ;
		case tknDirective :
			/*
			 *	Token routines give us the whole line for all
			 *	directives except #define.  We just ignore it.
			 */
			MarkTkn( fTrue ) ;
			break ;
		case tknPublic :
		case tknPrivate :
		case tknHidden :
			HandleVisible( tkn, pun, fVisSeen ) ;
			fVisSeen = fTrue ;
			break ;
		case tknComment :
			SplitComment(pss, &pun->pssGeneral, &pun->pssImplement);
			if ( fVisSeen )
			{
				Error( errTooVis, (char *)NULL ) ;
				fVisSeen = fFalse ;
				pun->fPublic = fFalse ;
				pun->fHidden = fFalse ;
			}
			MarkTkn( fTrue ) ;
			break ;
		case tknSubsystem :
			ReadSubsystem( lt, &pun->pssSubsystem ) ;
			break ;
		case tknSection :
			ReadSubsystem( lt, &pun->pssSection ) ;
			break ;
		case tknBeginHide :
			do
			{
				tkn = TknGet( &pss, lt ) ;
			} while( tkn != tknEndHide && tkn != EOF ) ;
			if (tkn ==tknEndHide)
				goto HitSemi ;
			/* Fall through! */		
		case EOF :
			/*
			 *	Drop whatever we were scanning and return
			 */
			if ( fVisSeen || pssId != (SS *)NULL )
				Error( errEOF, (char *)NULL ) ;
			FreePss( pss ) ;
			FreePss( pssId ) ;
			return( fFalse ) ;
		}
		CopyPss( &pssId, (SS *)NULL ) ;
	}
}

/*
 *	Purpose:
 *		read one assembly language procedure from the file
 *		tries to match to the sequence 
 *			comment lines
 *			visibility
 *			cProc var ... cBegin ... cEnd		
 *		-or-	var label ...end_of_line
 *		-or-	var equ ...end_of_line
 *		-or-	var db/dw/dd/df/dq/dt initializer
 *			    db/dw/dd/df/dq/dt initializer
 *			    ...
 *	
 *	Parameters:
 *	        pun:	pointer to database record partially filled in by
 *			Parse(), this routine will fill in remaining 
 *			fields
 *	
 *	Return Value:
 *		fTrue if record successfully read, fFalse otherwise
 */

_public BOOL FParseAsmUnit( pun )
UN * pun ;
{
	SS * pss ;
	TKN tkn ;
	BOOL fVisSeen ;

	/*
	 *	Initialize 
	 */
	pss = (SS *)NULL ;
	pun->fPublic = fFalse ;
	pun->fHidden = fFalse ;
	pun->utType = utFunction ;
	fVisSeen = fFalse ;
	MarkTkn( fTrue ) ;

	/*
	 *	This loop reads one record
	 */
	tkn = TknGet( &pss, ltAsm) ;
	while( fTrue )
	{
		switch( tkn )
		{
		default :
			break ;
		case tknId :
			/*
			 *	Check for weird case where visibility
			 *	macro is being defined
			 */
			if ( CmCmpSzPss( "macro", pss ) == cmEq && fVisSeen )
			{
				tkn = TknGet( &pss, ltAsm ) ;
				fVisSeen = fFalse ;
				continue ;
			}
		case tknDb :
		case tknDd :
		case tknDf :
		case tknDq :
		case tknDt :
		case tknDw :
		case tknEqu :
		case tknEnds :
		case tknLabel :
		case tknStruc :
			/*
			 *	This is probably the start of a
			 *	data definition, label, equ, or struc
			 *	declaration
			 */
			CopyPss( &pun->pssSymbol, pss ) ;
			if ( FReadAsmStruct( pun ) )
			{
				FreePss( pss ) ;
				return( fTrue ) ;
			}
			break ;
		case tknComment :
			SplitComment(pss, &pun->pssGeneral, &pun->pssImplement);
			pun->fPublic = fFalse ;
			pun->fHidden = fFalse ;
			if ( fVisSeen )
			{
				Error( errTooVis, (char *)NULL ) ;
				fVisSeen = fFalse ;
			}
			break ;
		case tknCProc :
			FreePss( pss ) ;
			return( FParseAsmProc( pun ) ) ;
		case tknPublic :
		case tknPrivate :
		case tknHidden :
			HandleVisible( tkn, pun, fVisSeen ) ;
			fVisSeen = fTrue ;
			break ;
		case tknSubsystem :
			ReadSubsystem( ltAsm, &pun->pssSubsystem ) ;
			break ;
		case tknSection :
			ReadSubsystem( ltAsm, &pun->pssSection ) ;
			break ;
		case EOF :
			if ( fVisSeen )
				Error( errTooVis, (char *)NULL ) ;
			FreePss( pss ) ;
			return( fFalse ) ;
		}
		MarkTkn( fTrue ) ;
		tkn = TknGet( &pss, ltAsm ) ;
	}
}

/*
 *	Purpose:
 *		read one data structure, type def, define from asm file
 *		assuming the initial "id" has been read and copied into
 *		the "pun"
 *
 *	Parmeters:
 *		pun:  pointer to record
 *
 *	Return Value:
 *		fTrue: successfully read, fFalse: error spotted
 */

BOOL FReadAsmStruct( pun )
UN * pun ;
{
	int ch ;
	TKN tkn ;
	SS * pss ;

	pss = (SS *)NULL ;
	/*
	 *	First id has been saved, then we skip past white space
	 *	to find out what kind of thing it is
	 */
	ch = ChGet() ;
	while ( ch != '\n' && isspace( ch ) )
		ch = ChGet() ;
	UngetCh() ;
	if ( ch == '\n' )
		return( fFalse );
	/*
	 *	Read data structure based on
	 *	token type
	 */
	tkn = TknGet( &pss, ltAsm ) ;
	if ( !FReadln() )
	{
		FreePss( pss ) ;
		return( fFalse ) ;
	}
	switch( tkn )
	{
	default :
		FreePss( pss ) ;
		return( fFalse ) ;
	case tknDb :
	case tknDd :
	case tknDf :
	case tknDq :
	case tknDt :
	case tknDw :
	/*
	*	Read one named, and multiple
	*	anonymous declarations of this type
	*/
		pun->utType = utDefine ;
		Mark( 2 ) ;
		ch = ChGet() ;
		while ( isspace( ch ) && ch != '\n'  )
		{
			ch = ChGet() ;
			while( isspace( ch ) && ch != '\n' )
				ch = ChGet() ;
			if ( ch == '\n' )
				goto Declare ;
			UngetCh( ch ) ;
			tkn = TknGet( &pss, ltAsm ) ;
			if ( tkn == tknDb || tkn == tknDd || tkn == tknDf
			|| tkn == tknDq   || tkn == tknDt || tkn == tknDw )
			{
				if ( !FReadln() )
				{
					FreePss( pss ) ;
					Error( errEOF, (char *)NULL ) ;
					return( fFalse ) ;
				}
			}
			else
			{
				UngetToMark( 2 ) ;
				goto Declare ;
			}
			ch = ChGet() ;
		}
		UngetCh() ;
		goto Declare ;
	case tknEqu :
	case tknLabel :
		/*
		 *	Treat these as #defines
		 */	
		pun->utType = utDefine ;
		goto Declare ;
	case tknStruc :
		/*
		 *	This is a type definition
		 */
		pun->utType = utTypedef ;
		do
		{
			tkn = TknGet(  &pss, ltAsm ) ;
			tkn = TknGet(  &pss, ltAsm ) ;
			if ( !FReadln() )
			{
				FreePss( pss ) ;
				Error( errEOF, (char *)NULL ) ;
				return( fFalse ) ;
			}
		} while( tkn != tknEnds ) ;
		goto Declare ;
	}
Declare:
	FreePss( pss ) ;
	FreePss( pun->pssDeclare ) ;
	pun->pssDeclare = PssEndTkn( fTrue ) ;
	return( fTrue )  ;
}

/*
 *	Purpose:
 *		parse a text file, looking for _subsystem at beginning of file
 *		then builds record containing rest of the text in file
 *
 *	Parameters:
 *	        pun:	pointer to database record that is partially
 *			initialized by Parse()
 *
 *	Return Value:
 *		fTrue if successful, fFalse if not
 */
_public BOOL FParseTxt( pun )
UN * pun ;
{
	SS * pss ;
	BOOL fOk ;

	pss = (SS *)NULL ;
	fOk = ( TknGet( &pss, ltTxt ) == tknSubsystem ) ;
	if ( fOk )
	{
		ReadSubsystem( ltTxt, &pun->pssSubsystem ) ;
		MarkTkn( fFalse ) ;
		while( ChGet() != EOF )
			;
		pun->pssGeneral = PssEndTkn( fFalse ) ;
		pun->utType = utSummary ;
		pun->fPublic = fTrue ;
		pun->fHidden = fFalse ;
	}
	else
		Error( errTxtFile, (char *)NULL ) ;
	FreePss( pss ) ;
	return( fOk ) ;
}

/*
 *	Purpose:
 *		read the rest of a cProc assembly language
 *		procedure, assuming that the cProc has been
 *		read.
 *	
 *	Parameters:
 *		pun:   record to read into
 *	
 *	Return Value:
 *		fTrue if procedure successfully read, fFalse otherwise
 */

BOOL FParseAsmProc( pun )
UN * pun ;
{
	SS * pss ;
	SS * pssTrim ;
	TKN tkn ;
	char * rgb ;
	int ch ;

	pss = (SS *)NULL ;
	/*
	 *	Got the cProc, get symbol, and then parse until we hit cBegin
	 */
	tkn = TknGet( &pun->pssSymbol, ltAsm ) ;
	if ( tkn != tknId )
	{
		Error( errSyntax, (char *)NULL ) ;
		return( fFalse ) ;
	}
	tkn = TknGet( &pss, ltAsm ) ;
	while( tkn != tknCBegin )
	{
		if ( tkn == EOF )
			break ;
		tkn = TknGet( &pss, ltAsm ) ;
	}
	if ( tkn == EOF )
	{
		Error( errSyntax, (char *)NULL ) ;
		FreePss( pss ) ;
		return( fFalse ) ;
	}

	/*
	 *	Now do some evil work trimming off the cBegin and
	 *	any white space preceding it.
	 */
	FreePss( pun->pssDeclare ) ;
	pun->pssDeclare = pssTrim = PssEndTkn( fTrue ) ;
	pssTrim->ibMac -= 6; /*length of cBegin */
	rgb = pssTrim->pbf->rgb ;
	while( isspace( rgb[pssTrim->ibMac-1] ) )
		pssTrim->ibMac -- ;

	/*
	 *	Read past all of the garbage until past cEnd line
	 */
	tkn = TknGet( &pss, ltAsm ) ;
	while( tkn != tknCEnd )
	{
		if ( tkn == EOF )
			break ;
		tkn = TknGet( &pss, ltAsm ) ;
	}
	if ( tkn == tknCEnd )
	{
		ch = ChGet() ;
		while( ch != '\n' && ch != EOF )
			ch = ChGet() ;
	}
	FreePss( pss ) ;
	return( fTrue ) ;
}

/*
 *	Purpose:
 *		Given the start and finish token types of a nesting
 *		group, e.g '(', ')', this routine will read and match
 *		until we are unnested.  Returns either match token or EOF
 *		Prints error message if hits EOF.
 *
 *	Parameters:
 *		tknStart:	token type that has been read and starts
 *				a nesting group
 *		tknEnd:		token type that closes a nesting group
 *		lt		language type
 *
 *	Return Value:
 *		either tknEnd or EOF
 */

 TKN TknUnNest( tknStart, tknEnd, lt )
 TKN tknStart ;
 TKN tknEnd ;
 LT lt ;
 {
	SS * pss = (SS *)NULL ;
	TKN tkn ;
	int cNest = 1;

	while( fTrue )
	{
		tkn = TknGet( &pss, lt ) ;
		if ( tkn == tknStart )
			cNest ++ ;
		else if ( tkn == tknEnd && --cNest == 0 )
			break ;
		else if ( tkn == EOF )
		{
			Error( errEOF, (char *)NULL ) ;
			break ;
		}
	}
	FreePss( pss ) ;
	return( tkn ) ;
}

/*
 *	Purpose:
 *		Parse the sequence _subsystem( name ) (or _section(name))
 *		from the file, given that the token _subsystem (or _section)
 *		has been already read.  Prints error message if syntax
 *		error is seen.
 *
 *		Also called for assembly language.  In this case the parentheses
 *		are not used.
 *
 *	Parameters:
 *		lt:		language type, assembly language
 *				has different format
 *		ppssName:	will be filled in with subsystem
 *				name upon return. this routine will
 *				free up old value, so make certain
 *				it is initialized
 *
 *	Return Value:
 *		None
 */

void ReadSubsystem( lt, ppssName )
LT lt ;
SS ** ppssName ;
{
	SS * pss ;
	TKN tkn ;
	int ch ;
	int chGoal ;
	
	pss = (SS *)NULL ;
	if ( lt != ltAsm && (tkn = TknGet( &pss, lt )) != '(' )
		Error( errSubsystem, (char *)NULL ) ;
	else
	{
		chGoal = (lt == ltAsm) ? '\n' : ')' ;
		MarkTkn( fTrue ) ;
		do
		{
			ch = ChGet() ;
		} while( ch != chGoal && ch != EOF ) ;
		if ( ch == EOF )
			Error( errSubsystem, (char *)NULL ) ;
		else
		{
			UngetCh() ;
			pss = PssEndTkn( fTrue ) ;
			if ( lt != ltAsm || CmCmpSzPss( "macro", pss ) != cmEq )
				CopyPss( ppssName, pss ) ;
			ch = ChGet() ;
			MarkTkn( fTrue ) ;
		}
	}
	FreePss( pss ) ;
}

/*
 *	Purpose:
 *		Handle _public, _private, _hidden keywords.  Set visibility
 *		flags in the database record
 *
 *	Parameters:
 *		tkn:		visibility token that was read
 *		pun:		pointer to database record
 *		fVisSeen:	tells whether a visibility quality already seen
 *
 *	ReturnValue:
 *		None
 */

void HandleVisible( tkn, pun, fVisSeen  )
TKN tkn ;
UN * pun ;
BOOL fVisSeen ;
{
	switch( tkn )
	{
	case tknPublic :
		pun->fPublic = fTrue ;
		pun->fHidden = fFalse ;
		break ;
	case tknPrivate :
		pun->fHidden = fFalse ;
		pun->fPublic = fFalse ;
		break ;
	case tknHidden :
		pun->fHidden = fTrue ;
		break ;
	}
	if ( fVisSeen )
		Error( errTooVis, (char *)NULL ) ;
	MarkTkn( fTrue ) ;
}

/*
 *	Two stacks of symbols, one for data and the other for typedef's
 *	used internally for the parsing stack
 */
static SS * pssTypedef ;
static SS * pssData ;

/*
 *	Purpose:
 *		Initialize the parsing stack for symbols
 *
 *	Parameters:
 *		None
 *
 *	Return Value:
 *		None
 */
void InitParse()
{
	pssTypedef = (SS *)NULL ;
	pssData = (SS *)NULL ;
}

/*
 *	Purpose:
 *		Check whether any symbols have been placed on the
 *		parsing stack
 *
 *	Parameters:
 *		None
 *
 *	Return Value:
 *		fTrue if symbols stored, fFalse otherwise
 */
BOOL FEmpty()
{
	return( pssTypedef == (SS *)NULL && pssData == (SS *)NULL ) ;
}

/*
 *	Purpose:
 *		Push a symbol on the parsing stack.  Steals
 *		its storage area and resets argument to NULL
 *
 *	Parameters:
 *		ppss:	pointer to symbol
 *		ut:	it's type (either utData or utTypedef)
 *
 *	Return Value:
 *		None.
 */
void Push( ppss, ut )
SS ** ppss ;
UT ut ;
{
	switch( ut )
	{
		case utTypedef :
			(*ppss)->pssNext = pssTypedef ;
			pssTypedef = *ppss ;
			break ;
		case utData :
			(*ppss)->pssNext = pssData ;
			pssData = *ppss ;
			break ;
		default :
			assert( fFalse ) ;
	}
	*ppss = (SS *)NULL ;
}

/*
 *	Purpose:
 *		Pop off one symbol from stack of stored symbols.
 *		There must be some available.
 *
 *	Parameters:
 *		ppss:	pointer to place to receive symbol
 *		put:	pointer to receive type
 *
 *	Return Value:
 *		None
 */
void Pop( ppss, put )
SS ** ppss ;
UT * put ;
{
	if ( pssTypedef != (SS *)NULL )
	{
		FreePss( *ppss ) ;
		*ppss = pssTypedef ;
		pssTypedef = pssTypedef->pssNext ;
		*put = utTypedef;
	}
	else if ( pssData != (SS *)NULL )
	{
		FreePss( *ppss ) ;
		*ppss = pssData ;
		pssData = pssData->pssNext ;
		*put = utData;
	}
}
