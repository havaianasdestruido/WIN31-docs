/* scan.c
 *
 *    Input file scanner.  Reads in tokens from the input stream, and
 * divides them into tokLeft, tokRight, tokText, or tokCommand.
 */


#include "_rtf.h"
#include <string.h>
#include <ctype.h>


TOK TokScanPbuf(PBUF pbuf, char * sz, int cch)
/*   Scans in a token from pbuf, puts it into sz, and returns the
 * token type.  Does not look up command tokens in the symbol table;
 * rather, it just returns tokCommand.  
 *   Cch is the size of the buffer.  Tokens will not be returned larger
 * than this.
 */
{
    char chFirst, ch;
    char * szEnd = sz + cch - 1;      /* Last position in sz buffer. */
    char * szStart = sz;

    /* Record starting position */
    pbuf->posLastToken = BufstateGet( pbuf );

    chFirst = ChGet(pbuf);

    while (chFirst == '\n' || chFirst == '\r')
        chFirst = ChGet(pbuf);      /*  Ignore all leading newlines */

    if (chFirst == '\t')
    {
	strcpy(sz, "tab");
	return tokCommand;
    }

    ch = ChGet(pbuf);

    if (chFirst == chEOF || chFirst == chEOFAlt)
        return tokEnd;

    if (chFirst == chCommand && 
        strchr( "{}\\\'~", ch ) == pNil )
    {
        if (ch == chEOF || ch == chEOFAlt)
            return tokError;

        *sz++ = ch;

        /* Check for control symbol: */
        if (!isalpha(ch))
        {
            /* Check for bogus special case of backslash-newline: */
            if (ch == '\n')
                strcpy(--sz, "par");
            else
                *sz = chNil;
            return tokCommand;
        }

        /* Read in command token */
        while (isalpha(ch = ChGet(pbuf)) && sz < szEnd)
            *sz++ = ch;
        UngetCh(ch, pbuf);

        /* Read in numeric argument, if any.  First character may
         *   be a minus sign. */
        if ((isdigit(ch = ChGet(pbuf)) || ch == '-') && sz < szEnd)
        {
            *sz++ = ch;
            while (isdigit(ch = ChGet(pbuf)) && sz < szEnd)
                *sz++ = ch;
        }
        if (!isspace(ch))       /* Put last character back, unless it's */
            UngetCh(ch, pbuf);  /*   a separating whitespace */

        *sz = chNil;
        return tokCommand;
    }
    UngetCh(ch, pbuf);

    /* Check for left or right brace: */

    if (chFirst == chLeft || chFirst == chRight)
    {
        *sz++ = chFirst;
        *sz = chNil;
        return (chFirst == chLeft ? tokLeft : tokRight);
    }

    /*   Token is text.  Scan it in, watching for delimiters, and
     * converting backslash-control codes. */
    ch = chFirst;
    while (ch != chLeft && ch != chRight && ch != chEOF && ch != chEOFAlt &&
            ch != '\t' && sz < szEnd)
    {
        if (ch == chCommand)
        {
            /*   REVIEW:  We have removed the left brace from the 
             * following string in order to make text tokens break
             * on left braces.  This is necesary due to assumptions
             * made while parsing bitmaps.
	     * 
	     * Match extra close brace: {
             */
            if (strchr( sz == szStart ? "{}\\\'~" : "}\\\'~",
                  ch = ChGet( pbuf ) ) == pNil)
            {
                UngetCh( ch, pbuf );
                ch = chCommand;
                break;
            }
            else if (ch == '\'')
            {
                LEX lex;
                lex.tok = tokHexNum;
                ParseHexnum( &lex, pbuf );
                if (lex.tok == tokError)
                    return tokError;
                *sz++ = (char) lex.arg.num;
            }
	    else if (ch == '~')
	    {
		/* Insert correct non-breaking space character, 
		 * depending on character set: */
		switch ( pbuf->tokCharacterSet )
		{
		case tokAnsi:
		    *sz++ = 0xA0;
		    break;
		case tokMac:
		    *sz++ = 0xCA;
		    break;
		case tokPc:
		    *sz++ = 0xFE;
		    break;
		}
	    }
            else
                *sz++ = ch;
        }
        else if (ch != '\n' && ch != '\r')
	{
	    /* NOTE:  This check is put in because the
	     * help compiler does not properly deal with
	     * characters less than 0x0f, as they collide
	     * with phrase compression tokens.
	     */
            if ( ch <= 0x0f )
	    {
		return tokError;
	    }
	    else
                *sz++ = ch;
	}
	/* HACK ALERT!!!!!
	 *   
	 *   The following code will cause text tokens to
	 * always terminate after reading right braces.  This is
	 * so that the bitmap by reference parsing code can assume
	 * that right braces will always occur at the very end
	 * of text tokens.
	 */
	if ( ch == chRight )
	  {
	  *sz = chNil;
	  return tokText;
	  }

        ch = ChGet( pbuf );
    }

    UngetCh(ch, pbuf);

    *sz = chNil;
    return tokText;
}


VOID UnscanToken(PBUF pbuf)
/* "Unscans" the last token by resetting the file position. */
{
    SetBufstate( pbuf->posLastToken, pbuf );
}
