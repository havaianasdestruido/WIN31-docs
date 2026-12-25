/* rtf.h
 *
 *   Public header file for RTF parser.
 *
 *   NOTE:  If you include stdio.h yourself, include it before you
 * include rtf.h.
 */

#ifndef _FILE_DEFINED
#undef NULL             /* NULL redefined in stdio.h */
#include <stdio.h>
#endif  /* _FILE_DEFINED */

/* Miscellaneous constants */
#define cchFontNameMax    20
#define cfteIncr          10
#define ccteIncr          10

/* Maximum number of ungettable characters, without seeks */
#define cchUngetMax        5

/* Bufstate of beginning of file. */
#define bufstateNil        0L


/*****************************************************************
*
*    Basic Types
*
*****************************************************************/

/*   The file token.h enumerates the type TOK.  The symbols corresponding
 * to these tokens are defined in symbol.c.  */
#include "token.h"


/* Argument types. 
 */
typedef enum
  {
  artNone,        /* No argument */
  artInt,         /* Integer */
  artIgnore,      /* Ignore arguments */
  artString,      /* String */
  artFontTable,   /* Fonttable information */
  artHexnum,      /* Hexadecimal number, converted to artInt when parsed */
  artColorTable,  /* Color table information */
  artPict,        /* Picture (used internally) */
  artUnimplemented,/* Picture type unavailable with this version */
  artWbitmap,     /* Windows bitmap */
  artWmetafile,   /* Windows metafile */
  artMacpict,     /* Macintosh picture */

  /* The following are unimplemented and treated as artNone: */

  artTime,        /* Time, converted to time_t format */
  artStyles,      /* Stylesheet information */
  } ART;


/* Font table entry.
 */
typedef struct
  {
  INT   fid;                      /* Fond ID number */
  TOK   tokType;                  /* Font type (tokFroman, tokFswiss, etc) */
  char  szName[cchFontNameMax];   /* Font name */
  } FTE, * PFTE;


/* Font table.
 */
typedef struct
  {
  INT   cfte;             /* Number of font entries */
  FTE   rgfte[cfteIncr];  /* Variable length array of font entries. */
  } FNTBL;


/* Color table entry.  Values of red, green, and blue are 0-255.
 *   Color number is the same as the index into the color table.
 */
typedef struct
  {
  unsigned char red, green, blue;
  } CTE;


/* Color table.
 */
typedef struct
  {
  INT ccte;             /* Number of color table entries */
  CTE rgcte[ccteIncr];  /* Variable length array of color table entries */
  } CTBL;


/*   Bitmap (from windows.h), with additional fields added for extra
 * information contained in RTF files.
 */
typedef struct 
    {
    short      bmType;          /* mm field for metafiles */
    short      bmWidth;         /* xExt field for metafiles */
    short      bmHeight;        /* yExt field for metafiles */
    short      bmWidthBytes;
    BYTE       bmPlanes;
    BYTE       bmBitsPixel;
    LPSTR      bmBits;

    /* Extra info: */
    long       lcbBits;         /* Size of bmBits field above */
    UINT       fSingle : 1;   /* Single border */
    UINT       fDouble : 1;   /* Double border */
    UINT       fThick  : 1;   /* Thick border */
    UINT       fShadow : 1;   /* Shadowed border */
    UINT       fDotted : 1;   /* Dotted border */
    UINT       fHairline : 1; /* Hairline border */
    PT      ptGoal;             /* Desired width and height, in twips */
    PT      ptScale;            /* Scaling value, from 1 to 100 */
    RCT     rctCrop;            /* Cropping, in twips */
    } RTF_BITMAP;


/* Windows Metafile structure.  Note that the fields correspond
 * to those of the RTF_BITMAP structure in a loose sort of way.
 */
typedef struct
    {
    INT        mm;                /* Mapping mode */
    INT        cxExt;
    INT        cyExt;
    INT        cbBits;            /* Size of data bits */
    BYTE       bReserved1;
    BYTE       bReserved2;
    LPSTR      qBits;             /* Pointer to data bits */

    /* Extra info: */
    UINT       fSingle : 1;   /* Single border */
    UINT       fDouble : 1;   /* Double border */
    UINT       fThick  : 1;   /* Thick border */
    UINT       fShadow : 1;   /* Shadowed border */
    UINT       fDotted : 1;   /* Dotted border */
    UINT       fHairline : 1;   /* Hairline border */
    PT      ptGoal;               /* Desired width and height, in twips */
    PT      ptScale;              /* Scaling value, from 1 to 100 */
    RCT     rctCrop;              /* Cropping, in twips */
    } RTF_METAFILE;


/* Argument value.  Union of all possible argument types.
 */
