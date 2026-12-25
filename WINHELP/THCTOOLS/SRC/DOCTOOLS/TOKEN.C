/*
 *	token.c
 *
 *	Token processing
 */

#include <stdio.h>
#include <ctype.h>
#include "standard.h"
#include "buffer.h"
#include "token.h"

_subsystem( token )

/*
 *	Table structure for internal implementation of token interface
 *		sz:	string to match
 *		tkn:	tkn value that corresponds to it
 */

typedef struct _lu
{
	char * sz ;
	TKN	tkn ;
} LU ;

/*
 *	Table of special tokens to recognize for C, C++, and ASM
 *
 *	+++
 *
 *	NOTE: Keep in alphabetical order.
 */

LU rgluSpecial[]
= {
     { "_begin_ignore", tknBeginHide },
	  { "_end_ignore", tknEndHide },
	  { "_hidden", tknHidden },
     { "_private", tknPrivate },
     { "_public", tknPublic },
     { "_section", tknSection },
     { "_subsystem", tknSubsystem }
  } ;

/*
 *	Table of special tokens to recognize for C and C ++
 *
 *	+++
 *
 *	NOTE: Keep in alphabetical order.  We also have to recognize
 *	      "class" for C++, but this is a special case
 */	

LU rgluC[]
= {
     { "extern", tknExtern },
     { "struct", tknStruct },
     { "typedef", tknTypedef },
     { "union", tknUnion }
  } ;

/*
 *	Table of special tokens to recognize for assembly language.
 *
 *	+++
 *
 *	NOTE: Keep in alphabetical order.
 */

LU rgluAsm[]
= {
     { "cBegin", tknCBegin },
     { "cEnd", tknCEnd },
     { "cProc", tknCProc },
     { "db", tknDb },
     { "dd", tknDd },
     { "df", tknDf },
     { "dq", tknDq },
     { "dt", tknDt },
     { "dw", tknDw },
     { "ends", tknEnds },
     { "equ", tknEqu },
     { "label", tknLabel },
     { "struc", tknStruc }
  } ;

/*
 *	Purpose:
 *		Read next token from the file.  Tokens are identifiers,
 *	        strings literals, character constants, numbers, #define,
 *		lines starting with a #, and one character symbols.
 *		White space is read over.
 *
 *	Parameters:
 *		ppss:	Old value of *pss is freed up, and this routine
 *	        	copies in new token string.  The token string is
 *			only non-NULL when it is of type tknId, comment
 *			or one of the id-style tokens, e.g. tknSubsystem
 *		lt:	indicates the language type -- should be ltC or
 *			ltAsm
 *
 *	Return Value:
 *	        return token type or EOF
 */

