/*-----------------------------------------------------------------------
|                                                                       |
|  CLUB.c -- finds the phrases that will actually save some space       |
|                                                                       |
|                                                                       |
|  CLUB reads a sorted list of phrases from LESSONS.SRT.  By examining
|  the length of a phrase and how many times it occurs, we can calculate
|  the amount of compression to expect should that phrase be used as a
|  keyphrase in PACK.  PHRASE outputs phrases with "significant" savings
|  to LESSONS.SAV.  If the -v option is used, savings data is sent to
|  LESSONS.DAT.
|                                                                       |
|  Modification History                                                 |
|  850802  tomr Created                                                 |
|  850802  tomr Added concept of a "club." (edfri-tomr brainstorm)      |
|  850805  tomr Added arguments "-v" and "cbSaveMin"                    |
|  851025  tomr Added to while conditionals so last candidate isn't lost|
|  851025  tomr Changed CbSave...() to handle small strings             |
|  860309  tomr Muckings in progress...                                 |
|  870706  barryl Changed fVerbose printout to allow sorting by savings |
|  870708  barryl changed Club to loop until optimum cbSaveMin found    |
|                 added -r as command line arg to tell it to loop       |
|  870917  rutha changed indentation to match other tools, added        |
|                infinite loop control, allowed cbSaveMin to stop at 1  |
|                even if not enough phrases to be in tolerance range    |
|  890410  larrypo Incorporated into makephr, a single utility for      |
|                selecting phrases.                                     |
-----------------------------------------------------------------------*/

#define H_ASSERT
#include "_makephr.h"
#include "phrase.h"


char  rgchClubBuffer[cchBuf];       /* buffer for club's prefix   */
char  rgchCandBuffer[cchBuf];       /* buffer for candidate       */
char  rgchInputBuffer[cchBuf];      /* buffer for current line    */

#define cbSaveMinDefault      40
#define cbClubMinDefault      1
#define cMaxNKeyPhDefault     1792

#define cLoopMax              35


/* Internal function prototypes: */
BOOL FGetNextCandidate( FR *, FILE * );
int CbPrefixPch2( char *, char * );
club( int, int, char *, char *, long * );


BOOL FGetNextCandidate(pfrCand, pfile)
FR * pfrCand;
FILE * pfile;
/*   This function reads in the next candidate phrase from pfile.  
 * A "candidate" is the next string in the file, plus successive 
 * occurances of the same string.  The return value, put into pfrCand,
 * contains the string, its length, number of occurances, and bytes
 * saved if it is suppressed.
 *   The static variable szInput is a "put back" buffer which, if full,
 * contains the string read which didn't fit into the previous 
 * candidate.
 *   In addition to values in pfrCand, returns fTrue if candidate
 * found, and fFalse if end-of-file has been reached.
 */
{
    static char * szInput = szNull;

    if (szInput == szNull)
    {
        szInput = rgchInputBuffer;
        fgets(szInput, cchBuf, pfile);
        szInput[cchMaxPhrase] = chNil;
        strtok(szInput, "\n");      /* Remove '\n' from string */
    }

    /* If we have read EOF, then there are no more candidates. */
    if (feof(pfile))
    {
        szInput = szNull;       /* Reset static variable */
        return fFalse;
    }

    strcpy(pfrCand->sz, szInput);
    pfrCand->coc = 1;
    pfrCand->cch = strlen(pfrCand->sz);
    while (fgets(szInput, cchBuf, pfile) != szNull)
    {
        szInput[cchMaxPhrase] = chNil;
        strtok(szInput, "\n");      /* Remove '\n' from string */

        if (strcmp(pfrCand->sz, szInput) == 0)
            pfrCand->coc += 1;
        else
            break;
    }
    pfrCand->cbSavings = CbSaveCchC(pfrCand->cch, pfrCand->coc);

    return fTrue;
}



/*-----------------------------------------------------------------------
|  Name:  CbPrefixPch2()                                                |
|  Purpose:     To calculate the number of characters shared as a prefix|
|       by the two given strings.                                       |
|  Usage:                                                               |
|  Method:                                                              |
|  A simple loop counting identical characters until a null is found.   |
|  Returns: length in bytes of the prefix                               |
-----------------------------------------------------------------------*/
int CbPrefixPch2(pch1, pch2)
char        *pch1;
char        *pch2;
{
   int  cch;
   for (cch = 0; pch1[cch] == pch2[cch] && pch1[cch] != '\0'; cch++)
      ;
   return(cch);
}



