/* Backend.c
 *  
 *     Backend processor to phrase selection utility.
 */


#define H_ASSERT
#include "_makephr.h"


/* Large input buffer: */
char rgchBuffer[cchBuf];

VOID OutputPhrases(szInput, szOutput)
char * szInput;
char * szOutput;
/*   Reads in phrases from szInput file, removes 6 character length prefixes,
 * and outputs to szOutput.
 */
{
    FILE * pfileIn;
    FILE * pfileOut;
    char * szBuffer = rgchBuffer;

    pfileIn = fopen(szInput, "r");
    pfileOut = fopen(szOutput, "w");

    AssertF(pfileIn != pfileNull);
    AssertF(pfileOut != pfileNull);


    while (fgets(szBuffer, cchBuf, pfileIn) != szNull)
    {
        if (strlen(szBuffer) <= cchLengthPrefix)
            fprintf(stderr, "Bad length prefix: %s\n", szBuffer);
        else
            fprintf(pfileOut, szBuffer+cchLengthPrefix+1);
    }
    fclose (pfileIn);
    fclose (pfileOut);
}
