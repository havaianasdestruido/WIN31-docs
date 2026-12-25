/*****************************************************************************
*                                                                            *
*  STACKDRV.C                                                                *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*   Test driver for Stack ADT                                                *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner: johnsc                                                     *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

#define H_STACK
#include <help.h>
#include <memory.h>

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

HSTACK rghstack[ 10 ];
INT    rgcbse[ 10 ];    // cbse of each stack
INT    id;              // current stack

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

void      cdecl   main    ( INT, char ** );
void              Usage   ( void );
void FAR  PASCAL  Callback( QV );


/***************************************************************************\
*
- Function:     main( argc, argv )
-
* Purpose:      Test main for STACK driver.  Accepts stack commands and
*               prints out the results of those commands.
*
* ASSUMES
*
*   args IN:    argc, argv - currently ignored
*
* Notes:        See Usage() for list of supported interactive commands.
*
\***************************************************************************/
void cdecl
main( argc, argv )
INT argc;
char **argv;
  {
  RC     rc;
  char   rgch[ 256 ];
  char   rgchEl[ 256 ];
  BOOL   fDone = fFalse;
  INT    cse, cbse;


  for ( id = 0; id < 10; id++ )
    rghstack[id] = hNil;

  while ( !fDone )
    {
    printf( "Command: " );
    if ( NULL == fgets( rgch, 255, stdin ) )
      {
      fDone = fTrue;
      continue;
      }

    switch ( *rgch )
      {
      default:
      case '?':
        Usage();
        break;

      case 'q': // quit
        fDone = fTrue;
        break;

      case 'i': // init a stack
        if ( 3 != sscanf( rgch, "i %d %d %d", &id, &cse, &cbse ) )
          Usage();
        else if ( 0 > id || 9 < id )
          {
          printf( "Stack ids must be in range 0 - 9.\n" );
          }
        else if ( hNil != rghstack[id] )
          {
          printf( "Stack id %d in use.\n", id );
          }
        else
          {
          rc = RcInitStack( &rghstack[id], cse, cbse, Callback );
          printf( "Init of stack %d %sed.\n",
                  id, ( rcSuccess == rc ) ? "succeed" : "fail" );
          if ( rcSuccess != rc )
            {
            rghstack[id] = hNil;
            }
          rgcbse[id] = cbse;
          }
        break;

      case 'f': // fini a stack
        if ( 1 != sscanf( rgch, "f %d", &id ) )
          {
          Usage();
          }
        else if ( 0 > id || 9 < id )
          {
          printf( "Id must be in range 0 - 9.\n" );
          }
        else if ( hNil == rghstack[ id ] )
          {
          printf( "Stack %d not initialized\n", id );
          }
        else
          {
          rc = RcFiniStack( rghstack[ id ] );
          printf( "Fini of stack %d %sed.\n",
                  id, ( rcSuccess == rc ) ? "succeed" : "fail" );
          rghstack[ id ] = hNil;
          }
        break;

      case '+': // push onto a stack
        if ( 2 != sscanf( rgch, "+ %d %s", &id, rgchEl ) )
          {
          Usage();
          }
        else if ( 0 > id || 9 < id )
          {
          printf( "Id must be in range 0 - 9.\n" );
          }
        else if ( hNil == rghstack[ id ] )
          {
          printf( "Stack %d not initialized\n", id );
          }
        else
          {
          rc = RcPushStack( rghstack[id], rgchEl );
          printf( "Push of <%s> onto stack %d %sed.\n",
                  rgchEl, id, ( rcSuccess == rc ) ? "succeed" : "fail" );
          }
        break;

      case '-': // pop from stack
        if ( 1 != sscanf( rgch, "- %d", &id ) )
          {
          Usage();
          }
        else if ( 0 > id || 9 < id )
          {
          printf( "Id must be in range 0 - 9.\n" );
          }
        else if ( hNil == rghstack[ id ] )
          {
          printf( "Stack %d not initialized\n", id );
          }
        else
          {
          rc = RcPopStack( rghstack[id] );
          printf( "Pop of stack %d %sed.\n",
                  id, ( rcSuccess == rc ) ? "succeed" : "fail" );
          }

        break;

      case 't': // get top of stack
        if ( 1 != sscanf( rgch, "t %d", &id ) )
          {
          Usage();
          }
        else if ( 0 > id || 9 < id )
          {
          printf( "Id must be in range 0 - 9.\n" );
          }
        else if ( hNil == rghstack[ id ] )
          {
          printf( "Stack %d not initialized\n", id );
          }
        else
          {
          memset( rgchEl, 0, 256 );
          rc = RcTopStack( rghstack[id], rgchEl );
          if ( rcSuccess == rc )
            {
            printf( "Top of stack %d is <%s>\n", id, rgchEl );
            }
          else
            {
            printf( "Top on stack %d failed.\n", id );
            }
          }
        break;

      case 'e': // empty?
        if ( 1 != sscanf( rgch, "e %d", &id ) )
          {
          Usage();
          }
        else if ( 0 > id || 9 < id )
          {
          printf( "Id must be in range 0 - 9.\n" );
          }
        else if ( hNil == rghstack[ id ] )
          {
          printf( "Stack %d not initialized\n", id );
          }
        else
          {
          printf( "Stack %d %s empty.\n",
                  id, FEmptyStack( rghstack[id] ) ? "is" : "is not" );
          }
        break;

      case 'g': // get ith element
      case 's': // set ith element
        printf( "Unimplemented command: %s", rgch );
        break;

      case 'd': // dump a list
        if ( 1 != sscanf( rgch, "d %d", &id ) )
          {
          Usage();
          }
        else if ( 0 > id || 9 < id )
          {
          printf( "Id must be in range 0 - 9.\n" );
          }
        else if ( hNil == rghstack[ id ] )
          {
          printf( "Stack %d not initialized\n", id );
          }
        else
          {
          INT i, iMax = CElementsStack( rghstack[id] );
          printf( "Stack %d contains\n\t{\n", id );
          for ( i = 0; i < iMax; i++ )
            {
            memset( rgchEl, 0, 256 );
            rc = RcGetIthStack( rghstack[id], i, rgchEl );
            if ( rcSuccess != rc )
              {
              printf( "Error getting element %d.\n", i );
              break;
              }
            printf( "\t<%s>,\n", rgchEl );
            }
          printf( "\t};\n" );
          }

        break;

      case 'l': // list stacks
        printf( "active stacks:\n" );
        for ( id = 0; id < 10; id++ )
          {
          if ( hNil != rghstack[id] )
            printf( "\t%d\n", id );
          }
        putchar( '\n' );
        break;
      }
    }
  printf( "Bye!\n" );
  }



