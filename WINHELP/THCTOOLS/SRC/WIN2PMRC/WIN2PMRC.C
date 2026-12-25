/*---------------------------------------------------------------------*\
* win2pmrc.exe
*
* This program converts a Windows format RC file into a PM format file.
*
* Command line: pm2winrc winfile pmfile
\*---------------------------------------------------------------------*/

#include <fcntl.h>
#include <io.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/*-----------------------------------------------------------------*\
* Build flags
\*-----------------------------------------------------------------*/
#define GROWX

/*---------------------------------------------------------------------*\
* Macro definitions
\*---------------------------------------------------------------------*/

#define MAX_BUFFER  512
#define MAX_PARAM   128

/*-----------------------------------------------------------------*\
* Resource option flags.
\*-----------------------------------------------------------------*/
#define LOADOPT_PRELOAD 	0x00000001
#define LOADOPT_LOADONCALL	0x00000002
#define LOADOPT_ALL		0x000000FF

#define MEMOPT_FIXED		0x00000100
#define MEMOPT_MOVEABLE 	0x00000200
#define MEMOPT_DISCARDABLE	0x00000400
#define MEMOPT_ALL		0x0000FF00

#define MENUOPT_BREAK		0x00010000
#define MENUOPT_CHECKED 	0x00020000
#define MENUOPT_INACTIVE	0x00040000
#define MENUOPT_GRAYED		0x00080000
#define MENUOPT_HELP		0x00100000
#define MENUOPT_ALL		0x00FF0000

#define ACCELOPT_ASCII		0x01000000
#define ACCELOPT_VIRTKEY	0x02000000
#define ACCELOPT_NOINVERT	0x04000000
#define ACCELOPT_ALT		0x08000000
#define ACCELOPT_SHIFT		0x10000000
#define ACCELOPT_CONTROL	0x20000000
#define ACCELOPT_ALL		0xFF000000

/*-----------------------------------------------------------------*\
* Global error codes.
\*-----------------------------------------------------------------*/
#define ERR_NONE      0
#define ERR_CMDLINE   1
#define ERR_NOOPEN    2
#define ERR_BADWRITE  3
#define ERR_BADRC     4
#define ERR_BADPARAMS 5

/*-----------------------------------------------------------------*\
* The width of PM dlg boxes borders, included in dlg box size.
\*-----------------------------------------------------------------*/
#define PMDLGBORDER   4

/*-----------------------------------------------------------------*\
* The width of PM borders, included in entry field sizes
\*-----------------------------------------------------------------*/
#define cxPMBORDER  2
#define cyPMBORDER  2

/*---------------------------------------------------------------------*\
* Type definitions
\*---------------------------------------------------------------------*/

typedef char	 *SZ;
typedef unsigned  EC;

/*------------------------------------------------------------*\
| The token structure.	This holds most of the default
| information, with some twisted mappings.  The fields are:
|
| wTok	    An int identifier of the token type.
| rgchId    The resource identifier, or menu item command.
| rgchText  The text for the resource, or the whole statement.
| lFlags    Menu, accelerator, load, or memory option flags.
| sxt	    Optional single line resource items.
| uxt	    Optional user-defined resource items.
| dxt	    Optional dialog definition items.
| cxt	    Optional control definition items.
|
\*------------------------------------------------------------*/
typedef struct
  {
  char	rgchFileName[MAX_PARAM];
  } SXT;

typedef struct
  {
  char	rgchFileName[MAX_PARAM];
  } UXT;

typedef struct
  {
  int	x;
  int	y;
  int	cx;
  int	cy;
  char	rgchStyle[MAX_PARAM];
  char	rgchFrame[MAX_PARAM];
  } DXT;

typedef struct
  {
  int	x;
  int	y;
  int	cx;
  int	cy;
  char	rgchClass[MAX_PARAM];
  char	rgchStyle[MAX_PARAM];
  } CXT;

typedef struct
  {
  int	id;
  } MXT;

typedef struct
  {
  int	wTok;
  char	rgchId[MAX_PARAM];
  char	rgchText[MAX_PARAM];
  long	lFlags;
  union
    {
    DXT dxt;
    SXT sxt;
    UXT uxt;
    CXT cxt;
    MXT mxt;
    }	xt;
  } TOK, *PTOK;

typedef struct
  {
  char *szKey;
  char *szValue;
  } SZTRANS;

/*---------------------------------------------------------------------*\
* Variable declarations
\*---------------------------------------------------------------------*/

unsigned  cGLines;

/*--------------------------------------------------------------------*\
| The global error messages.
\*--------------------------------------------------------------------*/
SZ  rgszGError[] =  {
		    "win2pmrc completed the conversion of %s to %s.\n",
		    "Usage:  WIN2PMRC winfile pmfile.\n",
		    "Could not open file:  %s.\n",
		    "Could not write to file:  %s.\n",
		    "Bad rc file:  %s, line %d.\n",
		    "Dialog parameters too long: %s. \n"
		    };

/*--------------------------------------------------------------------*\
| Some work buffers used to read from the Windows rc file.
\*--------------------------------------------------------------------*/
char rgchWork[MAX_BUFFER];

/*-----------------------------------------------------------------*\
* Some structures to use in parsing dialog boxes.
\*-----------------------------------------------------------------*/
SZTRANS rgsztG[] =  {
		    { "\"button\"",	"WC_BUTTON" },
		    { "\"static\"",	"WC_STATIC" },
		    { "\"listbox\"",	"WC_LISTBOX" },
		    { "\"scrollbar\"",	"WC_SCROLLBAR" },
		    { "\"edit\"",	"WC_ENTRYFIELD" },
		    { "\"combobox\"",	"WC_COMBOBOX" },
		    { "\"VLBClass\"",	"HWC_VLISTBOX" },
		    { "", "" }
		    };
/*-----------------------------------------------------------------*\
* Some strings for use with strtok().
\*-----------------------------------------------------------------*/
SZ  szGWSpace = " \t";
SZ  szGComma =	",";
SZ  szGSep =	" \t,";
SZ  szGSpace =	" ";
SZ  szGClassSep = "| ";

/*--------------------------------------------------------------------------*\
| The strings that represent various Windows rc file resource flags.
\*--------------------------------------------------------------------------*/
SZ  szGWinFlags[] = {
		    "preload",
		    "loadoncall",
		    "fixed",
		    "moveable",
		    "discardable",
		    "break",
		    "checked",
		    "inactive",
		    "grayed",
		    "help",
		    "ascii",
		    "virtkey",
		    "noinvert",
		    "alt",
		    "shift",
		    "control",
		    ""
		    };

SZ  szGPMFlags[] = {
		    "PRELOAD",
		    "LOADONCALL",
		    "FIXED",
		    "MOVEABLE",
		    "DISCARDABLE",
		    "MIS_BREAK",
		    "MIA_CHECKED",
		    "MIA_DISABLED",
		    "0",
		    "MIS_HELP",
		    "CHAR",
		    "VIRTUALKEY",
		    "0",
		    "ALT",
		    "SHIFT",
		    "CONTROL",
		    ""
		    };

