/* fixup.c
 *
 *    Code to update a help 2.5 RTF file to a help 3.0 file.
 */


#include <stdio.h>
#define pfileNull     ((FILE *) 0)

#include <string.h>
#include <stdlib.h>

#define H_RTF
#include <help.h>

#define szNull      ((char *) 0)
#define chNil       '\0'


#define PvNew(cb)   (malloc (cb))
#define FreePv(pv)  (free (pv))


/* String to insert the Context String footnote. */
#define szContextFootnote  "{\\up6 #}{\\footnote{\\up6 #} %s!%d}"


/*   Macros for translating footnotes.  FTranslateCh returns fTrue if 
 * ch is a footnote character needing translation, and ChTranslateCh
 * returns the character to translate ch to, assuming it does need
 * translation.
 */
#define FTranslateCh(ch)    (ch == 'T' || ch == 'N')
#define ChTranslateCh(ch)   ((char) (ch == 'T' ? '$' : '+'))


BOOL  fSLM;     /* Indicates whether current directory is part of an SLM
                 * project. */


BUFSTATE BufstateFlush (BUFSTATE bufstateSav, PBUF pbuf, FILE * pfileOut)
/*   Copies pbuf to pfileOut from the saved bufstate to the current
 * bufstate, and returns the current bufstate.
 *
 *   WARNING:  This function makes many assumptions about the format
 * of bufstates and pbufs.  If this stuff ever changes, this function must
 * change too.  
 */
{
    BUFSTATE bufstateCur = BufstateGet (pbuf);

    /* Get a pointer to enough space to make the copy: */
    size_t cch = (size_t) (bufstateCur - bufstateSav);
    void * pvBuf = PvNew (cch);

    SetBufstate (bufstateSav, pbuf);
    fread (pvBuf, 1, cch, pbuf->pfile);
    fwrite (pvBuf, 1, cch, pfileOut);

    FreePv (pvBuf);

    return bufstateCur;
}



void FixupSz(char * szPath)
/* Fixes up the file indicated by szPath.
 */
{
    BUF buf;
    BUFSTATE bufstateSav;
    LEX lex;

    FILE * pfileOut;
    char * pchFileName;
    char szTempFile[L_tmpnam];    /* space for temporary file name */
    char rgchBuf[256];

    int iPage;
    char * pchLastChar;
    char chFootnote;
    BOOL fFoundFootnote;


    /* Set pchFileName to point at the part of szPath that just
     * contains the file name, i.e, no subdirectories. */
    pchFileName = szPath;
    while (strchr (pchFileName, '\\') != szNull)
        pchFileName = strchr (pchFileName, '\\') + 1;
    strtok (pchFileName, " \t\n");    /* Get rid of any whitespace after 
                                       * file name. */

    buf = BufOpenSz (szPath);

    if (FBufError (buf))
    {
        fprintf (stderr,
            "error:  %s does not exist or is not a valid RTF file.\n", szPath);
        return;
    }

    /* Open output file. */
    tmpnam (szTempFile);
    pfileOut = fopen (szTempFile, "wb");


/* The first step is to insert the first context string at the top
 * level, after all the preliminary formatting information, but before
 * the first piece of text.
 *    As a first attempt, I will just insert it before the first
 * text token.
 */

    bufstateSav = BufstateGet (&buf);
    iPage = 0;

    while (fTrue)
    {
        lex = LexFromPbuf (&buf);

        if (lex.tok == tokEnd)
        {
            fprintf (stderr, "error:  No text in file %s.\n", szPath);
            CloseBuf (buf);
            fclose (pfileOut);
            return;
        }

        if (lex.tok != tokText)
            bufstateSav = BufstateFlush (bufstateSav, &buf, pfileOut);
        else
        {
            fprintf (pfileOut, szContextFootnote, pchFileName, ++iPage);
            SetBufstate (bufstateSav, &buf);
            FreeLexArg (&lex);
            break;
        }

        FreeLexArg (&lex);
    }
    

/*    Now, we loop through the rest of the file, translating footnote
 * characters, and inserting context strings after each page break.
 */

    fFoundFootnote = fFalse;

    while ((lex = LexFromPbuf(&buf)).tok != tokEnd)
    {
        if (lex.tok == tokText)
        {
            if (fFoundFootnote)
            {
                if (lex.arg.sz[0] == chFootnote)
                {
                    fFoundFootnote = fFalse;
                    lex.arg.sz[0] = ChTranslateCh (chFootnote);
                    fprintf (pfileOut, " %s", lex.arg.sz);
                    FreeLexArg (&lex);
                    bufstateSav = BufstateGet (&buf);
                    continue;
                }
                else
                {
                    fprintf (stderr, "(%s) page %d -- ", szPath, iPage);
                    fprintf (stderr, 
                        "error:  Unmatched footnote character %c.\n", 
                        chFootnote);
                    fFoundFootnote = fFalse;
                }
            }
            else
            {
                pchLastChar = strchr (lex.arg.sz, chNil) - 1;
                if (FTranslateCh (*pchLastChar))
                {
                    BUFSTATE bufstateT = BufstateGet (&buf);

                    if (LexFromPbuf (&buf).tok == tokLeft &&
                        LexFromPbuf (&buf).tok == tokFootnote)
                    {
                        fFoundFootnote = fTrue;
                        chFootnote = *pchLastChar;
                        *pchLastChar = ChTranslateCh (chFootnote);

                        fprintf (pfileOut, " %s", lex.arg.sz);

                        SetBufstate (bufstateT, &buf);
                        bufstateSav = bufstateT;

                        FreeLexArg (&lex);
                        continue;
                    }

                    SetBufstate (bufstateT, &buf);
                }
            } 
        }  /* END if (lex.tok == tokText) */


        bufstateSav = BufstateFlush (bufstateSav, &buf, pfileOut);

        if (lex.tok == tokPage)
            fprintf (pfileOut, szContextFootnote, pchFileName, ++iPage);

        FreeLexArg (&lex);
    }

    /*   Now, we copy the output file back. */

    fclose (pfileOut);
    CloseBuf (buf);

    if (remove (szPath) != 0)
    {
        if (fSLM)
        {
            fprintf (stderr, "warning:  Checking out file %s...\n", szPath);
            sprintf (rgchBuf, "out %s", szPath);
            system (rgchBuf);
            if (remove (szPath) != 0)
            {
                fprintf (stderr, "error:  Could not overwrite %s\n.", szPath);
                remove (szTempFile);
            }
            else
                rename (szTempFile, szPath);
        }
        else
        {
            fprintf (stderr, "error:  Could not overwrite %s\n.", szPath);
            remove (szTempFile);
        }
    }
    else
        rename (szTempFile, szPath);
}   


void cdecl main (int cArg, char ** rgszArg);

void cdecl main (int cArg, char ** rgszArg)
/*   Main loop.  First, sets global variable fSLM if slm.ini file exists
 * in current directory. 
 *   If there are any command line arguments, we then fix up all files
 * on the command line.  Otherwise, we fix up all files received on
 * the input stream.
 */
{
    FILE * pfile;
    char szInput[200];
    int iArg;

    if ((pfile = fopen ("slm.ini", "r")) != pfileNull)
    {
        fSLM = fTrue;
        fclose (pfile);
    }
    else
        fSLM = fFalse;

    if (cArg > 1)
        for (iArg = 1; iArg < cArg; ++iArg)
            FixupSz (rgszArg[iArg]);
    else
        while (gets (szInput) != szNull)
            FixupSz (szInput);
}
