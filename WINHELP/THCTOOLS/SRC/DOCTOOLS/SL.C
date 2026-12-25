/*
 *	sl.c
 *
 *	Sorted list of substrings
 */

#include <stdio.h>
#include <ctype.h>
#include <assert.h>
#include <os2.h>
#include "standard.h"
#include "buffer.h"

_subsystem( buffer )

/*
 *	Purpose:
 *		Insert an SS into a "sl" in sorted order, if not
 *		already present.
 *
 *	Parameters:
 *		pss:	substring
 *		ppsl:	pointer to current list, may point to NULL
 *
 *	Return Value:
 *		None
 */

_public void SortedInsertPsl( pss, ppsl )
SS * pss ;
SL ** ppsl ;
{
	SL ** ppslPrev = ppsl ;
	SL * psl = *ppsl ;
	SL * pslNew ;
	CM cm ;

	while ( psl != (SL *)NULL )
	{
		cm = CmCmpPss( pss, psl->pss ) ;
		if ( cm == cmEq )
			return ;
		else if ( cm == cmLt )
			break ;
		ppslPrev = &psl->pslNext ;
		psl = psl->pslNext ;
	}
	pslNew = (SL *)malloc( sizeof( SL ) ) ;
	if ( pslNew == (SL *)NULL )
	{
		Error( errNoMem, (char *)NULL ) ;
		DosExit( EXIT_PROCESS, 1 ) ;
	}
	pslNew->pslNext = psl ;
	pslNew->pss = (SS *)NULL ;
	CopyPss( &pslNew->pss, pss ) ;
	ExtendPss( pslNew->pss, 0, 0 ) ;
	*ppslPrev = pslNew ;
}

/*
 *	Purpose:
 *		Remove the top node from a sorted list of substrings
 *		and return it.  Return NULL if list is empty.
 *
 *	Parameters:
 *		ppsl:	pointer to current list, may point to NULL
 *
 *	Return Value:
 *		Pointer to SS.
 */

_public SS * PssDeleteFromPsl( ppsl )
SL ** ppsl ;
{
	SL * psl = * ppsl ;
	SS * pss ;

	if ( psl == (SL *)NULL )
		return( (SS *)NULL ) ;
	*ppsl = psl->pslNext ;
	pss = psl->pss ;
	free( psl ) ;
	return( pss ) ;
}
