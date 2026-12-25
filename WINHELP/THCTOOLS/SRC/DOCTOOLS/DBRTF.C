/*
 *	dbrtf.c
 *
 *	This file is used to convert doctools databases into RTF files
 *	for WinHelp.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "standard.h"
#include "dbhlp.h"

_subsystem( dbhlp )

/* RTF Header strings */
char szIntro[] = "{\\rtf1\\ansi" ;
char szFont[] = "\\deff0{\\fonttbl{\\f0\\froman Tms Rmn;}{\\f1\\fswiss Helv;}}";

char szColor1[] = "{\\colortbl;\\red0\\green0\\blue0;\\red0\\green0\\blue255;" ;
char szColor2[] = "\\red0\\green255\\blue255;\\red0\\green255\\blue0;" ;
char szColor3[] = "\\red255\\green0\\blue255;\\red255\\green0\\blue0;" ;
char szColor4[] = "\\red255\\green255\\blue0;\\red255\\green255\\blue255;}" ;

char szSet[] = "\\sectd\\pard\\plain\\fs20\\keep" ;
char szReset[] = "\\sectd\\pard\\plain" ;


/* Footnote string */
char szFootnote[] =
   "{\\fs16\\up6 %c{\\footnote \\pard\\plain \\fs20 {\\fs16\\up6 %c} %s}}\n" ;


FILE * pfileRTF, * pfileALS, * pfileIDX ;

/*
 *	
 */

void InitHelp( char * szName ) 
{
	char szRTF[20] ;
	char * pch ;
	int ch, ch1, ch2 ;

	for (pch = szRTF; *szName != '.' && *szName != '\0'; 
		*pch++ = *szName++ ) ;
	
	strcpy( pch, ".rtf" ) ;
	unlink( szRTF ) ;
	pfileRTF = fopen( szRTF, "w" ) ;

	strcpy( pch, ".als" ) ;
	unlink( szRTF ) ;
	pfileALS = fopen( szRTF, "w" ) ;

	strcpy( pch, ".idx" ) ;
	pfileIDX = fopen( szRTF, "rb" ) ;
	if ( pfileIDX == NULL )
		{
		fprintf( stderr, "error:  Could not find file %s.\n", szRTF );
		exit( 1 ) ;
		}

	/* Read to the first 'XXX', echoing everything else to pfileRTF */
	while ((ch = fgetc( pfileIDX )) != EOF)
		if (ch == 'X')
		{
			ch1 = fgetc( pfileIDX );
			ch2 = fgetc( pfileIDX );
			if (ch1 == 'X' && ch2 == 'X')
				break;
			fputc( ch, pfileRTF );
			fputc( ch1, pfileRTF );
			fputc( ch2, pfileRTF );
		}
		else
			fputc( ch, pfileRTF );

	/* Read to the second 'XXX', ignoring everything in between */
	while ((ch = fgetc( pfileIDX )) != EOF)
		if (ch == 'X')
		{
			ch1 = fgetc( pfileIDX );
			ch2 = fgetc( pfileIDX );
			if (ch1 == 'X' && ch2 == 'X')
				break;
		}


	if (ch == EOF)
	{
		fprintf(stderr, "error: %s does not contain XXX <stuff> XXX\n", szRTF );
		exit( 1 );
	}

	fputs( szSet, pfileRTF ) ;
}

void PrintTitle( char * szTitle ) 
{
	fprintf( pfileRTF, szFootnote, '$', '$', szTitle ) ;
}

void PrintKeyword( char * szKeyword ) 
{
	fprintf( pfileRTF, szFootnote, 'K', 'K', szKeyword ) ;
}

void PrintBrowse( char * szBrowse ) 
{
	fprintf( pfileRTF, szFootnote, '+', '+', szBrowse ) ;
}

void PrintContextString( char * szContextString ) 
{
	fprintf( pfileRTF, szFootnote, '#', '#', szContextString ) ;
}

void MakeAlias( char * szAlias, char * szContextString ) 
{
	fprintf( pfileALS, "%s=%s\n", szAlias, szContextString ) ;
}


void PrintSz( char * sz ) 
{
	char ch;

	while (*sz)
		switch (ch = *sz++)
		{
		case '\n':
			fputs( "\\par\n", pfileRTF ) ;
			break;
		
		case '\t':
			fputs( "\\tab ", pfileRTF ) ;
			break;
		
		case '\\':
		case '{':
		case '}':
			fputc( '\\', pfileRTF ) ;
			fputc( ch, pfileRTF ) ;
			break;

		default:
			fputc( ch, pfileRTF ) ;
			break;
		}
}

void PrintBoldSz( char * sz ) 
{
	fputs( "{\\b ", pfileRTF ) ;
	PrintSz( sz ) ;
	fputc( '}', pfileRTF ) ;
}

void PrintLink( char * szString, char * szContextString ) 
{
	fputs( "{\\tab\\strike ", pfileRTF ) ;
	PrintSz( szString ) ;
	fputs( "}{\\v ", pfileRTF ) ;
	PrintSz( szContextString ) ;
	fputc( '}', pfileRTF ) ;
}


void EndTopic( void ) 
{
	fputs( "\\page\n", pfileRTF ) ;
}

void EndHelp( void ) 
{
	int ch;

	fputs( szReset, pfileRTF ) ;
	while ((ch = fgetc( pfileIDX )) != EOF)
		fputc( ch, pfileRTF );
	fclose( pfileIDX );
	fclose( pfileRTF ) ;
	fclose( pfileALS ) ;
}