long  rglGFlags[] = {
		    LOADOPT_PRELOAD,
		    LOADOPT_LOADONCALL,
		    MEMOPT_FIXED,
		    MEMOPT_MOVEABLE,
		    MEMOPT_DISCARDABLE,
		    MENUOPT_BREAK,
		    MENUOPT_CHECKED,
		    MENUOPT_INACTIVE,
		    MENUOPT_GRAYED,
		    MENUOPT_HELP,
		    ACCELOPT_ASCII,
		    ACCELOPT_VIRTKEY,
		    ACCELOPT_NOINVERT,
		    ACCELOPT_ALT,
		    ACCELOPT_SHIFT,
		    ACCELOPT_CONTROL
		    };

/*--------------------------------------------------------------------------*\
| The strings that represent various interesting tokens in a Windows rc file.
\*--------------------------------------------------------------------------*/
SZ  rgszGTokens[] = {
		    "",
		    "menu",
		    "dialog",
		    "bitmap",
		    "accelerators",
		    "icon",
		    "stringtable",
		    "cursor",
		    "begin",
		    "end",
		    "{",
		    "}",
		    "caption",
		    "style",
		    "control",
		    "menuitem",
		    "popup",
		    "!!!Accel Item",
		    "font",
		    "separator"
		    };

/*--------------------------------------------------------------------*\
| Strings for the output of the tokens
\*--------------------------------------------------------------------*/
SZ rgszGOutput[] =  {
		    "%s\n",
		    "MENU %s %s\n",
		    "DLGTEMPLATE %s %s\nBEGIN\n"
		      "DIALOG %s, %s, %d, %d, %d, %d, %s, %s\nBEGIN\n",
		    "BITMAP %s %s %s\n",
		    "ACCELTABLE %s %s\n",
		    "ICON %s %s %s\n",
		    "STRINGTABLE %s\n",
		    "POINTER %s %s %s\n",
		    "BEGIN\n",
		    "END\n",
		    "BEGIN\n",
		    "END\n",
		    "",
		    "",
		    "CONTROL %s, %s, %d, %d, %d, %d, %s, %s\n",
		    "MENUITEM %s, %s, MIS_TEXT | %s\n",
		    "SUBMENU %s, SM_BASE + %d, MIS_TEXT\n",
		    "%s, %s %s\n",
		    "!!! Can't print font\n",
		    "MENUITEM SEPARATOR\n"
		    };

/*--------------------------------------------------------------------*\
| Identifiers for the various token strings.
\*--------------------------------------------------------------------*/
#define TOK_NONE	  0
#define TOK_MENU	  1
#define TOK_DIALOG	  2
#define TOK_BITMAP	  3
#define TOK_ACCEL	  4
#define TOK_ICON	  5
#define TOK_STRINGS	  6
#define TOK_CURSOR	  7
#define TOK_BEGIN	  8
#define TOK_END 	  9
#define TOK_OPENBRACE	  10
#define TOK_CLOSEBRACE	  11
#define TOK_CAPTION	  12
#define TOK_STYLE	  13
#define TOK_CONTROL	  14
#define TOK_MENUITEM	  15
#define TOK_POPUP	  16
#define TOK_ACCELITEM	  17
#define TOK_FONT	  18
#define TOK_MENUSEPARATOR 19

#define TOK_MAX ((sizeof(rgszGTokens))/(sizeof(rgszGTokens[0])))

/*----------------------------------------------------------------------*\
* An array of strings for Windows window styles that are PM FCF flags.
\*----------------------------------------------------------------------*/
SZ  rgszGFrameStyles[] = {
			"WS_SYSMENU",
			"WS_BORDER",
			"WS_DLGFRAME",
			"WS_CAPTION",
			"WS_VSCROLL",
			"WS_HSCROLL",
			"WS_THICKFRAME",
			"WS_MINIMIZEBUTTON",
			"WS_MAXIMIZEBUTTON",
			""
			};

/*----------------------------------------------------------------------*\
* A table to change strange control styles to suitable control styles.
\*----------------------------------------------------------------------*/
SZTRANS  rgsztGBadCntlStyles[] =  {
				  "WS_CHILD", "0",
				  "WS_SYSMENU", "0",
				  "WS_BORDER", "0",
				  "WS_DLGFRAME", "0",
				  "WS_CAPTION", "0",
				  "WS_VSCROLL", "0",
				  "WS_HSCROLL", "0",
				  "WS_THICKFRAME", "0",
				  "WS_MINIMIZEBUTTON", "0",
				  "WS_MAXIMIZEBUTTON", "0",
				  "", ""
				  };

/*----------------------------------------------------------------------*\
* A table to change strange control styles to suitable Listbox styles.
\*----------------------------------------------------------------------*/
SZTRANS  rgsztGBadLBStyles[] =	{
				"WS_CHILD", "0",
				"WS_SYSMENU", "0",
				"WS_BORDER", "0",
				"WS_DLGFRAME", "0",
				"WS_CAPTION", "0",
				"WS_VSCROLL", "0",
				"WS_HSCROLL", "LS_HORZSCROLL",
				"WS_THICKFRAME", "0",
				"WS_MINIMIZEBUTTON", "0",
				"WS_MAXIMIZEBUTTON", "0",
				"", ""
				};

/*----------------------------------------------------------------------*\
* A table to change strange control styles to suitable VirtualLB styles.
\*----------------------------------------------------------------------*/
SZTRANS  rgsztGBadVLBStyles[] = {
				"WS_CHILD", "0",
				"WS_SYSMENU", "0",
				"WS_CAPTION", "0",
				"WS_MINIMIZEBUTTON", "0",
				"WS_MAXIMIZEBUTTON", "0",
				"", ""
				};

/*--------------------------------------------------------------------------*\
* A table to change strange control styles to suitable WC_ENTRYFIELD styles.
\*--------------------------------------------------------------------------*/
SZTRANS  rgsztGBadEFStyles[] =	{
				"WS_CHILD", "0",
				"WS_SYSMENU", "0",
				"WS_BORDER", "ES_MARGIN",
				"WS_DLGFRAME", "0",
				"WS_CAPTION", "0",
				"WS_VSCROLL", "0",
				"WS_HSCROLL", "0",
				"WS_THICKFRAME", "0",
				"WS_MINIMIZEBUTTON", "0",
				"WS_MAXIMIZEBUTTON", "0",
				"", ""
				};

/*----------------------------------------------------------------------*\
* A table to change strange control styles to suitable WC_MLE styles.
\*----------------------------------------------------------------------*/
SZTRANS  rgsztGBadMLEStyles[] = {
				"WS_CHILD", "0",
				"WS_SYSMENU", "0",
				"WS_BORDER", "MLS_BORDER",
				"WS_DLGFRAME", "0",
				"WS_CAPTION", "0",
				"WS_VSCROLL", "MLS_VSCROLL",
				"WS_HSCROLL", "MLS_HSCROLL",
				"WS_THICKFRAME", "0",
				"WS_MINIMIZEBUTTON", "0",
				"WS_MAXIMIZEBUTTON", "0",
				"ES_MULTILINE", "MLS_WORDWRAP",
				"", ""
				};

/*----------------------------------------------------------------------*\
* A table to change strange window styles to suitable dialog styles.
\*----------------------------------------------------------------------*/
SZTRANS  rgsztGBadDlgStyles[] =  {
				  "WS_POPUP", "WS_SAVEBITS",
				  "", ""
				  };

