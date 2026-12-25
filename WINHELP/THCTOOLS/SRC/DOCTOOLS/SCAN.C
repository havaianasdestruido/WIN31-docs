/*
 *	scan.c
 *
 *	This file contains a routine that can be used on DOS or OS2 to
 *	translate an environment string.  It could be done more simply
 *	on OS2 with DosScanEnv, but that is not part of the DOS family
 *	API.
 */

#define INCL_DOS

#include <stdio.h>
#include <os2.h>
#include "standard.h"
#include "scan.h"

/*
 *	Purpose:
 *		Look up string in environment in order to find a
 *		translation of the form name=value.  Return value
 *		found or NULL.
 *
 *	Parameter:
 *		szName:	string to be translated, it must not contain an =
 *
 *	Return Value:
 *		Pointer to translation in default data segment.
 */

char * SzScanEnv( szName )
char * szName ;
{
	PCH lpchEnviron ;
	PCH lpch ;
	SEL selEnviron ;
	USHORT usOffsetCmd ;
	char * pch ;
	char * szValue ;
	int cb ;

	if ( DosGetEnv( (PUSHORT)&selEnviron, (PUSHORT)&usOffsetCmd ) != 0 )
		return( (char *)NULL ) ;
	lpchEnviron = MAKEP( selEnviron, 0 ) ;
	while( *lpchEnviron )
	{
		pch = szName ;
		while( *pch && *pch == *lpchEnviron )
		{
			pch ++ ;
			lpchEnviron ++ ;
		}
		if ( *pch == '\0' && *(lpchEnviron ++) == '=' )
		{
			cb = 0 ;
			lpch = lpchEnviron ;
			while( *(lpch ++) )
				cb ++ ;
			szValue = (char *)malloc( cb+1 ) ;
			if ( szValue == (char *)NULL )
			{
				Error( errNoMem, (char *)NULL ) ;
				DosExit( EXIT_PROCESS, 1 ) ;
			}
			lpch = lpchEnviron ;
			pch = szValue ;
			while( *(pch ++) = *(lpch ++) )
				;
			return( szValue ) ;
		}
		while( *(lpchEnviron ++) )
			;
	}
	return( (char *)NULL ) ;
}
