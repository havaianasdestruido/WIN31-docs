/* parsearg.c
 *
 *    Argument parsing routines.  
 */


#define H_ASSERT
#include "_rtf.h"

#include <string.h>
#include <stdlib.h>
#include <ctype.h>


/* Handy lexemes for returning error values: */
LEX lexError = { tokError, artNone, 0 };
LEX lexOOM = { tokOOM, artNone, 0 };


/****************************************************************
*
*    Argument Parsing functions.  These functions are called 
*  whenever a command symbol demanding the appropriate argument 
*  type is read by LexFromPbuf().  They are typically called with a 
*  PLEX and a PBUF, may modify their arguments, and return nothing.  
*  Default arguments will already be in place.
*
*****************************************************************/


VOID ParseInt(PLEX plex, char * sz)
/*   The sz argument points to the characters read in TokScanPbuf,
 * which contain the integer argument after the command.
 */
{
    char * pch = strpbrk (sz, "-0123456789");

    if (pch != pchNull)
        plex->arg.num = atoi(pch);
}



VOID ParseString(PLEX plex, PBUF pbuf)
/*    If the next token is tokText, make it the argument of plex.
 */
{
    char * sz = rgchParseBuffer;

    if (TokScanPbuf(pbuf, sz, cchParseBuffer) == tokText)
    {
        plex->arg.sz = SzDup(sz);
        if (plex->arg.sz == szNull)
          *plex = lexOOM;
    }
    else
        UnscanToken(pbuf);
}



VOID ParseFontTable (PLEX plex, PBUF pbuf)
/*   Reads in font information until we read more right braces than
 * left braces, fills out a table of font information, and returns
 * it in plex->arg.pfntbl.
 */
{
    PFTE pfteCur;         /* Pointer to font table entry currently being
                           *   defined. */
    int cfteMax;          /* Number of font table entries currently allotted */
    int cBraces;          /* Current brace level */
    FNTBL * pfntbl;
    LEX lex;

    pfntbl = (FNTBL *) PvAlloc (sizeof (FNTBL));
    if (pfntbl == pNil)
      {
      *plex = lexOOM;
      return;
      }
    pfntbl->cfte = 0;
    pfteCur = pfteNull;
    cfteMax = cfteIncr;
    cBraces = 0;

    while (cBraces >= 0)
    {
        lex = LexFromPbuf (pbuf);

        switch (lex.tok)
        {
        case tokLeft:
            cBraces++;
            break;
        
        case tokRight:
            cBraces--;
            break;
        
        case tokF:    /* Close off old font entry and start new one */

            /* Increment number of font entries, increasing font
             * table size if necessary. */
            if (++(pfntbl->cfte) > cfteMax)
            {
                pfntbl = PvReallocPv(pfntbl, 
                    sizeof (FNTBL) + cfteMax * sizeof (FTE));
                cfteMax += cfteIncr;
                if (pfntbl == pNil)
                  {
                  *plex = lexOOM;
                  return;
                  }
            }
            
            /* Reset pfteCur */
            pfteCur = &pfntbl->rgfte[pfntbl->cfte - 1];

            /* Set font number. */
            pfteCur->fid = lex.arg.num;

            /* Read in font type and name: */
	    FreeLexArg( &lex );
            lex = LexFromPbuf (pbuf);
            if (lex.tok == tokFnil ||
                lex.tok == tokFroman ||
                lex.tok == tokFswiss ||
                lex.tok == tokFmodern ||
                lex.tok == tokFscript ||
                lex.tok == tokFdecor ||
                lex.tok == tokFtech )
            {
                pfteCur->tokType = lex.tok;
                /* Remove delimiting semicolon from name, and copy first
                 *   cchFontNameMax characters to pfteCur->szName */
                strncpy (pfteCur->szName, strtok (lex.arg.sz, ";"),
                    cchFontNameMax - 1);
                pfteCur->szName[cchFontNameMax - 1] = chNil;
            }
            else
            {
                FreePv (pfntbl);
		FreeLexArg( &lex );
                *plex = (lex.tok == tokOOM ? lexOOM : lexError);
                return;
            }
            break;

        case tokOOM:
            FreePv( pfntbl );
            *plex = lexOOM;
            return;
        }

	FreeLexArg( &lex );
    }

    pfntbl = PvReallocPv (pfntbl, 
        sizeof (FNTBL) + sizeof (FTE) * (pfntbl->cfte - cfteIncr));
    plex->arg.pfntbl = pfntbl;
    if (pfntbl == pNil)
      {
      *plex = lexOOM;
      return;
      }

    /* Unget final right brace. */
    UngetLexeme (pbuf);
}



