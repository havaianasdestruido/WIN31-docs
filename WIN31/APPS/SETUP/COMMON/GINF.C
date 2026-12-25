/**********************************************************
 *
 * GINF.C - managing objects associated with .inf files
 * ----------------------------------------------------
 *
 *
 * Modification history
 *
 * 08/29/91 - VS - Wrote first draft
 *
 **********************************************************
 */

/*-------- INCLUDE SECTION --------------------------------*/

#ifndef DOSONLY
   #include <windows.h>
#else
   #include <malloc.h>
#endif

#include <string.h>
#include <sys/types.h>

#include "sulib.h"


/*-------- DEFINES SECTION -------------------------------*/

#define MAX_INF_ACTIVE     10
#define MAX_PATHES_ACTIVE  10

#define OEM_WILDCARD       "oem*.inf"

/*-------- IMPORT SECTION --------------------------------*/


/*-------- EXPORT SECTION --------------------------------*/

/**************************************************************************
 Global handles of lists ob objects and individual objects which are\
 important for us.
 **************************************************************************/

LHANDLE glhPathList = 0;    /* Global list of path objects                 */
LHANDLE glhFileList = 0;    /* Global list of files which we are installing*/
LHANDLE glhInfList  = 0;    /* Global list of processed .inf files         */
   
OHANDLE gohDiskPath = 0;    /* Handle of Windows setup disks path          */
OHANDLE gohStartPath = 0;   /* Handle of Windows start setup path          */
OHANDLE gohSetupInf = 0;    /* Handle of setup.inf unloadable file         */
OHANDLE gohSetupPath= 0;
OHANDLE gohSetupInfPath = 0; /* Handle to path where setup.inf lives       */
OHANDLE gohSetupSystemPath = 0;
OHANDLE gohDevPath = 0;     /* Hanlde to path where devices will be copied */
OHANDLE gohRealBootPath = 0; /* Handle to path where devices will also be
                                copied if the boot has been swapped.       */

/*-------- PRIVATE SECTION -------------------------------*/

PRIVATE OHANDLE ohDefaultInf = 0;         /* Current default inf object*/
PRIVATE OHANDLE ohLastLoadedInf = 0;      /* Last loaded inf object    */
PRIVATE OHANDLE ohMainInf = 0;            /* First loaded inf object   */


/*-------- CODE : EXPORT FUNCTIONS -----------------------*/

/*
 * InitializeInfList
 * -----------------
 *
 * Creates list of .inf objects.
 * Loads setup.inf into memory
 * Set necessary flags
 * Returns handle of inf object
 *
 */

OHANDLE InitializeInfList(OHANDLE ohSourcePath)
{

   char         szSetupPath[MAXFILESPECLEN];
   INF_NODE_TAG InfObject;
   PINF         pInf = NULL;


   glhInfList = GLCreateList(MAX_INF_ACTIVE, sizeof(INF_NODE_TAG), GL_INFS);
   if ( !(pInf=infGetDefault()) )
   {

     GLGetObject(glhPathList,ohSourcePath,(LPSTR) &szSetupPath);

     /* Nb: We have to use named constant here instead of literal */
     catpath(szSetupPath,"setup.inf");
     pInf = infOpen(szSetupPath);

   }

   strcpy(InfObject.szInfFileName,"setup.inf");

   InfObject.pinfLocation = pInf;
   InfObject.wFlags |= (GLI_LOADED | GLI_NOUNLOAD | GLI_MAIN);
   InfObject.ohSourcePath = ohSourcePath;

   /* Save loaded object as main and current defaulk              */

   ohMainInf = ohDefaultInf = GLAddObject(glhInfList,(LPSTR) &InfObject);
   AssertF(ohMainInf);

   return(ohDefaultInf);

}

/*
 * UnInitializeInfList
 * -------------------
 *
 * Deallocates all loaded .inf files except of main .in file
 * Destroys list of inf objects
 *
 */

