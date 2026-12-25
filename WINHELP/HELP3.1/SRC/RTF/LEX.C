/* lex.c
 */


#define H_ASSERT
#include "_rtf.h"

#include <stdlib.h>       /*   macro version.  */


/* Large global buffer for parsing tokens into.  It is global
 *   data since we don't want to put this on the stack.
 */
char rgchParseBuffer[cchParseBuffer];



LEX LexFromPbuf(PBUF pbuf)
/*   Scans a symbol.  If it is a command, looks it up in the symbol
 * table.  Indexes off the argument type to a function that will
 * parse the argument, if any, and add it to the lexeme.
 */
{
    LEX lex;
    char * sz = rgchParseBuffer;

    AssertF( !FBufError( *pbuf ) );

    pbuf->posLastLexeme = BufstateGet( pbuf );

    lex.art = artNone;
    lex.arg.num = 0;
    lex.tok = TokScanPbuf(pbuf, sz, cchParseBuffer);

    if (lex.tok == tokText)
    {
        lex.art = artString;
        lex.arg.sz = SzDup (sz);
        if (lex.arg.sz == pNil)
            lex.tok = tokOOM;
    }
    else if (lex.tok == tokCommand)
    {
        lex = LexFromCommandSz(sz);

        /*   If token is \*, return next token.  If next token is 
         * unknown, ignore arguments for that token.
         */
        if (lex.tok == tokIgnoreDest)
        {
	    BUFSTATE bufstateT = pbuf->posLastLexeme;

            lex = LexFromPbuf (pbuf);
	    pbuf->posLastLexeme = bufstateT;
            if (lex.tok == tokUnknown)
                ParseSectionIgnore (pbuf);
            return lex;
        }

        /* If token is unknown, return string pointing to token */
        if (lex.tok == tokUnknown)
        {
            lex.art = artString;
            lex.arg.sz = SzDup (sz); /* No real need to error check this */
            return lex;
        }

        ParseArgs (&lex, sz, pbuf);
    }

    /* If it is a character set token, save it: */
    if ( lex.tok == tokAnsi ||
	 lex.tok == tokMac ||
	 lex.tok == tokPc )
	pbuf->tokCharacterSet = lex.tok;

    return lex;
}


VOID UngetLexeme (PBUF pbuf)
/* Puts the last lexeme read back on the input stream. */
{
    SetBufstate( pbuf->posLastLexeme, pbuf );
}


VOID FreeLexArg (PLEX plex)
/*   Frees up whatever memory structures have been allocated for plex's
 * argument.
 */
{
    if (plex->art == artString && plex->arg.sz != szNull)
        FreePv (plex->arg.sz);
    if (plex->art == artFontTable)
        FreePv (plex->arg.pfntbl);
    if (plex->art == artColorTable)
        FreePv (plex->arg.pctbl);
    if (plex->art == artWbitmap)
    {
        FreePv ((BYTE *) plex->arg.pbitmap->bmBits);
        FreePv (plex->arg.pbitmap);
    }
    if (plex->art == artWmetafile)
    {
	FreePv ((BYTE *) plex->arg.pmetafile->qBits);
	FreePv (plex->arg.pmetafile);
    }
}



BUFSTATE BufstateGet (PBUF pbuf)
/* Returns the current state of the parser. */
{
    return (BUFSTATE) ftell (pbuf->pfile) - pbuf->cchUnget;
}

VOID SetBufstate (BUFSTATE bufstate, PBUF pbuf)
/* Sets the parser back to the given bufstate. */
{
    fseek (pbuf->pfile, (long) bufstate, SEEK_SET);
    pbuf->cchUnget = 0;
}