_public TKN TknGet( ppss, lt )
SS ** ppss ;
LT lt ;
{
	int ch ;
	int chEnd ;
	int ilu ;
	BOOL fFirst ;
	BOOL fQuote ;
	BOOL fStar ;
	CM cm ;
	TKN tkn ;

	fFirst = FBOL() ;
	ch = ChGet() ;
	FreePss( *ppss ) ;
	*ppss = (SS *)NULL ;

	/* Skip over white space */

	if ( isspace( ch ) )
	{
		do 
		{
			if ( ch == '\n' )
				fFirst = fTrue ;
		}  while( isspace( ch = ChGet() ) ) ;
	}

	/* Handle identifiers */

	if ( isalpha( ch ) || ch == '_'
	|| ((ch == '~' || ch == ':') && lt == ltCPlus) )
	{
		Mark( 0 ) ;
		ch = ChGet() ;
		while(isalnum(ch) || ch == '_' 
		|| ((ch == ':' || ch == '~') && lt == ltCPlus))
			ch = ChGet() ;
		UngetCh() ;
		*ppss = PssEndMark( 0 ) ;
		if ( lt == ltTxt )
		{
			if ( CmCmpSzPss( "_subsystem", *ppss ) == cmEq )
				return( tknSubsystem ) ;
			return( tknId ) ;
		}
		tkn = TknLookup( ppss, rgluSpecial,
					sizeof(rgluSpecial)/sizeof(LU) ) ;
		if ( tkn == tknId )
		{
			if ( lt == ltAsm )
				tkn = TknLookup( ppss, rgluAsm,
						sizeof(rgluAsm)/sizeof(LU) ) ;
			else
			{
				if ( lt == ltCPlus
				&& CmCmpSzPss( "class", *ppss ) == cmEq )
					tkn = tknClass ;
				else
					tkn = TknLookup( ppss, rgluC,
						sizeof(rgluC)/sizeof(LU) ) ;
			}
		}
		return( tkn ) ;
	}

	/* Handle numbers */

	else if ( isdigit( ch ) )
	{
		ch = ChGet() ;
		while( isdigit( ch ) )
			ch = ChGet() ;
		UngetCh() ;
		return( tknNumber ) ;
	}

	/* Handle strings */

	else if ( ch == '\'' || ch == '\"' )
	{
		chEnd = ch ;
		ch = ChGet() ;
		fQuote = fFalse ;
		while( ch != EOF && ch != '\n' )
		{
			if ( !fQuote )
			{
				if ( ch == chEnd )
					break ;
				fQuote = ( ch == '\\' ) ;
			}
			else
				fQuote = fFalse ;
			ch = ChGet() ;
		}
		if ( ch != chEnd )
			Error( errString, NULL ) ;
		return( tknString ) ;
	}

	/* Handle C comments */

	else if ( ch == '/' && (lt == ltC || lt == ltCPlus) )
	{
		ch = ChGet() ;
		UngetCh() ;
		if ( ch == '*' )
		{
			Mark( 0 ) ;
			fStar = fFalse ;
			ch = ChGet() ;
			ch = ChGet() ;
			while( ch != EOF )
			{
				if ( ch == '/' && fStar )
					break ;
				fStar = (ch == '*') ;
				ch = ChGet() ;
			}
			*ppss = PssEndMark( 0 ) ;
			return( tknComment ) ;
		}
		else if ( ch == '/' && lt == ltCPlus )
		{
			Mark( 0 ) ;
			while( fTrue )
			{
				if ( !FReadln() )
				{
					Error( errEOF, (char *)NULL ) ;
					break ;
				}
				do
				{
					ch = ChGet() ;
					if ( ch == '\n' )
						break ;
				} while( isspace( ch ) ) ;
				if ( ch != '/' )
				{
					UngetCh() ;
					break ;
				}
				ch = ChGet() ;
				if ( ch != '/' )
				{
					UngetCh() ;
					UngetCh() ;
					break ;
				}
			}
			*ppss = PssEndMark( 0 ) ;
			return( tknComment ) ;
		}
		return( '/' ) ;
	}

	/* Handle ASM comments */

	else if ( ch == ';' && lt == ltAsm )
	{
		Mark( 0 ) ;
		while( fTrue )
		{
			if ( !FReadln() )
			{
				Error( errEOF, (char *)NULL ) ;
				break ;
			}
			do
			{
				ch = ChGet() ;
				if ( ch == '\n' )
					break ;
			} while( isspace( ch ) ) ;
			if ( ch != ';' )
			{
				UngetCh() ;
				break ;
			}
		}
		*ppss = PssEndMark( 0 ) ;
		return( tknComment ) ;
	}

	/* Handle directive */

	else if ( ch == '#' && fFirst )
	{
		tkn = tknDirective ;
		ch = ChGet() ;
		while( isspace( ch ) )
		{
			if ( ch == '\n' )
			{
				UngetCh() ;
				break ;
			}
			ch = ChGet() ;
		}
		if ( ch == 'd' )
		{
			Mark( 0 ) ;
			ch = ChGet() ;
			while( isalpha( ch ) )
				ch = ChGet();
			UngetCh() ;
			*ppss = PssEndMark( 0 ) ;
			if ( CmCmpSzPss( "define", *ppss ) == cmEq )
				tkn = tknDefine ;
			else if ( !FReadln() )
				Error( errEOF, (char *)NULL ) ;
			FreePss( *ppss ) ;
			*ppss = (SS *)NULL ;
			return( tkn ) ;
		}
		else if ( !FReadln() )
			Error( errEOF, (char *)NULL ) ;
			
		return( tkn ) ;
	}


	return( ch ) ;
}

/*
 *	Purpose:
 *		This routine can be called by a higher level procedure
 *	        to start marking a larger context token than the token
 *	        routines recognize.
 *
 *	Parameters:
 *	        fRemoveWhite:	if fTrue will read over white space
 *				before marking token
 *
 *	Return Value:
 *	        None
 */

_public void MarkTkn( fRemoveWhite )
BOOL fRemoveWhite ;
{
	int ch ;

	if ( fRemoveWhite )
		while( isspace( ch = ChGet() ) ) 
			;
	else
		ch = ChGet() ;
	Mark( 1 ) ;
	if ( ch != EOF )
		UngetCh() ;
}

/*
 *	Purpose:
 *		This routine can be called by a higher level procedure
 *	        to stop marking a larger context token than the token
 *	        routines recognize and then return the token that was marked.
 *
 *	Parameters:
 *	        fRemoveWhite:	if fTrue will remove white space from
 *				end of token
 *
 *	Return Value:
 *	        Pointer to SS which was marked off.
 */

_public SS * PssEndTkn( fRemoveWhite )
BOOL fRemoveWhite ;
{
	SS * pss ;

	pss = PssEndMark( 1 ) ;
	if ( fRemoveWhite )
		while ( pss->ibMac > pss->ibMic
		&& isspace( pss->pbf->rgb[pss->ibMac-1] ) )
			pss->ibMac-- ;
	return( pss ) ;
}

/*
 *	Purpose:
 *		Lookup up identifier string in a table.  If present
 *		free up string and return type code.  Otherwise
 *		return tknId.
 *
 *	Parameter:
 *		ppss:	pointer to substring to be looked up
 *		rglu:	table
 *		iluMac:	number of entries in table
 *
 *	Return Value:
 *		token type
 */

TKN TknLookup( ppss, rglu, iluMac )
SS ** ppss ;
LU * rglu ;
int iluMac ;
{
	CM cm ;
	LU * plu ;

	for ( plu = rglu ; plu < &rglu[iluMac] ; plu ++ )
	{
		cm = CmCmpSzPss( plu->sz, *ppss ) ;
		if ( cm == cmEq )
			return( plu->tkn ) ;
		else if ( cm == cmGt )
			break ;
	}
	return( tknId ) ;
}
