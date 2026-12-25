

#define CC
#include <help.h>
#include <stdio.h>
#include <string.h>
#define pfileNull     ((FILE *) 0)


void cdecl main (void)
/*  Reads in a list of file names from stdin.  If that file exists
 * in either the current directory or a subdirectory given by its
 * extention, write it out (with path name) to stdout.  If it doesn't
 * exist, write error message to stderr.
 */
{
    char szFileName[50], szExtFileName[60];
    char * szExt;
    FILE * pfile;

    while (gets(szFileName) != NULL)
    {
        if ((pfile = fopen (szFileName, "r")) != pfileNull)
        {
            printf ("%s\n", szFileName);
            fclose (pfile);
            continue;
        }
        if ((szExt = strchr (szFileName, '.')) != NULL)
        {
            strcpy (szExtFileName, szExt + 1);
            strcat (szExtFileName, "\\");
            strcat (szExtFileName, szFileName);
            if ((pfile = fopen (szExtFileName, "r")) != pfileNull)
            {
                printf ("%s\n", szExtFileName);
                fclose (pfile);
                continue;
            }
        }

        fprintf (stderr, "error:  Could not find file %s.\n", szFileName);
    }
}
