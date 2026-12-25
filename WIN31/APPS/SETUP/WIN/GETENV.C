/*
** getenv.c - Get an environment variable.
*/

#include "winenv.h"
#include "..\common\sulib.h"

#define MAX_VAR_NAME_LEN   128


LPSTR PUBLIC lgetenv(LPSTR lpszName)
{
   LPSTR lpszEnv, lpszEqual;
   int nVarNameLen, nEntrySize, nLHSLen;
   char pszNameBuf[MAX_VAR_NAME_LEN];

   // Make sure this variable name will fit into our buffer.
   if ((nVarNameLen = lstrlen(lpszName)) >= MAX_VAR_NAME_LEN)
      return(NULL);

   // Get the environment table's address.
   lpszEnv = GetDOSEnvironment();

   if (lpszEnv && lpszName)
   {
      for ( ; *lpszEnv; lpszEnv += nEntrySize)
      {
         // How big is this environment table entry?
         nEntrySize = lstrlen(lpszEnv) + 1;

         // Look for the '=' delimiter.
         if (! (lpszEqual = lstrchr(lpszEnv, EQUAL)))
            continue;

         // Is this entry's left-hand side the appropriate length?
         if ((nLHSLen = lpszEqual - lpszEnv) != nVarNameLen)
            continue;

         // Is this entry's left-hand side the variable we're looking for?

         MyLstrcpyn(pszNameBuf, lpszEnv, nVarNameLen);

         if (! lstrcmpi(lpszName, pszNameBuf))
            // Yes.  Return the right-hand side.
            return(lpszEqual + 1);
      }
   }

   return(NULL);
}


