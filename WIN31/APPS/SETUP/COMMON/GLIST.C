/************************************************************
 *
 * glist.c - API to deal with general lists of objects
 *
 * ------------------------------------------------
 *
 * Modification history:
 *
 * 08/19/91 - VS - Wrote the first draft
 *
 ************************************************************
 */

/*-------- INCLUDE SECTION --------------------------------*/

#ifndef DOSONLY
   #include <windows.h>
#endif

#include <search.h>
#include <malloc.h>
#include <string.h>
#include <sys/types.h>

#include "sulib.h"

/*-------- DEFINES SECTION -------------------------------*/

#define BAD_RETURN(ErrValue)  {giGLErrorFlag=ErrValue;return(0);}
#define GOOD_RETURN(RetValue) {giGLErrorFlag=0;return(RetValue);}


extern void FAR fqsort(LPSTR ,size_t, size_t, int (FAR *)(LPSTR,LPSTR) );


/*-------- EXPORT SECTION --------------------------------*/

int giGLErrorFlag;               /* Exported variable which consists */
                                 /* of error code of last failure    */


/*-------- PRIVATE SECTION -------------------------------*/

/* Array of locators to working lists */

PRIVATE GL_TYPE_TAG ListPile[GL_MAX_LISTS];

PRIVATE GL_TYPE_TAG FAR *lpList;       /* Pointer to the current list */
PRIVATE LPFN lpfnUserCallBack = NULL ; /* Ptr to user defined callback*/
PRIVATE size_t  iSize;                 /* Size of objects for current list */


/* Our private prototypes for parameters validation       */

PRIVATE BOOL IsValidObjHandle(LHANDLE lhList, OHANDLE ohObject );
PRIVATE BOOL IsValidListHandle(LHANDLE lhList);

int FAR DefaultCallback (LPSTR elem1, LPSTR elem2);


/*-------- CODE : EXPORT FUNCTIONS -----------------------*/


/*
 * API Initialization function.
 * ----------------------------
 *
 * Fills array of lists locators by zeroes
 *
 */

int GLInitialize()
{
   INDEX i;

   for( i = 0; i < GL_MAX_LISTS; i++ )
   {
     ListPile[i].FirstObject = NULL;
     ListPile[i].ListType    = GL_UNUSED_LIST;
   }

   GOOD_RETURN(TRUE)

}


/*
 * API Finish function
 * -------------------
 *
 * Deallocates all memory allocated for lists in this session
 *
 */

int GLUnInitialize()
{
   INDEX i;


   for( i = 0; i < GL_MAX_LISTS; i++ )
     GLDestroyList( (LHANDLE) IND2HAND(i) );

   GOOD_RETURN(TRUE)

}
             

/*
 * CreateList
 * ----------------------------
 *
 * Create list locator on the first available place in locator array.
 * Allocates chunk of far heap with size given by caller.
 * Fills allocated memory by zeroes
 * Set fields in List locator 
 * 
 * Assume that list handle is it's index + 1. Doing that we are avoiding
 * NULL values in handle
 *
 */

LHANDLE GLCreateList(int iMaxObjects, int iObjectSize,
                      WORD wType )
{

  INDEX    iIndex, i;
  LHANDLE  lhList;
  LPSTR     lpPtr;
  int iSize;

  /* Find first available place in locators array   */
   
  for( iIndex=0 ; iIndex < GL_MAX_LISTS ; iIndex++)
   if ( ListPile[iIndex].ListType == GL_UNUSED_LIST )
      break;

  if ( iIndex >= GL_MAX_LISTS )
   BAD_RETURN(GL_TOO_MANY_LISTS)

  lhList = (LHANDLE) IND2HAND(iIndex);

  lpList = &ListPile[iIndex];

  /* Try to allocate far memory for the list. Calculating memory size
   * take into account that we use first byte of each object as used flag.
   */

  iSize = iMaxObjects * (iObjectSize+1);
  if ( ! (lpList->FirstObject = FALLOC(iSize)) )
   BAD_RETURN(GL_NO_MEMORY)

  /* Mark all elements of allocated array as empty  */

  lpPtr = lpList->FirstObject;
  for ( i=0; i < iMaxObjects ; i++,lpPtr+=(iObjectSize+1) )
   *lpPtr = (BYTE) GL_OBJECT_FREE;

  /* Set fields in locator                          */

  lpList->CurrentNumberObjects = 0;
  lpList->MaxObjects = iMaxObjects;
  lpList->ObjectSize = iObjectSize;

  /* If NULL was passed as list type - we'll ise GENERIC type */

  lpList->ListType   = ( wType ) ? wType : GL_GENERIC;

  GOOD_RETURN(lhList)

}