/*-----------------------------------------------------------------*\
* Prototypes for functions used in this file.
\*-----------------------------------------------------------------*/
int main( int argc, SZ argv[] );

int   CchReadLn( FILE *pf, SZ szBuffer, int cch );
EC    EcFindToken( SZ szLine, PTOK ptok );
EC    EcOutputAccel( FILE *pfInput, FILE *pfOutput, PTOK ptok );
EC    EcOutputDialog( FILE *pfInput, FILE *pfOutput, PTOK ptok );
EC    EcOutputMenu( FILE *pfInput, FILE *pfOutput, PTOK ptok );
EC    EcOutputPopup( FILE *pfInput, FILE *pfOutput, PTOK ptok );
EC    EcOutputStrings( FILE *pfInput, FILE *pfOutput, PTOK ptok );
EC    EcPrintTok( FILE *pfOutput, PTOK ptok );
EC    EcTranslateFile( FILE *pfWin, FILE *pfPM );
EC    EcTranslateLine( SZ szLine, FILE *pfIn, FILE *pfOut );
int   FAddFlag( long *rlFlags, SZ sz );
int   FFrameStyle( SZ sz );
int   FSetAccelOptions( char *pchBuffer, unsigned cch, long lFlags );
int   FSetMemLoadOptions( char *pchBuffer, unsigned cch, long lFlags );
int   FSetMenuOptions( char *pchBuffer, unsigned cch, long lFlags );
int   FSetOptions( char *pchBuffer, unsigned cch, long lFlags, char cSep,
		   char cBlank );
int   FTransformClass( char *pchBuffer, unsigned cch );
int   ISz( SZ *psz, SZ szTest );
int   ISzt( SZTRANS *pszt, SZ szTest );
char *PchFindEndTok( SZ szline );
char *PchFindFirstTok( SZ szLine );
char *PchFindNextTok( SZ szLine );
char *PchReadString( SZ szLine, char *pchBuffer, unsigned cch );
void  VFilterControlStyles( SZ szStyle, SZ szClass );
void  VParseDialogStyle( SZ sz, PTOK ptok );
void  VUpdateMnemonics( SZ sz );

/***************************************************************************
 *
 -  Name	main
 -
 *  Purpose	You've got to have this; it's a C program.
 *
 *  Arguments	Uses argc and argv.  Should these be renamed Hungarian?
 *
 *  Returns	0 if successful, else a variety of error codes.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

int main( int argc, SZ argv[] )
  {
  FILE *pfWin;
  FILE *pfPM;
  EC	ec = 0;
  int	iBadFile;

  if (argc != 3)
    ec = ERR_CMDLINE;

  if (!ec)
    {
    pfWin = fopen( argv[1], "rt" );
    if (!pfWin)
      {
      ec = ERR_NOOPEN;
      iBadFile = 1;
      }
    }

  if (!ec)
    {
    pfPM = fopen( argv[2], "wt" );
    if (!pfPM)
      {
      ec = ERR_NOOPEN;
      iBadFile = 2;
      }
    }

  cGLines = 0;

  if (!ec)
    ec = EcTranslateFile( pfWin, pfPM );

  switch (ec)
    {
    case ERR_NONE:
      printf( rgszGError[ec], argv[1], argv[2] );
      break;

    case ERR_CMDLINE:
      printf( rgszGError[ec] );
      break;

    case ERR_NOOPEN:
      printf( rgszGError[ec], argv[iBadFile] );
      break;

    case ERR_BADWRITE:
      printf( rgszGError[ec], argv[2] );
      break;

    case ERR_BADRC:
      printf( rgszGError[ec], argv[1], cGLines );
      break;

    case ERR_BADPARAMS:
      printf( rgszGError[ec], argv[1] );
      break;
    }

  if (pfWin)
    fclose( pfWin );
  if (pfPM)
    fclose( pfPM );

  return ec;
  }

/***************************************************************************
 *
 -  Name	CchReadLn
 -
 *  Purpose	Reads a line from the file into the buffer.  Reads the '\n'
 *		from the line, but the line is '\0' terminated in the buffer.
 *
 *  Arguments	pf	  The file to read from.
 *		szBuffer The buffer to read into.
 *		cch	  The length of the buffer.
 *
 *  Returns     The length of the line, not counting the terminator.
 *              -1 indicates an error or the end of the input file.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

int CchReadLn( FILE *pf, SZ szBuffer, int cch )
  {
  int         wChar;
  int         ich = 0;
  char       *pch;
  static int  fMultiLine = 0;
  char       *pchBegCom;

  while ((wChar = fgetc( pf )) != EOF && wChar != '\n')
    {
    if (ich < cch)
      szBuffer[ich++] = (char)wChar;
    else
      return -1;
    }

  if (wChar == EOF && !ich)
    return -1;

  if (ich < cch)
    szBuffer[ich] = '\0';
  else
    return -1;

  /*--------------------------------------------------------*\
  | Remove any comments from this line.
  \*--------------------------------------------------------*/
  pch = pchBegCom = szBuffer;
  while (*pch != '\0')
    {
    if (fMultiLine)
      {
      if (*pch == '*' && *(pch + 1) == '/')
	{
	strcpy( pchBegCom, pch + 2 );
	pch = szBuffer - 1;
	fMultiLine = 0;
	}
      }
    else
      {
      if (*pch == '/' && *(pch + 1) == '/')
	{
	*pch = '\0';
	ich = pch - szBuffer;
	break;
	}
      if (*pch == '/' && *(pch + 1) == '*')
	{
	pchBegCom = pch;
	fMultiLine = 1;
	pch++;
	}
      }
    pch++;

    }
  if (fMultiLine)
    {
    *pchBegCom = '\0';
    ich = pchBegCom - szBuffer;
    }

  cGLines++;

  return ich;
  }