/*-----------------------------------------------------------------------
|  Name:    club()                                                      |
|  Purpose:   
|  Usage:                                                               |
|       Assumptions:    We have sorted the phrases in input file.       |
|                       We only care about phrases saving more than     |
|                               cbSaveMin bytes.                        |
|                                                                       |       
|  Method:                                                              |
|               We are looking for the phrases that save the most space.|
|       We could just look for multiple occurences of a single phrase.  |
|       (In fact, this was our old method).  Unfortunately, this means  |
|       that if we have two 43 character phrases that differ in the 42nd|
|       character, we are probably wasting space by not using the common|
|       prefix.  The following algorithm attempts to deal with common   |
|       prefixes in an intelligent way.                                 |
|               A group of phrases that effectively share a common      |
|       prefix is called a "club."  As we scan through the input, we are|
|       looking for new members to add to the current club.  For example|
|       the current club may share the prefix "It's faster to."  When we|
|       get the string "It's faster not to," we must decide whether     |
|       or not to accept it as a club member.  Accepting it would mean  |
|       that we must now lower our standards to use the prefix "It's    |
|       faster" in order to increase membership.  Rejecting a string    |
|       causes us to close the club to future members (it's in the by-  |
|       laws).                                                          |
|                                                                       |
|               Our membership decision is based on two criteria.  Both |
|       the club and the candidate must profit from the transaction in  |
|       order for us to grow the club.                                  |
|               1) The candidate must earn more compression by joining  |
|                       the club, and using only the prefix he shares   |
|                       with the club than he would earn by retaining   |
|                       his suffix but having to pay the overhead of    |
|                       being a separate keyphrase.                     |
|               2) The profit earned by the club by growing its member- |
|                       ship must outweigh the loss of any shortenning  |
|                       of its prefix.                                  |
|                                                                       |
|               Once we have closed membership to a club, we decide if  |
|       the club saved enough to be worth keeping, and if so we write it|
|       to stdout.  We then start the next club by having it consist    |
|       solely of the candidate whose rejection closed the previous club|
|  Returns: count of phrases selected.                                  |
-----------------------------------------------------------------------*/