/*
 * Deallocating of list
 * ----------------------------
 *
 * Frees memory allocated for the list and empties it's locator
 *
 */

BOOL     GLDestroyList(LHANDLE lhList)
{

   INDEX iIndex;

   /* Validate  passed parameter               */

   if ( !IsValidListHandle(lhList))
      BAD_RETURN(GL_BAD_HANDLE)

   /* Calculate index of list locator          */

   iIndex = (INDEX) HAND2IND(lhList);
   lpList = &ListPile[iIndex];

   /* Free allocated for list contents memory  */

   FFREE(lpList->FirstObject);

   /* Mark locator as unused for future use    */

   lpList->FirstObject = NULL;
   lpList->ListType    = GL_UNUSED_LIST ;


   GOOD_RETURN(TRUE)

}


/*
 * Add object to existed list 
 * ----------------------------
 *
 * Validate list handle
 * Find first free element of list to place object.
 * Mark element of list as used and update counter
 * Move object conents from user supplied buffer
 * Calulate and return object handle
 *
 */


OHANDLE  GLAddObject(LHANDLE lhList, LPSTR lpObject)
{

   INDEX iIndex, iObjIndex, i;
   LPSTR  lpPtr, lpNewPtr;
   OHANDLE ohObject;
   int iObjectSize, iMaxObjects, iSize;

   /* Validate passed parameters             */

   if ( !IsValidListHandle(lhList) )
       BAD_RETURN(GL_BAD_HANDLE)

   iIndex = (INDEX) HAND2IND(lhList);
   lpList = &ListPile[iIndex];

   iObjectSize = lpList->ObjectSize ;


   /* If previously allocated memory is filled up to the end
    *  we will try to increase allocated memory for this list
    *  And after that use first place in added memory
    */


   if ( lpList->CurrentNumberObjects >= lpList->MaxObjects )
   {

        LPSTR lpTempPtr;

        /*  Try to reallocate more memory using granularity constant
         *  of 25%.
         */

        iMaxObjects = lpList->MaxObjects + ( lpList->MaxObjects >> 2 );

//        iMaxObjects = (int) ( lpList->MaxObjects *
//                           (1. + (float) GL_DEFAULT_GRANULARITY/100. )) ;

        iSize = iMaxObjects * (iObjectSize+1);

        if ( ! (lpNewPtr = FREALLOC(lpList->FirstObject,iSize)) )
           BAD_RETURN(GL_NO_MEMORY)

        iObjIndex = lpList->MaxObjects;

        lpList->MaxObjects = iMaxObjects;
        lpList->FirstObject = lpNewPtr;
        
        /* Init newly allocated objects to the "FREE" state. */
      
        lpTempPtr = lpPtr = lpNewPtr + (iObjectSize+1) * iObjIndex ;

        /* lpPtr and lpTempPtr now point to the first free object. */

        for (i=iObjIndex; i < iMaxObjects; i++,lpTempPtr+=(iObjectSize+1) )
          *lpTempPtr = (BYTE) GL_OBJECT_FREE;

   }
   else
   {
         /* Find the first place for added object */

         for (i=0, lpPtr=lpList->FirstObject;
                   i < lpList->MaxObjects;
                   i++,lpPtr+=(iObjectSize+1) )
            if ( *lpPtr == GL_OBJECT_FREE )
            {
                iObjIndex = i;
                break;
            }

         /* If we don't have free places - definetely mismatch of objects counter
          * and contents of list
          */

         if ( i >= lpList->MaxObjects )
            BAD_RETURN(GL_NO_MEMORY)

   }  /* Endif free space exist in list */


   /* Mark object as used and move new contents */

   *(lpPtr++) = GL_OBJECT_USED;

   if ( lpList->ListType == GL_STRINGS )
      iSize = MIN((lstrlen(lpObject)+1),lpList->ObjectSize);
   else
      iSize = lpList->ObjectSize;

   lmemcpy(lpPtr, lpObject, iSize);

   if ( lpList->ListType == GL_STRINGS )
     *(lpPtr+iSize-1) = '\0';

   lpList->CurrentNumberObjects++;

   ohObject = (OHANDLE) IND2HAND(iObjIndex);

   GOOD_RETURN(ohObject)

}



/*
 * DeleteObject
 * ------------
 *
 * Validate passed handles of list and object
 * Mark element of list as unused
 * Decrement counter in locator of list
 *
 */


