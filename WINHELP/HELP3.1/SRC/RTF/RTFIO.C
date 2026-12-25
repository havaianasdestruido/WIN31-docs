/* rtfio.c
 *
 *   I/O routines for the RTF parser.
 */

#include "_rtf.h"
#include <ctype.h>      /* for isascii() */


BUF BufOpenSz(char * sz)
/* Opens a new buffer. */
{
    BUF buf;
    LEX lex1, lex2;

#ifdef DEBUG
    VerifySymbolTable();
#endif

    buf.pfile = fopen(sz, "rb");
    if (buf.pfile == pfileNull)
        return buf;

    buf.posLastToken = bufstateNil;
    buf.posLastLexeme = bufstateNil;
    SetBufstate( bufstateNil, &buf );

    /* Check for valid RTF file.  First token must be tokLeft, and 
     *   second must be tokRtf. */
    if ( (lex1 = LexFromPbuf (&buf)).tok != tokLeft ||
        (lex2 = LexFromPbuf (&buf)).tok != tokRtf)
    {
	if (lex1.tok == tokLeft )
	  FreeLexArg( &lex2 );
	FreeLexArg( &lex1 );
        fclose (buf.pfile);
        buf.pfile = pfileNull;
        return buf;
    }

    buf.posLastToken = bufstateNil;
    buf.posLastLexeme = bufstateNil;
    SetBufstate( bufstateNil, &buf );
    buf.tokCharacterSet = tokAnsi;
    return buf;
}



VOID CloseBuf(BUF buf)
/* Closes an input file */
{
    fclose (buf.pfile);
}



char ChGet(PBUF pbuf)
/* Returns the next character from the buffer.  */
{
    if ( pbuf->cchUnget > 0 )
	return pbuf->rgchUnget[--pbuf->cchUnget];
    else
        return (char) fgetc (pbuf->pfile);
}



VOID UngetCh(char ch, PBUF pbuf)
/* Puts the given character back on the input stream. */
{
    if (ch != chEOF && ch != chEOFAlt)
    {
	if ( pbuf->cchUnget < cchUngetMax )
	    pbuf->rgchUnget[pbuf->cchUnget++] = ch;
	else
	{
            fseek( pbuf->pfile, (LONG) - 1 - pbuf->cchUnget , SEEK_CUR );
	    pbuf->cchUnget = 0;
	}
    }
}