club(cbSaveMin, cbClubMin, szInFile, szOutFile, plcbFileSave)
int cbSaveMin, cbClubMin;
char * szInFile;
char * szOutFile;
long * plcbFileSave;
{
   FILE        *pfileRead;             /* input file = lessons.srt        */ 
   FILE        *pfileSave;             /* keyphrase file = lessons.sav    */
   FR           frClub;                 /* Current club phrase            */
   FR           frCand;                 /* Current candidate for club     */
   int          cClub;                  /* count of clubs                 */

   long int     lTotal;                 /* total savings over all clubs   */

   int          cchT;
   int          cocT;
   int          cbSavingsT;


   frCand.sz = rgchCandBuffer;
   frClub.sz = rgchClubBuffer;


#ifdef DEBUG
   if (fVerbose)
   {
      fprintf(stderr, "cbSaveMin = %d\n", cbSaveMin);
      fprintf(stderr, "cbClubMin = %d\n", cbClubMin);
   }
#endif


    /*----------open-files-for-reading-and-writing-------------*/
    pfileRead = fopen(szInFile, "rt");
    pfileSave = fopen(szOutFile, "wt");
    AssertF( pfileRead != pfileNull );
    AssertF( pfileSave != pfileNull );


    /*---initialize-1st-club,-1st-Candidate,-and-variables-------*/
    frClub.sz[0] = chNil;
    frClub.cch = 0;
    frClub.coc = 0;
    frClub.cbSavings = 0;
    cClub = 0;
    lTotal = 0;

    while (FGetNextCandidate(&frCand, pfileRead))
        {

        /* Get temporary values for combination of frCand and frClub */
        cchT = CbPrefixPch2(frClub.sz, frCand.sz);
        cocT = frClub.coc + frCand.coc;
        cbSavingsT = CbSaveCchC(cchT, cocT);

        /*---------IF-it-is-worthwhile-to-admit-candidate-----------*/
        if (cchT > 2 
            && cbSavingsT > frCand.cbSavings + frClub.cbSavings + cbClubMin)
        {
#ifdef DEBUG
            if (fVerbose)
                printf("member:<%s> %d occurances.\n", frCand.sz, frCand.coc);
#endif /*DEBUG*/

            /* Admit candidate into club: */
            frClub.cch = cchT;
            frClub.coc = cocT;
            frClub.cbSavings = cbSavingsT;
            frClub.sz[cchT] = chNil;
        }
        else
        /*---------ELSE-the-club-is-closed-------------------------*/
        {
#ifdef DEBUG
            if (fVerbose)
                printf("** CLUB CLOSED ** count = %d, savings = %d <%s>\n", 
                    frClub.coc, frClub.cbSavings, frClub.sz);
#endif /*DEBUG*/

            /*---------IF-Club-saves-enuf-make-it-a-keyphrase---------*/
            if (frClub.cbSavings >= cbSaveMin)
            {
                SelectPhrase(frClub, pfileSave);
                if ( !FShowProgress(300) )
		  {
		  fclose( pfileRead );
		  fclose( pfileSave );
		  //remove( szOutFile );
		  return 0;
		  }
                cClub++;
		AssertF( cClub > 0 );
                lTotal += frClub.cbSavings;
            }


            /* Make candidate start of next club */
            frClub = frCand;
            frClub.sz = rgchClubBuffer;       /* Keep buffers separate */
            strcpy(frClub.sz, frCand.sz);

#ifdef DEBUG
            if (fVerbose)
                printf("member:<%s> %d occurances.\n", frCand.sz, frCand.coc);
#endif /*DEBUG*/
        }
    }   /* End while (more candidates) */

#ifdef DEBUG
    if (fVerbose)
        printf("** CLUB CLOSED ** count = %d, savings = %d <%s>\n", 
            frClub.coc, frClub.cbSavings, frClub.sz);
#endif /*DEBUG*/

    /* Check last club for worthwhile savings */
    if (frClub.cbSavings >= cbSaveMin)
    {
        SelectPhrase(frClub, pfileSave);
        cClub++;
        lTotal += frClub.cbSavings;
    }


    /*--------------------print-data---------------------*/
    if (fVerbose)
      fprintf(stderr,
       "Club %d %d gives %d keyphrases for an estimated savings of %ld bytes\n",
        cbSaveMin, cbClubMin, cClub, lTotal);


    /*---------------close-all-files---------------------------*/
    fclose(pfileRead);
    *plcbFileSave = ftell(pfileSave);
    fclose(pfileSave);

    /* Return number of phrases generated: */
    return (cClub);
}


/***************************************************************************
 *
 -  Name:        DcbConverge
 -
 *  Purpose:
 *    This function is used to compute the delta to the cbSaveMin
 *  parameter to get cInit to converge to cTarget.  Lots of hocus pocus.
 *
 *  Arguments:
 *    cInit  -   Current count of phrases
 *    cTarget -  Limit that count of phrases violates
 *    cbSize  -  Current cbSaveMin, used to scale size of delta
 *
 *  Returns:
 *    Value to be added to cbSaveMin for next club attempt.  This value
 *  will be negative if cbSaveMin should be reduced.
 *
 ***************************************************************************/
int DcbConverge(int cInit, int cTarget, int cbSize)
  {
  int dcb;

  dcb = ((cInit - cTarget) / 50);
  if ( dcb == 0 )
    dcb = (cInit > cTarget ? 1 : -1);
  return dcb * (1 + cbSize / 32);
  }