VOID ParseHexnum (PLEX plex, PBUF pbuf)
/*   Reads in the next two characters from pbuf.  If either one is not
 * a hexadecimal number, returns lexError.  Otherwise, translates
 * number to hex, changes argument type to artInt, and returns 
 * integer value. */
{
    char rgch[3];

    rgch[0] = ChGet(pbuf);
    rgch[1] = ChGet(pbuf);
    rgch[2] = chNil;

    if (!isxdigit(rgch[0]) || !isxdigit(rgch[1]))
    {
        *plex = lexError;
        return;
    }

    plex->art = artInt;
    sscanf(rgch, "%x", &plex->arg.num);
}


VOID ParseColorTable (PLEX plex, PBUF pbuf)
/*   
 */
{
    LEX lex;
    int ccteMax = ccteIncr;
    CTBL * pctbl = PvAlloc (sizeof (CTBL));
    if (pctbl == pNil)
      {
      *plex = lexOOM;
      return;
      }

    pctbl->ccte = 0;
    pctbl->rgcte[0].red = 0;
    pctbl->rgcte[0].green = 0;
    pctbl->rgcte[0].blue = 0;

    FOREVER
    {
        lex = LexFromPbuf (pbuf);
        if (lex.tok == tokRight)
            break;

        switch (lex.tok)
        {
        case tokRed:
            pctbl->rgcte[pctbl->ccte].red = (unsigned char) lex.arg.num;
            break;

        case tokGreen:
            pctbl->rgcte[pctbl->ccte].green = (unsigned char) lex.arg.num;
            break;

        case tokBlue:
            pctbl->rgcte[pctbl->ccte].blue = (unsigned char) lex.arg.num;
            break;

        case tokText:
            if (strchr (lex.arg.sz, ';') != szNull)
            {
                if (++pctbl->ccte >= ccteMax)
                {
                    pctbl = PvReallocPv (pctbl, sizeof (CTBL) + 
                        sizeof (CTE) * ccteMax);
                    ccteMax += ccteIncr;
                }

                pctbl->rgcte[pctbl->ccte].red = 0;
                pctbl->rgcte[pctbl->ccte].green = 0;
                pctbl->rgcte[pctbl->ccte].blue = 0;
                break;
            }
	    break;

        case tokOOM:
            FreePv( pctbl );
            *plex = lexOOM;
            return;
        }

	FreeLexArg( &lex );
    }

    pctbl = PvReallocPv (pctbl, sizeof (CTBL) + 
        sizeof (CTE) * (pctbl->ccte - ccteIncr));
    plex->arg.pctbl = pctbl;
    UngetLexeme (pbuf);
}



BYTE BHexFromCh (char ch)
/* Returns the byte value of the given hexadecimal ascii digit. */
{
    if (ch >= '0' && ch <= '9')
        return (BYTE) (ch - '0');
    if (ch >= 'A' && ch <= 'F')
        return (BYTE) (ch - 'A' + 10);
    if (ch >= 'a' && ch <= 'f')
        return (BYTE) (ch - 'a' + 10);
}


