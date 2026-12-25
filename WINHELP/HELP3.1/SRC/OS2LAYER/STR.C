/****************************************************************************\
*
*  SZ.C
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Description: String abstraction for layer
*
******************************************************************************
*
*  Revision History:  Created 12/2/88 by Robert Bunney
*   4/14/89 johnsc - added Sz and St interfaces
*
******************************************************************************
*
*  Known Bugs: None
*
*    assumes SZ implemented as SZ.
*
*****************************************************************************/

#define H_STR
#include  <help.h>


/***************************************************************************\
*
* Function:     StCat( stDst, stSrc )
*
* Purpose:      Concatenate stSrc to the end of stDst.
*
* Method:       
*
* ASSUMES
*
*   args IN:    stDst must be big enough to hold resulting st;
*               resulting st must be < 258 bytes (including count byte)
*
* PROMISES
*
*   returns:    stDst
*
*   args OUT:   stDst - pointer to buffer holding resulting st
*
* Side Effects: 
*
* Bugs:         
*
* Notes:        
*
\***************************************************************************/
ST FAR PASCAL
StCat( stDst, stSrc )
ST  stDst, stSrc;
{
  
  QvCopy( stDst + *stDst, stSrc, 1 + (LONG)*stSrc );
  *stDst += *stSrc;

  return stDst;
}

INT FAR PASCAL
WCmpSt( st1, st2 )
ST  st1, st2;
{
  unsigned char cb;
  char          dcb = *st1 - *st2, dch = 0;


  for ( cb = MIN( *st1, *st2 ), st1++, st2++; cb > 0; cb++, st1++, st2++ )
    {
    if ( dch = *st1 - *st2 ) break;
    }

  if ( dch )
    return dch < 0 ? -1 : 1;

  return dcb < 0 ? -1 : ( dcb > 0 ? 1 : 0 );
}

SZ FAR PASCAL
SzFromSt( st )
ST st;
{
  BYTE cb = *st;

  QvCopy( st, st+1, (LONG)cb );
  *(st + cb) = '\0';

  return (SZ)st;
}

ST FAR PASCAL
StFromSz( qb )
SZ qb;
{
  BYTE cb = BLoByteW( CbLenSz( (SZ)qb ) );

  QvCopy( qb+1, qb, (LONG)cb );
  *qb = cb;

  return (ST)qb;
}


/*******************************************************************\
*
*  The following stuff is for international string comparisons.
*  These functions are insensitive to case and accents.  For a
*  function that distinguishes between all char values, we use
*  WCmpSz(), which behaves just like strcmp().
*
*  The tables in maps.h were generated from the ones used in help 2.5
*  which were stolen from Opus international stuff.
*
*  There are two loops for speed.  These should be redone in assembly.
*
\*******************************************************************/

#include "maps.h" /* the two mapping tables */

int FAR PASCAL
WCmpiSz( sz1, sz2 )
SZ sz1, sz2;
{
  while ( 0 == (int)( (unsigned char)*sz1 - (unsigned char)*sz2 ) )
    {
    if ( '\0' == *sz1 ) return 0;
    sz1++; sz2++;
    }

  while ( 0 == ( mpchordNorm[(unsigned char)*sz1] - mpchordNorm[(unsigned char)*sz2] ) )
    {
    if ( '\0' == *sz1 ) return 0;
    sz1++; sz2++;
    }

  return mpchordNorm[(unsigned char)*sz1] - mpchordNorm[(unsigned char)*sz2];
}

int FAR PASCAL
WCmpiScandSz( sz1, sz2 )
SZ sz1, sz2;
{
  while ( 0 == (int)( (unsigned char)*sz1 - (unsigned char)*sz2 ) )
    {
    if ( '\0' == *sz1 ) return 0;
    sz1++; sz2++;
    }

  while ( 0 == ( mpchordScan[(unsigned char)*sz1] - mpchordScan[(unsigned char)*sz2] ) )
    {
    if ( '\0' == *sz1 ) return 0;
    sz1++; sz2++;
    }

  return mpchordScan[(unsigned char)*sz1] - mpchordScan[(unsigned char)*sz2];
}

/* case changing functions */

SZ FAR PASCAL
SzToUpperSz( sz )
SZ sz;
{
  SZ szT = sz;

  while ( '\0' != *sz )
    {
    *sz = ChToUpperCh( *sz );
    sz++;
    }

  return szT;
}

SZ FAR PASCAL
SzToLowerSz( sz )
SZ sz;
{
  SZ szT = sz;

  while ( '\0' != *sz )
    {
    *sz = ChToLowerCh( *sz );
    sz++;
    }

  return szT;
}

/* EOF */