BOOL     GLDeleteObject(LHANDLE lhList, OHANDLE ohObject)
{
   INDEX iIndex ;
   INDEX iObjIndex ;
   LPSTR  lpPtr;
   int iObjectSize;


   /* Validate passed parameters        */

   if ( !IsValidObjHandle(lhList,ohObject))
       BAD_RETURN(GL_BAD_HANDLE)


   /* Calculate indexes and pointers    */

   iIndex = (INDEX) HAND2IND(lhList);
   lpList = &ListPile[iIndex];

   iObjIndex = (INDEX) HAND2IND(ohObject);


   /* Get pointer to the needed object  */

   iObjectSize = lpList->ObjectSize ;
   lpPtr = lpList->FirstObject + ((iObjectSize+1) * iObjIndex );

   /* Mark element as unused and decrement counter */

   *lpPtr = 0;
   lpList->CurrentNumberObjects--;

   GOOD_RETURN(TRUE)

}


/*
 * GetObject
 * ---------
 *
 * Validate passed handles of list and object
 * Move object contents to the user's buffer
 *
 */

BOOL     GLGetObject(LHANDLE lhList, OHANDLE ohObject, LPSTR lpBuffer)
{
   INDEX iIndex ;
   INDEX iObjIndex ;
   LPSTR  lpPtr;
   int iObjectSize;


   /* Validate passed parameters             */

   if ( !IsValidObjHandle(lhList,ohObject))
       BAD_RETURN(GL_BAD_HANDLE)


   /* Calculate indexes and pointers         */

   iIndex = (INDEX) HAND2IND(lhList);
   iObjIndex = (INDEX) HAND2IND(ohObject);

   lpList = &ListPile[iIndex];

   /* Get pointer to the needed object       */

   iObjectSize = lpList->ObjectSize ;

   lpPtr = lpList->FirstObject + (iObjectSize+1) * iObjIndex ;

   /* Move object from list to user's buffer */

   lpPtr++;         /* Skip "used" flag */

   if ( lpList->ListType == GL_STRINGS )
      iSize = MIN((lstrlen(lpPtr)+1),lpList->ObjectSize);
   else
      iSize = lpList->ObjectSize;

   lmemcpy(lpBuffer, lpPtr, iSize);


   GOOD_RETURN(TRUE)

}


/*
 * UpdateObject
 * ------------
 *
 * Validate passed handles of list and object
 * Move new object contents from the user's buffer
 *
 */

BOOL     GLUpdateObject(LHANDLE lhList, OHANDLE ohObject, LPSTR lpObject)
{
   INDEX iIndex ;
   INDEX iObjIndex ;
   LPSTR  lpPtr;
   int   iObjectSize, iSize;


   /* Validate passed parameters             */

   if ( !IsValidObjHandle(lhList,ohObject))
       BAD_RETURN(GL_BAD_HANDLE)


   /* Calculate indexes and pointers         */

   iIndex = (INDEX) HAND2IND(lhList);
   iObjIndex = (INDEX) HAND2IND(ohObject);

   lpList = &ListPile[iIndex];

   /* Get pointer to the needed object       */

   iObjectSize = lpList->ObjectSize ;

   lpPtr = lpList->FirstObject + (iObjectSize+1) * iObjIndex ;

   /* Move object from user's buffer to list */

   lpPtr++;                                   /* Skip "used" flag */

   if ( lpList->ListType == GL_STRINGS )
      iSize = MIN((lstrlen(lpObject)+1),lpList->ObjectSize);
   else
      iSize = lpList->ObjectSize;

   lmemcpy(lpPtr, lpObject, iSize);

   if ( lpList->ListType == GL_STRINGS )
     *(lpPtr+iSize-1) = '\0';


   GOOD_RETURN(TRUE)

}




/*
 * GetNextObject
 * -------------
 *
 * Validate passed handles of list and object
 * Returns handle of next object in accordance with sort order
 * ( N.b. Using of customized sorting orders aka dynamic fetching in SQL
 *   SORT BY clause will be developed later VS )
 *
 */