BOOL    UnInitializeInfList()
{

   INDEX  i,n;
   OHANDLE ohInf;
   INF_NODE_TAG InfObject;


   n = GLCountList(glhInfList);
   ohInf = GLGetNextObject(glhInfList,0);


   for(i=0;i<n;i++,ohInf = GLGetNextObject(glhInfList,ohInf))
     if ( GLGetObject(glhInfList, ohInf, (LPSTR) &InfObject) )
       if ( !(InfObject.wFlags & GLI_MAIN) )
         infClose(InfObject.pinfLocation);

   GLDestroyList(glhInfList);
   glhInfList = 0;

   return TRUE;
       
}

/*
 * SetDefaultInfObject
 * -------------------
 *
 * Checks if required object is loaded if so returns
 * Checks if there is loaded non-main inf object and if so unload it
 * Load associated inf file and mark object
 * Returns previous default inf object
 *
 * N.b.: Passed 0 handle means using main inf object == setup.inf
 */

OHANDLE SetDefaultInfObject(OHANDLE ohInf)
{
  OHANDLE ohPrevDef;
  INF_NODE_TAG InfObject, InfObject1;
  
  /* Zero value default to predefined default object */
  if ( !ohInf )
   ohInf = ohMainInf;


  /* Get inf object by given handle                */
  if ( GLGetObject(glhInfList, ohInf, (LPSTR) &InfObject) )
  {

    /* Check may be it is loaded already           */
    if ( ! InfObject.pinfLocation )
    {
      /*
       * If no we want to unload previously loaded object.
       * This scheme probably can be changed in future but now I want
       * only not use additional memory if I don't need to.
       * We will never unload main ( setup.inf) object, because
       * 
       */
      if ( ! ohLastLoadedInf )
      {
        AssertE(GLGetObject(glhInfList, ohLastLoadedInf, (LPSTR) &InfObject1));

        /* May be it can not be unloaded          */
        if ( ! (InfObject1.wFlags & GLI_NOUNLOAD) )
        {
           infClose(InfObject1.pinfLocation);
           InfObject1.pinfLocation = NULL;
           InfObject1.wFlags &= ~GLI_LOADED;
           AssertE(GLUpdateObject(glhInfList, ohLastLoadedInf, (LPSTR) &InfObject));
        }
      }

      /* Finally load .inf file for fiven object   */
      InfObject.pinfLocation = infOpen(InfObject.szInfFileName);
      InfObject.wFlags |= GLI_LOADED;
      AssertE(GLUpdateObject(glhInfList, ohInf, (LPSTR) &InfObject));

      ohLastLoadedInf = ohInf;
    }

    /* Replace value of current inf object         */
    ohPrevDef = ohDefaultInf;
    ohDefaultInf = ohInf;

    infSetDefault(InfObject.pinfLocation);

  }
  else
    ohPrevDef = 0;

  return(ohPrevDef);

}

/*
 * GetDefaultInfObject
 * -------------------
 *
 * Returns current default inf object
 *
 */

OHANDLE GetDefaultInfObject(void)
{
   return(ohDefaultInf);
}

/*
 * GetInfListHandle
 * ----------------
 *
 * Returns our private handle to list inf objects
 *
 */
LHANDLE GetInfListHandle(void)
{
   return(glhInfList);
}

/*
 * AddAllOEMToList
 * ----------------
 *
 * Check the non-repeat entry flag to avoid duplicate entry
 * Reads from given directory all oem.* file names
 * For each file creates object in global list
 * Returns # of files found
 *
 */