VOID ParsePict (PLEX plex, PBUF pbuf)
/*   Parses a picture into either a windows bitmap, windows metafile,
 * or a Macintosh picture.  Some varieties may be unavailable in the 
 * current version or environment. */
{
    LEX lex;
    BYTE * pbBits = pNil;
    unsigned int cbBits = 0;
    RTF_BITMAP bitmap;

    /* Set up defaults */
    plex->art = artWbitmap;
    bitmap.bmType = 0;
    bitmap.fSingle = 0;
    bitmap.fDouble = 0;
    bitmap.fThick = 0;
    bitmap.fShadow = 0;
    bitmap.fDotted = 0;
    bitmap.fHairline = 0;
    bitmap.ptGoal.x = -1;
    bitmap.ptGoal.y = -1;
    bitmap.ptScale.x = 100;
    bitmap.ptScale.y = 100;
    bitmap.rctCrop.top = 0;
    bitmap.rctCrop.left = 0;
    bitmap.rctCrop.bottom = 0;
    bitmap.rctCrop.right = 0;

    while ((lex = LexFromPbuf(pbuf)).tok != tokRight)
        switch (lex.tok)
        {
        case tokBrdrs: bitmap.fSingle = 1; break;
        case tokBrdrdb: bitmap.fDouble = 1; break;
        case tokBrdrth: bitmap.fThick = 1; break;
        case tokBrdrsh: bitmap.fShadow = 1; break;
        case tokBrdrdot: bitmap.fDotted = 1; break;
        case tokBrdrhair: bitmap.fHairline = 1; break;

        case tokMacpict:
            plex->art = artUnimplemented;
            if (pbBits != pNil)
                FreePv(pbBits);
            ParseSectionIgnore(pbuf);
            return;

        case tokWmetafile:
            plex->art = artWmetafile;
            bitmap.bmType = lex.arg.num;
            break;

        case tokWbitmap:
            bitmap.bmType = lex.arg.num;
            break;

        case tokPicw:
            bitmap.bmWidth = lex.arg.num;
            break;

        case tokPich:
            bitmap.bmHeight = lex.arg.num;
            break;

        case tokPicwGoal: bitmap.ptGoal.x = lex.arg.num; break;
        case tokPichGoal: bitmap.ptGoal.y = lex.arg.num; break;
        case tokPicscalex: bitmap.ptScale.x = lex.arg.num; break;
        case tokPicscaley: bitmap.ptScale.y = lex.arg.num; break;
        case tokPiccropt: bitmap.rctCrop.top = lex.arg.num; break;
        case tokPiccropb: bitmap.rctCrop.bottom = lex.arg.num; break;
        case tokPiccropl: bitmap.rctCrop.left = lex.arg.num; break;
        case tokPiccropr: bitmap.rctCrop.right = lex.arg.num; break;

        case tokPicscaled:
            break;    /* Ignore for now */

        case tokWbmbitspixel:
            bitmap.bmBitsPixel = (BYTE) lex.arg.num;
            break;

        case tokWbmplanes:
            bitmap.bmPlanes = (BYTE) lex.arg.num;
            break;

        case tokWbmwidthbytes:
            bitmap.bmWidthBytes = lex.arg.num;
            break;

        case tokBin:
            /* If pbBits is already allocated, add space to end of
             * buffer */
            if (pbBits != pNil)
	      {
	      if ( (ULONG) cbBits + (ULONG) lex.arg.num > 0xFFF0L )
		{
		FreePv( pbBits );
		*plex = lexOOM;
		return;
		}
              pbBits = PvReallocPv(pbBits, cbBits + lex.arg.num);
	      }
            else
                pbBits = PvAlloc( lex.arg.num );
            if (pbBits == pNil)
              {
              *plex = lexOOM;
              return;
              }
            
            /* Read lex.arg.num bytes into end of pbBits buffer: */
            fread(pbBits+cbBits, 1, lex.arg.num, pbuf->pfile);
            if (ferror(pbuf->pfile))
            {
                FreePv(pbBits);
                *plex = lexError;
                return;
            }

            /* Increment count of buffer size */
            cbBits += lex.arg.num;
            break;

        case tokText:
            {
            int cch, ich;
            BYTE * pb;

            cch = strlen(lex.arg.sz);

            /* When there is too much text for one buffer, this assert
             * should still hold, but only because the buffer size is
             * odd.
             * REVIEW:  Perhaps this should return tokError? */
	    /*   NOTE:  When the text overflows the size of the buffer,
	     * its length will still be even, because the buffer size
	     * is odd.  Thus, the only case that this can be odd is
	     * if the RTF contains an odd number of characters, in
	     * which case we can just ignore the last character.
	     */
	    cch &= (~1); 

            AssertF( (cch & 1) == 0 );    /* cch is even */

            if (pbBits != pNil)
	      {
	      if ( (ULONG) cbBits + (ULONG) (cch/2) > 0xFFF0L )
		{
		FreePv( pbBits );
		FreeLexArg( &lex );
		*plex = lexOOM;
		return;
		}
              pbBits = PvReallocPv(pbBits, cbBits + (cch/2) );
	      }
            else
                pbBits = PvAlloc( cch/2 );
            if (pbBits == pNil)
              {
	      FreeLexArg( &lex );
              *plex = lexOOM;
              return;
              }

            pb = pbBits + cbBits;
            for (ich = 0; ich < cch; ich += 2)
                *pb++ = (BYTE) ((BHexFromCh( lex.arg.sz[ich] ) << 4) +
                        BHexFromCh( lex.arg.sz[ich+1] ));

            cbBits += cch/2;
	    FreeLexArg( &lex );
            }
            break;

        case tokOOM:
            *plex = lexOOM;
            if (pbBits != pNil)
                FreePv(pbBits);
            return;

        default:
	    FreeLexArg( &lex );
        }
    
    UngetLexeme(pbuf);    /* put back right brace */

    plex->arg.pbitmap = PvAlloc(sizeof(RTF_BITMAP));
    if (plex->arg.pbitmap == pNil)
      {
      if (pbBits == pNil)
        FreePv( pbBits );
      *plex = lexOOM;
      return;
      }
    *(plex->arg.pbitmap) = bitmap;
    plex->arg.pbitmap->bmBits = (LPSTR) pbBits;
    plex->arg.pbitmap->lcbBits = (LONG)cbBits;
}