/***************************************************************************
 *
 -  Name	EcFindToken
 -
 *  Purpose	parses the line and determines what type it is.  This is
 *		not a complete tokenizer.
 *
 *  Arguments	szLine	The line from the windows script file.
 *		ptok	The token structure to be initialized.
 *
 *  Returns	An error code, or 0 if successful.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

EC  EcFindToken( SZ szLine, PTOK ptok )
  {
  SZ	szEnd;
  int	isz;
  int	wTok = TOK_MAX;
  SZ	sz = szLine;

  sz = PchFindFirstTok( sz );

  /*-----------------------------------------------------------------*\
  * sz points to the first token, and we can eliminate some contenders
  \*-----------------------------------------------------------------*/
  if (!sz || *sz == '#' || *sz == '/' || *sz == '\\' || *sz == '\0')
    {
    ptok->wTok = TOK_NONE;
    strncpy( ptok->rgchText, szLine, MAX_PARAM );
    ptok->rgchText[MAX_PARAM] = '\0';
    return 0;
    }

  szEnd = PchFindEndTok( sz );
  for (isz = 0; isz < TOK_MAX; isz++)
    {
    if (!strnicmp( sz, rgszGTokens[isz], szEnd - sz ))
      {
      wTok = isz;
      break;
      }
    }

  switch (wTok)
    {
    case TOK_BEGIN:
    case TOK_OPENBRACE:
    case TOK_END:
    case TOK_CLOSEBRACE:
      strcpy( ptok->rgchText, szLine );
      break;

    case TOK_CAPTION:
      sz = PchFindNextTok( sz );
      strcpy( ptok->rgchText, sz );
      break;

    case TOK_STYLE:
      sz = PchFindNextTok( sz );
      /*-----------------------------------------------------------------*\
      * Parse out PM style and FCF flags.
      \*-----------------------------------------------------------------*/
      VParseDialogStyle( sz, ptok );
      break;

    case TOK_CONTROL:
      sz = PchFindNextTok( sz );
      sz = PchReadString( sz, ptok->rgchText, MAX_PARAM );
      sz = strtok( sz, szGComma );
      if (sz)
	strcpy( ptok->rgchId, sz );
      sz = strtok( NULL, szGComma );
      if (sz)
	strcpy( ptok->xt.cxt.rgchClass, sz );
      sz = strtok( NULL, szGComma );
      if (sz)
	strcpy( ptok->xt.cxt.rgchStyle, sz );
      sz = strtok( NULL, szGComma );
      if (sz)
	ptok->xt.cxt.x = atoi( sz );
      sz = strtok( NULL, szGComma );
      if (sz)
	ptok->xt.cxt.y = atoi( sz );
      sz = strtok( NULL, szGComma );
      if (sz)
	ptok->xt.cxt.cx = atoi( sz );
      sz = strtok( NULL, szGComma );
      if (sz)
	ptok->xt.cxt.cy = atoi( sz );
      if (!sz)
	return ERR_BADRC;
      if (!FTransformClass( ptok->xt.cxt.rgchClass, MAX_PARAM ))
	return ERR_BADRC;
      VUpdateMnemonics( ptok->rgchText );
      VFilterControlStyles( ptok->xt.cxt.rgchStyle, ptok->xt.cxt.rgchClass );
      break;

    case TOK_MENUITEM:
      sz = PchFindNextTok( sz );
      sz = PchReadString( sz, ptok->rgchText, MAX_PARAM );
      if (!stricmp( ptok->rgchText, rgszGTokens[TOK_MENUSEPARATOR] ))
	{
	wTok = TOK_MENUSEPARATOR;
	break;
	}
      VUpdateMnemonics( ptok->rgchText );
      if (!sz)
	break;
      sz = strtok( sz, szGSep );
      /*-----------------------------------------------------------------*\
      * Special case:  MF_SEPARATOR flag.
      \*-----------------------------------------------------------------*/
      if (!stricmp( sz, "MF_SEPARATOR" ))
	{
	wTok = TOK_MENUSEPARATOR;
	break;
	}
      strcpy( ptok->rgchId, sz );
      ptok->lFlags = 0;
      while (sz = strtok( NULL, szGSep ))
	FAddFlag( &ptok->lFlags, sz );
      break;

    case TOK_POPUP:
      sz = PchFindNextTok( sz );
      sz = PchReadString( sz, ptok->rgchText, MAX_PARAM );
      VUpdateMnemonics( ptok->rgchText );
      ptok->lFlags = 0;
      while (sz = strtok( NULL, szGSep ))
	FAddFlag( &ptok->lFlags, sz );
      break;

    case TOK_STRINGS:
      sz = strtok( szLine, szGSep );
      while (sz = strtok( NULL, szGSep ))
	FAddFlag( &ptok->lFlags, sz );
      break;

    case TOK_MAX:
      strncpy( ptok->rgchId, sz, szEnd - sz );
      ptok->rgchId[szEnd - sz + 1] = 0;
      sz = PchFindNextTok( szEnd );

      /*-----------------------------------------------------------------*\
      * sz points to the second token.
      \*-----------------------------------------------------------------*/
      szEnd = PchFindEndTok( sz );
      for (isz = 0; isz < TOK_MAX; isz++)
	{
	if (!strnicmp( sz, rgszGTokens[isz], szEnd - sz ))
	  {
	  wTok = isz;
	  break;
	  }
	}
      switch (wTok)
	{
	case TOK_MAX:
	  wTok = TOK_NONE;
	  strncpy( ptok->rgchText, szLine, MAX_PARAM );
	  ptok->rgchText[MAX_PARAM] = '\0';
	  break;

	case TOK_BITMAP:
	case TOK_ICON:
	case TOK_CURSOR:
	  sz = strtok( szLine, szGSep );
	  strcpy( ptok->rgchId, sz );
	  sz = strtok( NULL, szGSep );
	  ptok->lFlags = 0;
	  while ((sz = strtok( NULL, szGSep)) &&
		 FAddFlag( &ptok->lFlags, sz ))
	    ;
	  if (sz)
	    strcpy( ptok->xt.sxt.rgchFileName, sz );
	  break;

	case TOK_MENU:
	  sz = strtok( szLine, szGSep );
	  strcpy( ptok->rgchId, sz );
	  sz = strtok( NULL, szGSep );
	  ptok->lFlags = 0;
	  while ((sz = strtok( NULL, szGSep)))
	    FAddFlag( &ptok->lFlags, sz );
	  break;

	case TOK_ACCEL:
	  sz = strtok( szLine, szGSep );
	  strcpy( ptok->rgchId, sz );
	  ptok->lFlags = 0;
	  break;

	case TOK_DIALOG:
	  sz = strtok( szLine, szGSep );
	  strcpy( ptok->rgchId, sz );
	  sz = strtok( NULL, szGSep );
	  ptok->lFlags = 0;
	  while ((sz = strtok( NULL, szGSep)) &&
		 FAddFlag( &ptok->lFlags, sz ))
	    ;
	  if (sz)
	    {
	    ptok->xt.dxt.x = atoi( sz );
	    sz = strtok( NULL, szGSep );
	    }
	  if (sz)
	    {
	    ptok->xt.dxt.y = atoi( sz );
	    sz = strtok( NULL, szGSep );
	    }
	  if (sz)
	    {
	    ptok->xt.dxt.cx = atoi( sz );
	    sz = strtok( NULL, szGSep );
	    }
	  if (sz)
	    {
	    ptok->xt.dxt.cy = atoi( sz );
	    }
	  if (!sz)
	    return ERR_BADRC;
	  break;
	}
      break;
    }

  ptok->wTok = wTok;
  return ERR_NONE;
  }

/***************************************************************************
 *
 -  Name	EcOutputAccel
 -
 *  Purpose	Prints the token to the output file.
 *
 *  Arguments	pfInput   The input (Windows) file.
 *		pfOutput  The output (PM) file.
 *		ptok	  The accel table token.
 *
 *  Returns	0 if successful, else some kind of error code.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

EC EcOutputAccel( FILE *pfInput, FILE *pfOutput, PTOK ptok )
  {
  EC  ec;
  SZ  sz;

  ec = EcPrintTok( pfOutput, ptok );
  if (ec)
    return ec;

  /*-----------------------------------------------------------------*\
  * Find the BEGIN token
  \*-----------------------------------------------------------------*/
  do
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    ec = EcPrintTok( pfOutput, ptok );
    if (ec)
      return ec;
    } while (ptok->wTok != TOK_BEGIN && ptok->wTok != TOK_OPENBRACE);

  while (ptok->wTok != TOK_END && ptok->wTok != TOK_CLOSEBRACE)
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    if (ptok->wTok == TOK_NONE)
      {
      /*-----------------------------------------------------------------*\
      * Process accelerator items.
      \*-----------------------------------------------------------------*/
      sz = strtok( rgchWork, szGComma );
      if (sz)
	{
	strcpy( ptok->rgchText, sz );
	}
      sz = strtok( NULL, szGComma );
      if (sz)
	{
	strcpy( ptok->rgchId, sz );
	ptok->wTok = TOK_ACCELITEM;
	ptok->lFlags = 0;
	while ((sz = strtok( NULL, " ," )))
	  FAddFlag( &ptok->lFlags, sz );
	}
      }
    ec = EcPrintTok( pfOutput, ptok );
    if (ec)
      return ec;
    }

  return ERR_NONE;
  }