/***************************************************************************\
*
- Function:     Usage()
-
* Purpose:      Print usage message listing legal commands
*
\***************************************************************************/
void
Usage()
  {
  printf( "\n" );
  printf( "Use one letter commands followed by arguments:\n" );
  printf( "  q - quit\n" );
  printf( "  ? - this help smag\n" );
  printf( "  i id cElements cbElement\n\t- init a stack\n" );
  printf( "  f id \n\t- finish off a stack\n" );
  printf( "  + id <sz>\n\t- push sz onto stack id\n" );
  printf( "  - id\n\t- pop stack <id>\n" );
  printf( "  t id\n\t- get top of stack <id>\n" );
  printf( "  g id i\n\t- get ith element of stack <id>\n" );
  printf( "  s id i <sz>\n\t- set ith element of stack <id>\n" );
  printf( "  l - list stacks\n" );
  printf( "  d id\n\t-dump a stack\n" );
  printf( "\n" );
  }

/***************************************************************************\
*
- Function:     Callback( qv )
-
* Purpose:      Callback function to print contents of discarded stack elements
*
* ASSUMES
*
*   args IN:    qv - contents of element being discarded
*
*   globals IN: rgcbse  - array of stack element sizes (indexed by id)
*               id      - id of currently active stack
*
* PROMISES
*
*   state OUT:  prints contents of stack element being discarded
*
\***************************************************************************/
void FAR PASCAL
Callback( qv )
QV qv;
  {
  QB  qb;
  INT cb;

  printf( "elem = <" );
  for ( cb = rgcbse[id], qb = qv; cb > 0; --cb, ++qb )
    {
    putchar( *qb );
    }
  printf( ">\n" );
  }

/* EOF */