VOID ParseSectionIgnore(PBUF pbuf)
/*   Scans the next set of tokens up to but not including the closing 
 * right brace, and throws them out. 
 */
{
    char * sz = rgchParseBuffer;
    int cBraces = 1;

    while (cBraces > 0)
        switch (TokScanPbuf( pbuf, sz, cchParseBuffer ))
        {
        case tokLeft: cBraces++; break;
        case tokRight: cBraces--; break;
        case tokCommand:
          /* Check for binary data: */
          if (sz[0] == 'b' && sz[1] == 'i' && sz[2] == 'n' && !isalpha(sz[3]))
          {
            LEX lex;
            lex.arg.num = 0;
            ParseInt( &lex, sz );
            fseek (pbuf->pfile, (LONG) lex.arg.num, SEEK_CUR);
          }
        default: break;
        }

    UnscanToken(pbuf);
}


VOID ParseArgs (PLEX plex, char * sz, PBUF pbuf)
/*    Parses the arguments from sz or pbuf, according to the argument
 * type plex->art.
 */
{
    switch (plex->art)
    {
    case artInt:
        ParseInt (plex, sz);
        break;
    
    case artString:
        ParseString (plex, pbuf);
        break;

    case artFontTable:
        ParseFontTable (plex, pbuf);
        break;
    
    case artColorTable:
        ParseColorTable (plex, pbuf);
        break;

    case artHexnum:
        ParseHexnum (plex, pbuf);
        break;

    case artPict:
        ParsePict (plex, pbuf);
        break;

    case artIgnore:
        ParseSectionIgnore (pbuf);
        break;
    
    default:
        break;
    }
}