/***************************************************************************
 *
 -  Name	EcOutputDialog
 -
 *  Purpose	Prints the dialog definition to the output file.
 *
 *  Arguments	pfInput   The input (Windows) file.
 *		pfOutput  The output (PM) file.
 *		ptok	  The dialog token.
 *
 *  Returns	0 if successful, else some kind of error code.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

EC EcOutputDialog( FILE *pfInput, FILE *pfOutput, PTOK ptok )
  {
  EC	      ec;
  static TOK  tokDialog;
  int	      cyDialog;

  tokDialog = *ptok;

  strcpy( tokDialog.xt.dxt.rgchStyle, "");
  strcpy( tokDialog.rgchText, "\"\"");

  /*-----------------------------------------------------------------*\
  * Find the BEGIN token
  \*-----------------------------------------------------------------*/
  do
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    switch (ptok->wTok)
      {
      case TOK_CAPTION:
	strcpy( tokDialog.rgchText, ptok->rgchText );
	break;

      case TOK_STYLE:
	strcpy( tokDialog.xt.dxt.rgchStyle, ptok->xt.dxt.rgchStyle );
	strcpy( tokDialog.xt.dxt.rgchFrame, ptok->xt.dxt.rgchFrame );
	break;

      case TOK_NONE:
	ec = EcPrintTok( pfOutput, ptok );
	if (ec)
	  return ec;
	break;
      }
    } while (ptok->wTok != TOK_BEGIN && ptok->wTok != TOK_OPENBRACE);

  tokDialog.xt.dxt.y = 200 - (tokDialog.xt.dxt.cy + tokDialog.xt.dxt.y);
#ifdef GROWX
  tokDialog.xt.dxt.cx *= 5;
  tokDialog.xt.dxt.cx /= 4;
#endif
  tokDialog.xt.dxt.cx += 2*PMDLGBORDER;
  cyDialog = tokDialog.xt.dxt.cy;
  ec = EcPrintTok( pfOutput, &tokDialog );
  if (ec)
    return ec;

  while (ptok->wTok != TOK_END && ptok->wTok != TOK_CLOSEBRACE)
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    if (ptok->wTok == TOK_CONTROL) {
      ptok->xt.cxt.y = cyDialog - (ptok->xt.cxt.y + ptok->xt.cxt.cy);
#ifdef GROWX
      ptok->xt.cxt.cx *= 5;
      ptok->xt.cxt.cx /= 4;
      ptok->xt.cxt.x *= 5;
      ptok->xt.cxt.x /= 4;
#endif
      ptok->xt.cxt.x += PMDLGBORDER;

      /*-----------------------------------------------------------------*\
      * Special case for edit boxes with borders
      \*-----------------------------------------------------------------*/
      if (!strcmp( ptok->xt.cxt.rgchClass, "WC_ENTRYFIELD" ))
	/*-----------------------------------------------------------------*\
	* Assume there are borders.
	\*-----------------------------------------------------------------*/
	{
	ptok->xt.cxt.x += cxPMBORDER - 1;
	ptok->xt.cxt.cx -= 2*cxPMBORDER;
	ptok->xt.cxt.y += cyPMBORDER;
	ptok->xt.cxt.cy -= 2*cyPMBORDER;
	}
      }
    ec = EcPrintTok( pfOutput, ptok );
    if (ec)
      return ec;
    }
  ec = EcPrintTok( pfOutput, ptok );

  return ERR_NONE;
  }

/***************************************************************************
 *
 -  Name	EcOutputMenu
 -
 *  Purpose	Prints the menu definition to the output file.
 *
 *  Arguments	pfInput   The input (Windows) file.
 *		pfOutput  The output (PM) file.
 *		ptok	  The menu token.
 *
 *  Returns	0 if successful, else some kind of error code.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

EC EcOutputMenu( FILE *pfInput, FILE *pfOutput, PTOK ptok )
  {
  EC  ec;

  ec = EcPrintTok( pfOutput, ptok );
  if (ec)
    return ec;

  /*-----------------------------------------------------------------*\
  * Find the BEGIN token
  \*-----------------------------------------------------------------*/
  do
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    ec = EcPrintTok( pfOutput, ptok );
    if (ec)
      return ec;
    } while (ptok->wTok != TOK_BEGIN && ptok->wTok != TOK_OPENBRACE);

  while (ptok->wTok != TOK_END && ptok->wTok != TOK_CLOSEBRACE)
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    if (ptok->wTok == TOK_POPUP)
      {
      ec = EcOutputPopup( pfInput, pfOutput, ptok );
      /*-----------------------------------------------------------------*\
      * We can't quit now.
      \*-----------------------------------------------------------------*/
      ptok->wTok = TOK_NONE;
      }
    else
      ec = EcPrintTok( pfOutput, ptok );
    if (ec)
      return ec;
    }

  return ERR_NONE;
  }

/***************************************************************************
 *
 -  Name	EcOutputPopup
 -
 *  Purpose	Prints the menu definition to the output file.
 *
 *  Arguments	pfInput   The input (Windows) file.
 *		pfOutput  The output (PM) file.
 *		ptok	  The menu token.
 *
 *  Returns	0 if successful, else some kind of error code.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

EC EcOutputPopup( FILE *pfInput, FILE *pfOutput, PTOK ptok )
  {
  EC	      ec;
  static int  idPopup = 0;

  ptok->xt.mxt.id = idPopup++;
  ec = EcPrintTok( pfOutput, ptok );
  if (ec)
    return ec;

  /*-----------------------------------------------------------------*\
  * Find the BEGIN token
  \*-----------------------------------------------------------------*/
  do
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    ec = EcPrintTok( pfOutput, ptok );
    if (ec)
      return ec;
    } while (ptok->wTok != TOK_BEGIN && ptok->wTok != TOK_OPENBRACE);

  while (ptok->wTok != TOK_END && ptok->wTok != TOK_CLOSEBRACE)
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    ec = EcPrintTok( pfOutput, ptok );
    if (ec)
      return ec;
    }

  return ERR_NONE;
  }

