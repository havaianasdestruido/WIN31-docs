/* slice.c
 *
 *     Slices a file into words and phrases to be used as candidates 
 *  for phrase suppression.
 */

#define H_ASSERT
#include "_makephr.h"


/* Internal function prototype: */
char * SzGetPhrase( char *, int, FILE * );


char * SzGetPhrase(szBuf, cchMax, pfile)
char * szBuf;
int cchMax;
FILE * pfile;
/*----------------------------------------------------------------------
|    This function reads the next phrase in from pfile, and writes it
| to szBuf.  Returns szBuf if successful, or szNull if no more phrases
| exist in the file.  A phrase ends on the following:
|   newline         
|   carriage return
|   control-Z     
|   ascii characters 1, 21, and 13, which have special meaning.  Also,
|      some characters after these ones will be ignored.
|   when string reaches cchMax bytes in length (including nil terminator).
-----------------------------------------------------------------------*/
{
    register int ich = 0;
    int ch;

    while ((ch = getc(pfile)) != EOF)
        switch (ch)
        {
#ifdef CBT
        case '\x1B':  /* format information */
            while ((ch = getc(pfile)) != EOF && ch != '\x1C')
                ;
        goto endphrase;
#endif /* CBT */
        case '\001':  /* topic cookie       */
        case '\021':  /* definition cookie      */
            getc(pfile);  /* skip index to topic (two bytes)  */
        case '\013':  /* run of spaces      */
            getc(pfile);  /* skip count       */
        case '\n':
        case '\r':
        case '\032':
        case '\0':
#ifdef CBT
        endphrase:
#endif /* CBT */
            if (ich != 0)   /* If phrase is not empty, */
            {
                szBuf[ich] = chNil;   /* Return it. */
                return (szBuf);
            }
            /* Otherwise, just continue on to next phrase */
            break;
	case ' ':
	    /* Don't begin a phrase with whitespace */
	    if (ich == 0)
	      break;
	    /* else fall through to default */
        default:
            szBuf[ich++] = (char) ch;
            if (ich >= cchMax - 1)
            {
                szBuf[ich] = chNil;
                return szBuf;
            }
            break;
        }
    
    /* Reached end of file -- return phrase */
    if (ich == 0)
        return szNull;
    szBuf[ich] = chNil;
    return szBuf;
}



BOOL FSlice(szInFile, szOutFile)
char * szInFile, * szOutFile;
/*----------------------------------------------------------------------
|   This function reads in phrases from szInFile using SzGetPhrase
| above, and outputs words and phrases into szOutFile.  To avoid 
| duplicating prefixes, the first word of each phrase is not written 
| out.  Words are the subsets of a phrase, delimited by spaces.
|
|   Guarantees that no line in szOutFile will be longer than 
| cchMaxPhrase characters.
|
| Returns:  fTrue if successful.
|           fFalse if szInFile does not exist.
-----------------------------------------------------------------------*/
{
    FILE * pfileIn = fopen(szInFile, "rb");   /* Read input in binary mode */
    FILE * pfileOut = fopen(szOutFile, "wt");
    char szInput[cchMaxPhrase];
    char * szWord;

    if (pfileIn == pfileNull)
        return fFalse;

    AssertF(pfileOut != pfileNull);

    while (SzGetPhrase(szInput, cchMaxPhrase, pfileIn) != szNull)
    {
        AssertF (strlen(szInput) <= cchMaxPhrase);

        /* Write out phrase: */
        fprintf(pfileOut, "%s\n", szInput);

        /* Write out words: */
        strtok(szInput, " ");       /* Ignore first word */
        while ((szWord = strtok(szNull, " ")) != szNull)
            fprintf(pfileOut, "%s\n", szWord);
    }

    fclose(pfileIn);
    fclose(pfileOut);

    return fTrue;
}
