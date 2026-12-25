/*
 *  dbadv.c
 *
 *  This file is used to convert doctools databases into Advisor sources
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "standard.h"
#include "dbhlp.h"

_subsystem( dbhlp )

FILE * pFileADV;
FILE * pFileTMP;
char rgchTitle[255] = "";
int fStartTopic = 1;
int cLinesTopic = 0;

/*
 *  
 */

void InitHelp( char * szName ) 
{
  char szRTF[20] ;
  char * pch ;

  for (pch = szRTF; *szName != '.' && *szName != '\0'; 
    *pch++ = *szName++ ) ;
  
  strcpy( pch, ".qhf" ) ;
  unlink( szRTF ) ;
  pFileADV = fopen( szRTF, "w" ) ;

  pFileTMP = fopen( "dbadv.tmp", "w+" ) ;

}

void PrintTitle( char * szTitle ) 
{
  strcpy (rgchTitle, szTitle);
}

void PrintKeyword( char * szKeyword ) 
{
  fprintf( pFileADV, ".context %s\n", szKeyword ) ;
}

void PrintBrowse( char * szBrowse ) 
{
}

char buf[255];

void PrintContextString( char * szContextString ) 
{
  if (cLinesTopic)
    {
    fprintf (pFileADV, ".length %d", cLinesTopic);
    cLinesTopic = 0;

    fseek (pFileTMP, 0, SEEK_SET);
    while (fgets (buf, sizeof buf, pFileTMP) > 0)
      fputs (buf, pFileADV);

    fclose(pFileTMP);
    unlink( "dbadv.tmp" ) ;
    pFileTMP = fopen( "dbadv.tmp", "w+" ) ;
    }
  fprintf( pFileADV, ".context %s\n", szContextString ) ;
}

void MakeAlias( char * szAlias, char * szContextString ) 
{
}


void PrintSz( char * sz ) 
{
  char ch;

  fStartTopic = 0;
  if (rgchTitle[0])
    {
    fprintf( pFileTMP, ".topic %s\n", rgchTitle ) ;
    rgchTitle[0] = 0;
    }

  while (*sz)
    switch (ch = *sz++)
    {
    case '\\':
      fputc( '\\', pFileTMP ) ;
      fputc( ch, pFileTMP ) ;
      break;

    case '\n':
      cLinesTopic++;

    default:
      fputc( ch, pFileTMP ) ;
      break;
    }
}

void PrintBoldSz( char * sz ) 
{
int fBoldState = 0;

fStartTopic = 0;
if (rgchTitle[0])
  {
  fprintf( pFileTMP, ".topic %s\n", rgchTitle ) ;
  rgchTitle[0] = 0;
  }

while (*sz)
  {
  switch (*sz)
    {
  case '\n':
    if (fBoldState)
      {
      fputs( "\\b", pFileTMP ) ;
      fBoldState = 0;
      }
    fputc ('\n', pFileTMP);
    cLinesTopic++;
    break;

  default:
    if (!fBoldState)
      {
      fputs( "\\b", pFileTMP ) ;
      fBoldState = 1;
      }
    fputc (*sz, pFileTMP);
    break;
    }
  sz++;
  }
if (fBoldState)
  fputs( "\\b", pFileTMP ) ;
}

void PrintLink( char * szString, char * szContextString ) 
{
  fputs( "\\a", pFileTMP ) ;
  PrintSz( szString ) ;
  fputs( "\\v", pFileTMP ) ;
  PrintSz( szContextString ) ;
  fputs( "\\v", pFileTMP ) ;
}


void EndTopic( void ) 
{

}

void EndHelp( void ) 
{
  fclose( pFileADV ) ;
  fclose( pFileTMP ) ;
  unlink( "dbadv.tmp" ) ;
}
