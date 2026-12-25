/* split.c
 *
 *    Program takes standard input, does specific processing to
 * it, and writes out to the two files given as command line
 * arguments.
 */

#define CC
#include <help.h>
#include <string.h>
#include <stdio.h>
#define pfileNull   ((FILE *) 0)

#define szDelim   " \t\n"

void cdecl main (int cArg, char ** rgszArg)
    {
    FILE * pfileMap, * pfileFiles;
    char szInput[1024];
    char * szId, * szFname;

    if (cArg != 3)
        {
        fprintf (stderr, "error:  Wrong number of arguments.\n");
        exit (1);
        }
    
    pfileMap = fopen (rgszArg[1], "w");
    pfileFiles = fopen (rgszArg[2], "w");

    if (pfileMap == pfileNull || pfileFiles == pfileNull)
        {
        fprintf (stderr, "error:  Could not open temporary file.\n");
        exit (1);
        }
      
    while (gets (szInput) != NULL)
        {
        if (szInput[0] == '\0')
            continue;

        /* if first character of input string is a delimiter, then,
         *   there is no ID number, just a file name. */
        if (strchr(szDelim, szInput[0]) != NULL)
            {
            szId = NULL;
            szFname = strtok (szInput, szDelim);
            }
        else
            {
            szId = strtok (szInput, szDelim);
            szFname = strtok (NULL, szDelim);
            if (szFname == NULL)
                {
                fprintf (stderr, "warning:  No file name for context id %s.\n",
                    szId);
                continue;
                }
            }
        
        /* First, write out context id.  If szFname has no page number, 
         * append "!1". */
        if (szId != NULL)
            {
            if (strchr (szFname, '!') == NULL)
                fprintf (pfileMap, "  %s\t%s!1\n", szFname, szId);
            else
                fprintf (pfileMap, "  %s\t%s\n", szFname, szId);
            }

        /* Now, remove page number, if any, and write to list of files. */
        fprintf (pfileFiles, "%s\n", strtok (szFname, "!"));
        }
    
    fclose (pfileMap);
    fclose (pfileFiles);
    }