OHANDLE GLGetNextObject(LHANDLE lhList, OHANDLE ohObject)
{
   INDEX iIndex ;
   INDEX iObjIndex ;
   LPSTR  lpPtr;
   int iObjectSize, iMaxObjects;


   /* Validate passed parameters             */

   if ( !IsValidListHandle(lhList) )
       BAD_RETURN(GL_BAD_HANDLE)


   /* Calculate necessary indexes            */

   iIndex = (INDEX) HAND2IND(lhList);
   iObjIndex = (INDEX) HAND2IND(ohObject);

   lpList = &ListPile[iIndex];


   /* Get attributes of the objects          */

   iObjectSize = lpList->ObjectSize ;
   iMaxObjects = lpList->MaxObjects;

   /* For this call object handle can be NULL. It means rewinding list
      from the beginning. Therefore if handle == 0 we set initial search
      index to 0, if not we set initial index to the next elemnt in the
      list after given
    */

   if ( !ohObject )
      iObjIndex = 0;
   else
      IND2HAND(iObjIndex++);

   /* Still want to validate passed parameters */

   if ( (iObjIndex < 0)  || (iObjIndex >= iMaxObjects) )
      BAD_RETURN(GL_BAD_HANDLE)

   /* Calculate address of search starting point*/

   lpPtr = lpList->FirstObject + (iObjectSize+1) * iObjIndex ;


   /* Loop until end of the list memory or first used element */

   for ( ; iObjIndex < iMaxObjects ; iObjIndex++, lpPtr+=(iObjectSize+1) )
      if ( *lpPtr != GL_OBJECT_FREE )
         break;

   /* Check if we did not find any object next to given */

   if ( iObjIndex >= iMaxObjects )
      BAD_RETURN(GL_LAST_HANDLE)


   GOOD_RETURN(iObjIndex+1)

}


/*
 * GLCountList
 * -----------
 *
 * Returns number of allocated objects for the given list
 *
 */

int      GLCountList(LHANDLE lhList)
{
   INDEX iIndex;

   /* Validate  passed parameter               */

   if ( !IsValidListHandle(lhList))
      BAD_RETURN(GL_BAD_HANDLE)

   /* Calculate index of list locator          */

   iIndex = (INDEX) HAND2IND(lhList);

   return(ListPile[iIndex].CurrentNumberObjects);

}



/*
 * GLSortList
 * -----------
 *
 * Sorts given list in the order defined by given callback function
 * or by default callback.
 * Callback should know that it will receive for comparison only used
 * elements of list. All unused elememts will be considered as maximal
 * elements and will go to the end of list.
 *
 */


int      GLSortList(LHANDLE lhList, LPFN lpfnCallBack)
{

   INDEX iIndex ;

   /* Validate passed parameters             */

   if ( !IsValidListHandle(lhList) )
       BAD_RETURN(GL_BAD_HANDLE)


   /* Calculate necessary indexes            */

   iIndex = (INDEX) HAND2IND(lhList);

   lpList = &ListPile[iIndex];
   lpfnUserCallBack = lpfnCallBack;
   iSize = lpList->ObjectSize;


   fqsort( lpList->FirstObject,
          (size_t) lpList->MaxObjects,
          (size_t) ( lpList->ObjectSize + 1 ),
          DefaultCallback);


}



/*------ CODE : PRIVATE FUNCTIONS ---------------------------*/

/*
 * Check if passed list handle is valid
 */

BOOL IsValidListHandle(LHANDLE lhList )
{

   INDEX iIndex = HAND2IND(lhList);

   if ( iIndex < 0 || iIndex >= GL_MAX_LISTS ||
        ListPile[iIndex].ListType == GL_UNUSED_LIST )
      return FALSE;

   return TRUE;

}

/*
 * Check if passed pair of handles are correct
 */


BOOL IsValidObjHandle(LHANDLE lhList, OHANDLE ohObject )
{
   INDEX iIndex = HAND2IND(lhList);
   INDEX iObjIndex = HAND2IND(ohObject);
   int   iObjectSize;
   LPSTR  lpPtr;

   if ( ! IsValidListHandle(lhList) ) 
      return FALSE;

   if ( iObjIndex < 0 || iObjIndex >= ListPile[iIndex].MaxObjects ||
        ! (lpPtr = ListPile[iIndex].FirstObject ) )
      return FALSE;

   iObjectSize = ListPile[iIndex].ObjectSize;

   lpPtr += (iObjectSize+1) * iObjIndex;

   if ( *lpPtr == GL_OBJECT_FREE )
      return FALSE;

   return TRUE;

}

/*
 * Our default sorting callback
 *
 */


int FAR DefaultCallback (LPSTR elem1, LPSTR elem2)
{
   int iRet;


   if ( *elem1 == GL_OBJECT_FREE )
      return 1;

   if ( *elem2 == GL_OBJECT_FREE )
      return -1;

   if ( lpfnUserCallBack )
      iRet = (*lpfnUserCallBack)(elem1+1,elem2+1);
   else
      iRet = lmemcmp(elem1+1,elem2+1,iSize);

   return iRet;

}