typedef union
  {
  INT num;

  /* The following arguments point to space allocated with malloc().  
   *   It is the responsibility of the application to free this space. */
  char * sz;             /* Pointer to a null terminated string. */
  FNTBL * pfntbl;        /* Pointer to font table */
  CTBL * pctbl;          /* Pointer to color table */
  RTF_BITMAP * pbitmap;  /* Pointer to Windows bitmap, with extra info. */
  RTF_METAFILE * pmetafile;/* Pointer to Windows metafile, with extra info.*/

  /* Additional types not yet implemented */

  } ARG;            /* Token Argument */


/* Lexeme. 
 *   This structure is returned by LexFromPbuf(), and should contain
 * all the information read from the RTF file in a condensed, easily
 * accessed form.
 */
typedef struct
  {
  TOK tok;          /* Token identifier */
  ART art;          /* Type of argument */
  ARG arg;          /* Actual argument */
  } LEX, * PLEX;


/****************************************************************
*
*     I/O types
*
****************************************************************/

/*   Buffer state.  Actually, it's a file position, as 
 * returned by ftell().  If any parsing state information 
 * gets added, it must go here, too. */
typedef long  BUFSTATE;

typedef struct
  {
  FILE * pfile;
  BUFSTATE posLastToken;  /* File position of last token read, for ungetting */
  BUFSTATE posLastLexeme; /* File position of last lexeme read. */

  /* Unget stack */
  char rgchUnget[cchUngetMax];
  INT cchUnget;

  /* Character set: */
  TOK tokCharacterSet;

  /* Parser state information? */
  } BUF, * PBUF;


/****************************************************************
*****************************************************************
**
**         API FUNCTION CALLS
**
*****************************************************************
****************************************************************/

/* Name:            BufOpenSz
 *
 * Arguments:       name of file
 *
 * Purpose:         Opens a buffer for parsing an RTF file.
 * 
 * Return value:    buffer to be used in future calls to the
 *                  RTF parser.
 */
BUF PASCAL BufOpenSz (char * sz);


/* Name:            CloseBuf
 *
 * Arguments:       Buffer successfully opened by BufOpenSz, above.
 *
 * Purpose:         Closes an input buffer and recovers the file handle.
 * 
 * Return value:    none.
 */
void PASCAL CloseBuf (BUF buf);


/* Name:            FBufError  (macro)
 *
 * Arguments:       Buffer openned by BufOpenSz, above.
 *
 * Purpose:         Determines whether buffer was successfully opened and
 *                  is in a valid state from which to parse lexemes.  
 *                  Buffer may be in an invalid state due to serious I/O
 *                  error, or because it is not in RTF format.
 * 
 * Return value:    Boolean, fTrue if buffer is in an invalid state.
 */
#define FBufError(buf)    ((buf).pfile == NULL || ferror ((buf).pfile))


/* Name:            LexFromPbuf
 *
 * Arguments:       Pointer to a valid buffer.
 *
 * Purpose:         Retrieves the next lexeme from the input buffer.
 * 
 * Return value:    A lexeme, describing what token was read, what
 *                  argument that token expects, and the value of the
 *                  argument read, or the default value for that token
 *                  if no argument was found.
 */
LEX PASCAL LexFromPbuf (PBUF pbuf);


/* Name:            UngetLexeme
 *
 * Arguments:       A pointer to a valid buffer.
 *
 * Purpose:         Puts the last lexeme read back on the input stream,
 *                  so that it will be retrieved again with the next
 *                  call to LexFromPbuf().
 * 
 * Return value:    none.
 *
 * Notes:           Only one lexeme may be put back on an input stream
 *                  at a time.
 */
void PASCAL UngetLexeme (PBUF pbuf);


/* Name:            FreeLexArg
 *
 * Arguments:       A pointer to a lexeme.
 *
 * Purpose:         Frees any memory that was allocated for the given
 *                  lexeme's argument.
 * 
 * Return value:    None.
 */
void PASCAL FreeLexArg (PLEX plex);


/* Name:            BufstateGet
 *
 * Arguments:       A pointer to a valid buffer.
 *
 * Purpose:         Gets the current status of the parser, so it can
 *                  later be restored to this exact same point.
 * 
 * Return value:    A BUFSTATE variable, which may be used later to
 *                  restore the current buffer state.
 */
BUFSTATE PASCAL BufstateGet (PBUF pbuf);


/* Name:            SetBufstate
 *
 * Arguments:       A BUFSTATE variable, as returned by a call to 
 *                  BufstateGet(), and a pointer to the same buffer
 *                  that was given to BufstateGet().
 *
 * Purpose:         Restores the parser to the same state it was in
 *                  when BufstateGet() was called.
 * 
 * Return value:    none.
 */
void PASCAL SetBufstate (BUFSTATE bufstate, PBUF pbuf);


/* This macro will assert if LexFromPbuf() has been called without
 * calling FreeLexArg() on the returned lexeme.
 */
extern BOOL PASCAL fRTFBufferFree;
#define AssertRTFBufferFree()       AssertF( fRTFBufferFree == fTrue )