/***************************************************************************
 *
 -  Name	EcOutputStrings
 -
 *  Purpose	Prints the string table to the output file.
 *
 *  Arguments	pfInput   The input (Windows) file.
 *		pfOutput  The output (PM) file.
 *		ptok	  The stringtable token.
 *
 *  Returns	0 if successful, else some kind of error code.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

EC EcOutputStrings( FILE *pfInput, FILE *pfOutput, PTOK ptok )
  {
  EC  ec;

  ec = EcPrintTok( pfOutput, ptok );
  if (ec)
    return ec;

  /*-----------------------------------------------------------------*\
  * Find the BEGIN token
  \*-----------------------------------------------------------------*/
  do
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    ec = EcPrintTok( pfOutput, ptok );
    if (ec)
      return ec;
    } while (ptok->wTok != TOK_BEGIN && ptok->wTok != TOK_OPENBRACE);

  while (ptok->wTok != TOK_END && ptok->wTok != TOK_CLOSEBRACE)
    {
    if (CchReadLn( pfInput, rgchWork, MAX_BUFFER ) < 0)
      return ERR_BADRC;
    ec = EcFindToken( rgchWork, ptok );
    if (ec)
      return ec;
    VUpdateMnemonics( ptok->rgchText );
    ec = EcPrintTok( pfOutput, ptok );
    if (ec)
      return ec;
    }

  return ERR_NONE;
  }

/***************************************************************************
 *
 -  Name	EcPrintTok
 -
 *  Purpose	Prints the token to the output file.
 *
 *  Arguments	pfOutput  The output (PM) file.
 *		ptok	  The token to print.
 *
 *  Returns	0 if successful, else some kind of error code.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

EC EcPrintTok( FILE *pfOutput, PTOK ptok )
  {
  char	rgchOptions[MAX_PARAM];

  switch (ptok->wTok)
    {
    case TOK_NONE:
      if (fprintf( pfOutput, rgszGOutput[ptok->wTok], ptok->rgchText ) < 0)
	return ERR_BADWRITE;
      break;

    case TOK_BEGIN:
    case TOK_END:
    case TOK_OPENBRACE:
    case TOK_CLOSEBRACE:
    case TOK_FONT:
      if (fprintf( pfOutput, rgszGOutput[ptok->wTok] ) < 0)
	return ERR_BADWRITE;
      break;

    case TOK_CAPTION:
    case TOK_STYLE:
      return ERR_BADRC;

    case TOK_CONTROL:
      if (fprintf( pfOutput, rgszGOutput[ptok->wTok],
		   ptok->rgchText, ptok->rgchId,
		   ptok->xt.cxt.x, ptok->xt.cxt.y,
		   ptok->xt.cxt.cx, ptok->xt.cxt.cy,
		   ptok->xt.cxt.rgchClass, ptok->xt.cxt.rgchStyle ) < 0)
	return ERR_BADWRITE;
      break;

    case TOK_DIALOG:
      if (FSetMemLoadOptions( rgchOptions, MAX_PARAM, ptok->lFlags ))
	{
	if (fprintf( pfOutput, rgszGOutput[ptok->wTok],
		     ptok->rgchId, rgchOptions,
		     ptok->rgchText, ptok->rgchId,
		     ptok->xt.dxt.x, ptok->xt.dxt.y,
		     ptok->xt.dxt.cx, ptok->xt.dxt.cy,
		     ptok->xt.dxt.rgchStyle, ptok->xt.dxt.rgchFrame ) < 0)
	  return ERR_BADWRITE;
	}
      break;

    case TOK_BITMAP:
    case TOK_ICON:
    case TOK_CURSOR:
      if (FSetMemLoadOptions( rgchOptions, MAX_PARAM, ptok->lFlags ))
	{
	if (fprintf( pfOutput, rgszGOutput[ptok->wTok],
		     ptok->rgchId, rgchOptions,
		     ptok->xt.sxt.rgchFileName ) < 0)
	  return ERR_BADWRITE;
	}
      break;

    case TOK_MENU:
      if (FSetMemLoadOptions( rgchOptions, MAX_PARAM, ptok->lFlags ))
	{
	if (fprintf( pfOutput, rgszGOutput[ptok->wTok],
		     ptok->rgchId, rgchOptions ) < 0)
	  return ERR_BADWRITE;
	}
      break;

    case TOK_ACCEL:
      if (FSetMemLoadOptions( rgchOptions, MAX_PARAM, ptok->lFlags ))
	{
	if (fprintf( pfOutput, rgszGOutput[ptok->wTok],
		     ptok->rgchId, rgchOptions ) < 0)
	  return ERR_BADWRITE;
	}
      break;

    case TOK_ACCELITEM:
      if (FSetAccelOptions( rgchOptions, MAX_PARAM, ptok->lFlags ))
	{
	if (fprintf( pfOutput, rgszGOutput[ptok->wTok], ptok->rgchText,
		     ptok->rgchId, rgchOptions ) < 0)
	  return ERR_BADWRITE;
	}
      break;

    case TOK_STRINGS:
      if (FSetMemLoadOptions( rgchOptions, MAX_PARAM, ptok->lFlags ))
	{
	if (fprintf( pfOutput, rgszGOutput[ptok->wTok],
		     rgchOptions ) < 0)
	  return ERR_BADWRITE;
	}
      break;

    case TOK_POPUP:
      if (fprintf( pfOutput, rgszGOutput[ptok->wTok],
		   ptok->rgchText, ptok->xt.mxt.id ) < 0)
	return ERR_BADWRITE;
      break;

    case TOK_MENUITEM:
      if (FSetMenuOptions( rgchOptions, MAX_PARAM, ptok->lFlags ))
	{
	if (fprintf( pfOutput, rgszGOutput[ptok->wTok],
		     ptok->rgchText,
		     ptok->rgchId, rgchOptions ) < 0)
	  return ERR_BADWRITE;
	}
      break;

    case TOK_MENUSEPARATOR:
      if (fprintf( pfOutput, rgszGOutput[ptok->wTok] ) < 0)
	return ERR_BADWRITE;
      break;

    }
  return ERR_NONE;
  }

/***************************************************************************
 *
 -  Name	EcTranslateFile
 -
 *  Purpose	Translates the windows resource script into a PM script.
 *
 *  Arguments	pfWin	A readable file with the source (Windows) script.
 *		pfPM	A writable (empty) file for the translated (PM)
 *			script.
 *
 *  Returns	0 if successful, else some kind of error code.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

EC  EcTranslateFile( FILE *pfWin, FILE *pfPM )
  {
  EC  ec = 0;

  while (CchReadLn( pfWin, rgchWork, MAX_BUFFER ) != -1)
    {
#if 1
    ec = EcTranslateLine( rgchWork, pfWin, pfPM );
    if (ec)
      break;
#else
    if (fprintf( pfPM, "%s\n", rgchWork ) < 0)
      {
      ec = ERR_BADWRITE;
      break;
      }
#endif
    }

  return ec;
  }

/***************************************************************************
 *
 -  Name	EcTranslateLine
 -
 *  Purpose	Using the Windows resource script line in the buffer,
 *		This computes the PM script equivalent.  For lines that
 *		start multi-line resources, this may read in more lines,
 *		as necessary.
 *
 *  Arguments	szLine
 *		pfInput
 *		pfOutput
 *
 *  Returns	0 if successful, else an error code.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

EC  EcTranslateLine( SZ szLine, FILE *pfInput, FILE *pfOutput )
  {
  EC	ec;
  TOK	tok;

  ec = EcFindToken( szLine, &tok );
  if (ec)
    return ec;

  switch (tok.wTok)
    {
    case TOK_BITMAP:
    case TOK_ICON:
    case TOK_CURSOR:
    case TOK_NONE:
      return EcPrintTok( pfOutput, &tok );

    case TOK_MENU:
      return EcOutputMenu( pfInput, pfOutput, &tok );
      break;

    case TOK_ACCEL:
      return EcOutputAccel( pfInput, pfOutput, &tok );
      break;

    case TOK_STRINGS:
      return EcOutputStrings( pfInput, pfOutput, &tok );
      break;

    case TOK_DIALOG:
      return EcOutputDialog( pfInput, pfOutput, &tok );
      break;

    case TOK_END:
    case TOK_OPENBRACE:
    case TOK_CLOSEBRACE:
    case TOK_BEGIN:
    case TOK_FONT:
    case TOK_CAPTION:
    case TOK_STYLE:
    default:
      return ERR_BADRC;
    }

  return ERR_NONE;
  }

/***************************************************************************
 *
 -  Name	FAddFlag
 -
 *  Purpose	Sets the flag bit for the possible flag word
 *
 *  Arguments	plFlags A pointer to the flag array.
 *		sz	The word that may indicate a flags
 *
 *  Returns	0 if no flag bit was set.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

int FAddFlag( long *plFlags, SZ sz )
  {
  int il;

  il = ISz( szGWinFlags, sz );
  if (il != -1)
    {
    *plFlags |= rglGFlags[il];
    return 1;
    }

  return 0;
  }

/***************************************************************************
 *
 -  Name:	  FFrameStyle
 -
 *  Purpose:	  Determines whether the Windows WS_* style would map to a
 *		  PM FCF_* flag.
 *
 *  Arguments:	  sz  The Windows style, possibly WS_*
 *
 *  Returns:	  1 if the style maps to a FCF flag, else 0.
 *
 *  Globals Used: None
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

int   FFrameStyle( SZ sz )
  {
  return ISz( rgszGFrameStyles, sz ) != -1;
  }

/***************************************************************************
 *
 -  Name:	  FSetAccelOptions
 -
 *  Purpose:	  This is a front end to FSetOptions for accel tables
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

int FSetAccelOptions( char *pchBuffer, unsigned cch, long lFlags )
  {
  /*-----------------------------------------------------------------*\
  * Set up default code type.
  \*-----------------------------------------------------------------*/
  if ((lFlags&ACCELOPT_ASCII) != ACCELOPT_ASCII)
    lFlags |= ACCELOPT_VIRTKEY;

  /*-----------------------------------------------------------------*\
  * Get rid of the PM default NOINVERT option.
  \*-----------------------------------------------------------------*/
  lFlags &= (~ACCELOPT_NOINVERT);

  *pchBuffer = '\0';
  return FSetOptions( pchBuffer, cch, lFlags & ACCELOPT_ALL, ',', ' ' );
  }