VOID GenerateKeyPhrases(szInput, szData, szOutput, cMaxNKeyPh)
char * szInput;
char * szData;
char * szOutput;
int cMaxNKeyPh;
/*-----------------------------------------------------------------------
|    Generates a key phrase list from list of candidates in szInput,
| using the club method, and writes them out to szOutput using 
| SelectPhrase().  Gets numbers to use from szData (if it exists --
| otherwise use defaults) except for when a valid phrase count is
| passed in cMaxNKeyPh.
|
|    Calls club() repeatedly with different values for cbClubMin and 
| cbSaveMin until club() returns the correct number of phrases generated.
| If we get into an infinite loop (by looping more than cLoopMax times),
| just use the best values received so far.
-----------------------------------------------------------------------*/
{
    FILE * pfileData = pfileNull;

    int cPhrases;
    int cbSaveMin;
    int cbClubMin;

    int cMinNKeyPh;

    int dcbSaveMin, dcbSaveMinOld;

    long lcbFile;

    /* Read in previous data from szData file, if any (otherwise set 
     * defaults) */

    if (pfileData == pfileNull)
    {
        cbSaveMin = cbSaveMinDefault;
        cbClubMin = cbClubMinDefault;
        if (cMaxNKeyPh == cNil)
            cMaxNKeyPh = cMaxNKeyPhDefault;
    }
    else
    {
        fscanf(pfileData, "%d\n%d\n", &cbSaveMin, &cbClubMin);
        if (cMaxNKeyPh == cNil)
            fscanf(pfileData, "%d", &cMaxNKeyPh);
        else
        {
            /* Adjust cbSaveMin and cbClubMin?? */
        }
        fclose (pfileData);
    }

    dcbSaveMin = 0;
    //cMinNKeyPh = (int) ((float) cMaxNKeyPh * 0.95);
    cMinNKeyPh = cMaxNKeyPh - (cMaxNKeyPh >> 4);

    /* While we don't have the right amount of phrases, or while
     * the output file is to big, we will do this loop and
     * adjust the phrase file.
     */
    while ((cPhrases = club(cbSaveMin, cbClubMin, szInput, szOutput, &lcbFile))
                     > cMaxNKeyPh
		       ||
	    cPhrases < cMinNKeyPh
		       ||
	    lcbFile >= 0xFFF0L )
    {

	dcbSaveMinOld = dcbSaveMin;

	if ( !FShowProgress( 301 ) )
	    return;

	/* Check for output file > 64K */
	if ( lcbFile >= 0xFFF0L && cPhrases <= cMaxNKeyPh )
	{
	    AssertF( cMaxNKeyPh > (int)((cPhrases * 0xFFF0L) / lcbFile) );
            cMaxNKeyPh = (int)((cPhrases * 0xFFF0L) / lcbFile);
            cMinNKeyPh = cMaxNKeyPh - (cMaxNKeyPh >> 4);
	    dcbSaveMin = DcbConverge( cPhrases, cMaxNKeyPh, cbSaveMin );
            cbSaveMin += dcbSaveMin;
	    continue;
	}


        /* Can't go beyond 1,1: */
        if (cbSaveMin == 1 && cbClubMin == 1 && cPhrases < cMinNKeyPh
	    && lcbFile < 0xFFF0)
            break;


        /* Adjust cbSaveMin and cbClubMin */
        if (cPhrases > cMaxNKeyPh)
	{
	    dcbSaveMin = DcbConverge(cPhrases, cMaxNKeyPh, cbSaveMin);
	    AssertF( dcbSaveMin > 0 );
	}
	else
	{
	    AssertF( cPhrases < cMinNKeyPh );
	    dcbSaveMin = DcbConverge(cPhrases, cMinNKeyPh, cbSaveMin);
	    AssertF( dcbSaveMin < 0 );

	    /* If we are not converging, then break */
	    if (dcbSaveMinOld > 0 && (-dcbSaveMin >= dcbSaveMinOld))
		break;
	}

        cbSaveMin = max(cbSaveMin + dcbSaveMin, 1);
    }

    AssertF( lcbFile < 0xFFF0 && cPhrases <= cMaxNKeyPh );
}


RC RcRemoveDuplicates (szInput, szOutput)
char * szInput;
char * szOutput;
  {
  FR fr;
  FILE * pfileIn;
  FILE * pfileOut;

  pfileIn = fopen (szInput, "rt");

  if (pfileIn == pNil)
    {
    // REVIEW:  Better error code?  Don't use fopen()!
    return rcFailure;
    }

  pfileOut = fopen (szOutput, "wt");

  fr.sz = rgchCandBuffer;

  while (FGetNextCandidate(&fr, pfileIn))
    {
    fputs (fr.sz, pfileOut);
    fputc ('\n', pfileOut);
    }

  fclose( pfileIn );
  fclose( pfileOut );

  return rcSuccess;
  }
