/***************************************************************************
 *  GETVER.C
 *
 *      Extracts version information needed for setup.inf files.
 *
 ***************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>

#define  LIB                     /* Don't forget this for DOS .LIB versions!!! */
#include "..\ver.h"

#define pszBANNER_TEXT \
"Microsoft (R) File Version Extraction Utility  Version 1.00\n" \
"Copyright (C) Microsoft Corp 1990-1991.  All rights reserved.\n\n"


/*  main
 *      Tests the Version Stamping API.
 */
int main(int argc,char **argv)
{
   char *pFileSpec;
   DWORD dwResLen;
   DWORD dwResOffset;
   VS_VERSION *pVersion;
   BOOL bRetValue;
   char szBase37[8];
   struct find_t MyFCB;       /* Need an FCB for findfirst/findnext */

   /* Get the filename */

   if (argc > 1)
      pFileSpec = argv[1];
   else {
      printf(pszBANNER_TEXT);
      printf("getver {filespec} where file spec can include wildcards.\n");
      exit(-1);
   }
   if ( _dos_findfirst(pFileSpec,_A_NORMAL,&MyFCB) ) {
      printf("\nInvalid filespec given.\n");
      exit(-1);
   }
   printf("\nFileName    =   PrimaryVer, SecondaryVer\n");
   printf("------------------------------------------\n");

   do {
      /* Get the resource length */
      dwResLen = GetFileResourceSize(MyFCB.name, VS_FILE_INFO, VS_VERSION_INFO,
                                     &dwResOffset);

      /* Allocate some memory for this structure */
      pVersion = malloc(LOWORD(dwResLen));

      /* Now read the resource */
      bRetValue = GetFileResource(MyFCB.name, VS_FILE_INFO, VS_VERSION_INFO,
                                  dwResOffset, dwResLen, (LPSTR)pVersion);
      // Now show the results.

      if ( bRetValue ) {
         printf("%s=",MyFCB.name);
         Base37ToString(szBase37, pVersion->b37Version, B37_PADDED);
         printf("%s,", szBase37);
         Base37ToString(szBase37, pVersion->b37SecondaryVersion, B37_PADDED);
         printf("%s,\n", szBase37);
      }
      else
         printf("%s   Not version stamped.\n",MyFCB.name);

   } while(! _dos_findnext(&MyFCB) );

   return 0;
}