/***************************************************************************
 *
 -  Name:	  FSetMemLoadOptions
 -
 *  Purpose:	  This is a front end to FSetOptions for LOADONCALL, etc.
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

int FSetMemLoadOptions( char *pchBuffer, unsigned cch, long lFlags )
  {
  *pchBuffer = '\0';
  return FSetOptions( pchBuffer, cch, lFlags & (MEMOPT_ALL | LOADOPT_ALL ),
		      ' ', ' ');
  }

/***************************************************************************
 *
 -  Name:	  FSetMenuOptions
 -
 *  Purpose:	  This is a front end to FSetOptions for menu flags.
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

int FSetMenuOptions( char *pchBuffer, unsigned cch, long lFlags )
  {
  *pchBuffer = '\0';
  return FSetOptions( pchBuffer, cch, lFlags & MENUOPT_ALL, '|', '0' );
  }

/***************************************************************************
 *
 -  Name	FSetOptions
 -
 *  Purpose	Helper function to print out list of option words.
 *
 *  Arguments	pchBuffer   The buffer for the list.  This contains a valid
 *			    string upon entry.
 *		cch	    Length of buffer
 *		lFlags	    Option flags.
 *		cSep	    Between items in the list
 *		cBlank	    The first character in the list
 *
 *  Returns	0 if not successful.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

int FSetOptions( char *pchBuffer, unsigned cch, long lFlags, char cSep,
		 char cBlank )
  {
  int il;
  char	rgch[2];

  rgch[1] = '\0';

  rgch[0] = cBlank;
  strcat( pchBuffer, rgch );

  rgch[0] = cSep;

  for (il = 0; szGPMFlags[il][0] != '\0'; il++)
    if (lFlags & rglGFlags[il])
      {
      strcat( pchBuffer, rgch);
      strcat( pchBuffer, szGPMFlags[il] );
      }

  return 1;
  }

/***************************************************************************
 *
 -  Name	FTransformClass
 -
 *  Purpose	Changes the Windows control class name to a PM identifier.
 *
 *  Arguments	rgchBuffer  A work buffer.  Originally holds the Windows
 *			    class name.
 *		cch	    The length of the buffer.
 *
 *  Returns
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

int FTransformClass( char *szBuffer, unsigned cch )
  {
  int iszt = 0;
  SZ  sz;

  sz = PchFindFirstTok( szBuffer );

#if 0
  while (strcmp( rgsztG[iszt].szKey, "" ))
    {
    if (!stricmp( rgsztG[iszt].szKey, sz ))
      {
      strcpy( szBuffer, rgsztG[iszt].szValue );
      return 1;
      }
    iszt++;
    }
#else
  iszt = ISzt( rgsztG, sz );
  if (iszt != -1)
    {
    strcpy( szBuffer, rgsztG[iszt].szValue );
    return 1;
    }
#endif

  return 0;
  }

/***************************************************************************
 *
 -  Name:	  ISzt
 -
 *  Purpose:	  Finds the string in the szKey field of the control
 *		  translation table.
 *
 *  Arguments:	  pszt	   A pointer to the first element of the control
 *			  translation table.  The table must end with a NULL
 *			  szKey field.
 *		  szText  The string to match.
 *
 *  Returns:	  -1 if no match found, else the index of the correct entry.
 *
 *  Globals Used: none.
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

int   ISzt( SZTRANS *pszt, SZ szTest )
  {
  int iszt;

  for (iszt = 0; pszt[iszt].szKey[0] != '\0'; iszt++)
    if (!stricmp( pszt[iszt].szKey, szTest ))
      return iszt;

  return -1;
  }

/***************************************************************************
 *
 -  Name:	  ISz
 -
 *  Purpose:	  Finds szTest in the table psz, if possible.  Uses
 *		  case-insensitive comparisons.
 *
 *  Arguments:	  psz	  A pointer to the first string in a table.  The
 *			  table must be terminated with a null string.
 *		  szTest  The string to match in the table.
 *
 *  Returns:	  The location of szTest, in psz, or -1 if not found.
 *
 *  Globals Used: none.
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

int   ISz( SZ *psz, SZ szTest )
  {
  int isz;

  for (isz = 0; psz[isz][0] != '\0'; isz++)
    if (!stricmp( psz[isz], szTest ))
      return isz;

  return -1;
  }


/***************************************************************************
 *
 -  Name	PchFindEndTok
 -
 *  Purpose	Finds the end of the current token.
 *
 *  Arguments	szLine	A pointer to the current token on the line.
 *
 *  Returns	A pointer to the first white space character after the token.
 *
 *  +++
 *
 *  Notes	This is used by PchFindNextTok, and elsewhere.
 *
 ***************************************************************************/

