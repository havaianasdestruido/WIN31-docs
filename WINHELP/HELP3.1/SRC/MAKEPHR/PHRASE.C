/* phrase.c
 */


#include "_makephr.h"
#include "phrase.h"



/*-----------------------------------------------------------------------
|  Name:    CbSaveCchC()                                                |
|  Purpose:     To calculate the savings expected from compressing out a|
|       string given its length and number of occurences.               |
|  Usage:                                                               |
|       Arguments are Length of string and Count of occurences, both int| 
|  Method:                                                              |
|  Each phrase, when compressed is represented in the keyphrase table   |
|  (with an extra length byte) and is replaced in the plaintext by two  |
|  bytes.  Hence, the formula for calculating savings is as follows:    |
|      c = count of occurences                                          |
|      cch = length of string                                           |
|      1 = one byte for index into keyphrase array                      |
|      2 = two bytes per keyphrase magic cookie                         |
|      cost of keyphrase = cch + 2*c + 1                                |
|      benefit of keyphrase = cch * c                                   |
|      savings = benefit - cost = cch * (c - 1) - 2c - 1                |
|  Note: keyphrases may be a maximum of 255 bytes long, due to storage  |
|      of their lengths in a byte.                                      |
|  Returns: predicted savings according to above formula                |
-----------------------------------------------------------------------*/
int CbSaveCchC(cch, c)
int       cch;
int       c;
{
   if (cch < 2)
      return 0;
   else
      return (cch * (c-1) - 2*c - 1);
}



void SelectPhrase(fr, pfile)
FR fr;
FILE * pfile;
/*    This function puts the given phrase into the list of phrases
 * to suppress.  The file argument is the file to save the phrases in.
 *    First, one trailing space is removed, if present, from the end
 * of the string.  This is because, in the phrase replacement algorithm,
 * phrases from the list with trailing spaces added are available for
 * free.
 *    Then, six characters are added to the beginning of each phrase,
 * five characters of length information (padded with zeroes), and a
 * space.  This information will be removed before the final stage; it
 * is just inserted here to allow sorting strings by length.  The length
 * stored is cchMaxPhrase - fr.cch so that phrases will be sorted in 
 * order of decreasing length.
 */
{
    /* If phrase contains a trailing space, we remove it, but
     * only if the resulting phrase is longer than 2 characters.
     */
    if (fr.sz[fr.cch - 1] == ' ' && fr.cch > 3)
        fr.sz[--fr.cch] = chNil;
    
    fprintf( pfile, "%s\n", fr.sz );
}