int AddAllOEMToList(OHANDLE ohPath)
{

   static bEntered = FALSE;
   char   pszSourceSpec[MAXPATHLEN];
   FCB    fcbInfSearch;       // FCB for oem*.inf search
   BOOL   bFoundInf;          // flag indicating whether the last FF / FN
                              // succeeded in finding another oem .inf file
   INF_NODE_TAG InfObject;
   OHANDLE ohNewPath;
   
   int    iCount = 0;

   /* That is binary semaphore which prevents reentering this procedure */

   if ( bEntered )
      return 0;

   /* Get path from which we want load oem*.inf files          */

   AssertE(GLGetObject(glhPathList,ohPath,(LPSTR) &pszSourceSpec));

   /*  Set up wildcard search spec.                            */  
   catpath(pszSourceSpec, OEM_WILDCARD);   
      
   /* Are there any *.inf files to process?                    */  
   bFoundInf = DosFindFirst(& fcbInfSearch, pszSourceSpec,   
                                  ATTR_ALL_FILES);   
      
   /* Process all the *.inf files.                             */            
   while (bFoundInf)   
   {
      
      if ( ! lstrstri(EXCLUDE_INF_FILES,fcbInfSearch.szName) )
      {
         strcpy(InfObject.szInfFileName,fcbInfSearch.szName);
      
         /* Each loaded inf object gets default path-(will be A:\)*/
         ohNewPath = GLAddObject(GetPathListHandle(),(LPSTR) "");   
         AssertF(ohNewPath);   
      
         InfObject.ohSourcePath = ohNewPath;
         InfObject.pinfLocation = NULL;   
         InfObject.wFlags = 0;   
      
         AssertE(GLAddObject(glhInfList,(LPSTR) &InfObject));
      
         iCount++;
      }
      
      /* Look for the next .inf file.                 */
      bFoundInf = DosFindNext(& fcbInfSearch);   
   }
   
   bEntered = TRUE;

   return iCount;

}


/*
 * AddOEMToList
 * ----------------
 *
 * Add OEM with given name , which resides in given directory
 *  to the list of inf objects.
 * If file is already loaded address should(!) be passed. 
 *
 */

OHANDLE AddOEMToList(char *szInfName, OHANDLE ohPath, PINF pinfLoc)
{

   INF_NODE_TAG InfObject, InfObject1;
   OHANDLE oh;

   if (!*szInfName)
      return 0;

   strcpy(InfObject.szInfFileName,szInfName);

   InfObject.ohSourcePath = ohPath;
   InfObject.pinfLocation = pinfLoc;

   /* if it's loaded already - we want to repeat game with last loaded
    * inf object - the same as in SetdeafultInf
    */
   if ( pinfLoc )
   {
     if ( ohLastLoadedInf )
     {
       AssertE(GLGetObject(glhInfList, ohLastLoadedInf, (LPSTR) &InfObject1));   
   
       /* May be it can not be unloaded          */   
       if ( ! (InfObject1.wFlags & GLI_NOUNLOAD) )   
       {   
          infClose(InfObject1.pinfLocation);   
          InfObject1.pinfLocation = NULL;   
          InfObject1.wFlags &= ~GLI_LOADED;   
          AssertE(GLUpdateObject(glhInfList, ohLastLoadedInf, (LPSTR) &InfObject));
       }

      }
      InfObject.wFlags |= GLI_LOADED;

   }
   else
      InfObject.wFlags = 0;

   /* Now we can add newly created object to the list */

   AssertE(oh = GLAddObject(glhInfList,(LPSTR) &InfObject));

   /* If it was loaded we consider this object as last loaded */

   if ( pinfLoc && oh )
      ohLastLoadedInf = oh;

   return oh;

}



/*
 * InitializePathList
 * ------------------
 *
 * Creates global list for pathes
 *
 */

LHANDLE InitializePathList(void)
{
   glhPathList = GLCreateList(MAX_PATHES_ACTIVE,MAXPATHLEN+1,GL_STRINGS);

   return glhPathList;
}

/*
 * GetPathListHandle
 * -----------------
 *
 * Returns our private handle to list path objects
 *
 */
LHANDLE GetPathListHandle(void)
{
   return(glhPathList);
}