char *PchFindEndTok( SZ szLine )
  {
  char *pch;

  for (pch = szLine; pch && *pch != ' ' && *pch != ',' && *pch != '\0';
       pch++)
    ;

  return pch;
  }

/***************************************************************************
 *
 -  Name	PchFindFirstTok
 -
 *  Purpose	Finds the first token on a line.
 *
 *  Arguments	szLine	A pointer to a line of tokens
 *
 *  Returns	A pointer to the first non-white space character, or 0 if
 *		no such characters in line.
 *
 *  +++
 *
 *  Notes	This is used by PchFindNextTok, and elsewhere.
 *
 ***************************************************************************/

char *PchFindFirstTok( SZ szLine )
  {
  char *pch;

  for (pch = szLine; pch && (*pch == ' ' || *pch == ','); pch++)
    ;

  if (!pch || *pch == '\0')
    return 0;

  return pch;
  }

/***************************************************************************
 *
 -  Name	PchFindNextTok
 -
 *  Purpose	Finds the token after the current one.
 *
 *  Arguments	szLine	A pointer to the beginning of the current token.
 *
 *  Returns	A pointer to the beginning of the next token.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

char *PchFindNextTok( SZ szLine )
  {
  char *pch;

  pch = PchFindEndTok( szLine );

  return PchFindFirstTok( pch );
  }

/***************************************************************************
 *
 -  Name        PchReadString
 -
 *  Purpose     Reads in a possibly quoted strings from the line.
 *
 *  Arguments   szLine    A pointer to the beginning of the current token.
 *              pchBuffer A place to copy the string to.
 *              cch       The length of the buffer.
 *
 *  Returns     A pointer to the beginning of the next token.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

char *PchReadString( SZ szLine, char *pchBuffer, unsigned cch )
  {
  char *pch;
  char *pchBegin;

  pch = PchFindFirstTok( szLine );
  pchBegin = pch;
  if (*pch == '\"')
    {
    do
      {
      pch ++;
      } while (*pch != '\"' && *pch != '\0');
    if (*pch == '\"')
      pch++;
    }
  else
    {
    pch = PchFindEndTok( pchBegin );
    }
  if (pch - pchBegin < (int)cch)
    {
    strncpy( pchBuffer, pchBegin, pch - pchBegin );
    pchBuffer[pch - pchBegin] = '\0';
    }

  return PchFindFirstTok( pch );
  }

/***************************************************************************
 *
 -  Name:	  VFilterConRtrolStyles
 -
 *  Purpose:	  Some styles just aren't appropriate to PM controls.
 *
 *  Arguments:	  sz  The current series of window classes for a control
 *
 *  Returns:	  nothing
 *
 *  Globals Used: rgchWork
 *		  rgsztGBadEFStyles
 *		  rgsztGBadMLEStyles
 *		  rgsztGBadLBStyles
 *		  rgsztGBadCntlStyles
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

void  VFilterControlStyles( SZ szStyles, SZ szClass )
  {
  SZ	      sz;
  int	      iszt;
  SZTRANS  *pszt;
  int	      isz;
  SZ	      rgszTokens[32];

  /*-----------------------------------------------------------------*\
  * We need a table of the styles.
  \*-----------------------------------------------------------------*/
  strcpy( rgchWork, szStyles );
  for (isz = 0; isz < 32; isz++)
    {
    rgszTokens[isz] = strtok( isz ? NULL : rgchWork, " |" );
    if (!rgszTokens[isz])
      break;
    /*-----------------------------------------------------------------*\
    * Special case for multi-line entry fields
    \*-----------------------------------------------------------------*/
    if (!strcmp( rgszTokens[isz], "ES_MULTILINE"))
      strcpy( szClass, "WC_MLE" );
    }

  /*-----------------------------------------------------------------*\
  * Match the control window style with the correct style translation
  * table.
  \*-----------------------------------------------------------------*/
  if (!strcmp( szClass, "WC_ENTRYFIELD" ))
    pszt = rgsztGBadEFStyles;
  else if (!strcmp( szClass, "WC_MLE" ))
    pszt = rgsztGBadMLEStyles;
  else if (!strcmp( szClass, "WC_LISTBOX" ))
    pszt = rgsztGBadLBStyles;
  else if (!strcmp( szClass, "HWC_VLISTBOX" ))
    pszt = rgsztGBadVLBStyles;
  else
    pszt = rgsztGBadCntlStyles;

  /*-----------------------------------------------------------------*\
  * In PM, controls are invisible by default.
  \*-----------------------------------------------------------------*/
  strcpy( szStyles, "WS_VISIBLE" );

  for (isz = 0; rgszTokens[isz]; isz++)
    {
    strcat( szStyles, "|" );
    iszt = ISzt( pszt, rgszTokens[isz] );
    if (iszt == -1)
      strcat( szStyles, rgszTokens[isz] );
    else
      strcat( szStyles, pszt[iszt].szValue );
    }
  }

/***************************************************************************
 *
 -  Name:	  VParseDialogStyle
 -
 *  Purpose:	  The Windows WS_* parameters map to two sets of identifiers
 *		  in PM:  WS_* and FCF_*.  The frame control flags are used
 *		  only during WinCreateStdWindow(), but they are necessary
 *		  for dialog boxes as well.
 *
 *  Arguments:	  sz	The string containing the styles, separated by '|'
 *		  ptok	A pointer to a dialog token structure.
 *
 *  Returns:	  nothing.
 *
 *  Globals Used: None.
 *
 *  +++
 *
 *  Notes:	  The contents of sz are changed.
 *
 ***************************************************************************/

void  VParseDialogStyle( SZ sz, PTOK ptok )
  {
  SZ  szFlags;
  int iszt;

  strcpy( ptok->xt.dxt.rgchStyle, "WS_VISIBLE" );
  strcpy( ptok->xt.dxt.rgchFrame, "0" );

  for (sz = strtok( sz, " |"); sz; sz = strtok( NULL, " |"))
    {
    /*-----------------------------------------------------------------*\
    * FCF_* or WS_* ?
    \*-----------------------------------------------------------------*/
    szFlags = FFrameStyle( sz ) ? ptok->xt.dxt.rgchFrame :
	      ptok->xt.dxt.rgchStyle;

    strcat( szFlags, "|" );

    /*-----------------------------------------------------------------*\
    * need to translate?
    \*-----------------------------------------------------------------*/
    iszt = ISzt( rgsztGBadDlgStyles, sz );

    if (iszt == -1)
      strcat( szFlags, sz );
    else
      strcat( szFlags, rgsztGBadDlgStyles[iszt].szValue );
    }
  }

/***************************************************************************
 *
 -  Name	VUpdateMnemonics
 -
 *  Purpose	Changes all the Windows mnemonic prefixes ('&') to PM
 *		prefixes ('~') inside quoted strings in this string.
 *
 *  Arguments	sz  The string to update.
 *
 *  Returns	nothing.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

void VUpdateMnemonics( SZ sz )
  {
  char *pch;
  int	fInString = 0;

  for (pch = sz; *pch != '\0'; pch++)
    if (fInString)
      {
      if (*pch == '&')
	*pch = '~';
      else if (*pch == '\"')
	fInString = 0;
      }
    else
      {
      if (*pch == '\"')
	fInString = 1;
      }
  }
