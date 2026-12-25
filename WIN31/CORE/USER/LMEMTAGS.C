/*************************************************************************/
/**									**/
/**	This file contains all the routines required to find out the    **/
/**	the usage of USER's Data segment;				**/
/**	    The idea is to add a tag to every object that gets 	        **/
/**	allocated in USER's DS;						**/
/**									**/
/**	Author:	Sankar							**/
/**	Date:	04/02/1990						**/
/**	(C) 1990 Microsoft Corpn;  					**/
/**									**/
/*************************************************************************/

/**  
 ** NOTE: This file is not required for building the retail version of USER.
 **/
#ifdef DEBUG
#define  NO_LOCALOBJ_TAGS
#include "user.h"

#define		TAGSIZE		sizeof(long)
#define		LA_MOVEABLE	2

/*
 * REMEBER: 
 *        if(hMem & LA_MOVEABLE) is TRUE, it must be a handle to a 
 *                                        moveable object.
 *	  else  it must be fixed;
 */

/*******************************************
  LocalHandle() is not used anywhere in USER
  LocalLock() is not used on a fixed object in USER; If so, catch it!
********************************************/

#undef UserLocalAlloc

HANDLE  FAR  PASCAL  UserLocalAlloc(wTagId, wFlags, wSize)

WORD	wTagId;
WORD	wFlags;
WORD	wSize;

{
  HANDLE  hMem;
  PSTR	  locPtr;

  /* Allocate the required memory + Tag size */
  if(!(hMem = LocalAlloc(wFlags, wSize + TAGSIZE)))
      return((HANDLE)NULL);	/* USER's DS is full, might want to take 
      				 * some action here in later versions
				 */
  if(!(locPtr = LocalLock(hMem)))
      return((HANDLE)NULL);

  /* Assign the Tag Info */
  *locPtr = (BYTE)wTagId;

  LocalUnlock(hMem);
  
  /* Check if what is allocated is FIXED memory */
  if(!((WORD)hMem & LA_MOVEABLE))
      hMem = (HANDLE)(locPtr + TAGSIZE);

  return(hMem);
}

PSTR	FAR	PASCAL	UserLocalLock(hMem)

HANDLE	hMem;

{
  PSTR	locPtr;

  /* Check if it is Moveable; */
  if((WORD)hMem & LA_MOVEABLE)
    {
      /* It is moveable; So, lock it */
      if(!(locPtr = LocalLock(hMem)))
          return(NULL);
      return((PSTR)(locPtr + TAGSIZE));
    }
/*****
  else
    Report this case as an error; USER should not LocalLock() a fixed obj.
*****/
  return((PSTR)hMem); /* It is Fixed; So, return the same */
}

BOOL	FAR	PASCAL	UserLocalUnlock(hMem)

HANDLE	hMem;

{
  /* Check if this is MOVEABLE; */
  if((WORD)hMem & LA_MOVEABLE)
      return(LocalUnlock(hMem));  /* Just unlock it */
/******
  else
      Report an error; USER need not LocalUnlock() a fixed obj;
******/
  return(0);	/* For Fixed blocks no need to unlock them */
}

HANDLE	FAR	PASCAL	UserLocalFree(hMem)

HANDLE	hMem;

{
  if (!hMem)
      /* Catch the case of freeing a null handle */
      return(hMem);

  /* Check if this is a fixed block */
  if(!((WORD)hMem & LA_MOVEABLE))
      hMem = (HANDLE)((PSTR)hMem - TAGSIZE);  /* Get the true handle */
  return(LocalFree(hMem));
}

HANDLE	FAR	PASCAL	UserLocalReAlloc(hMem, wBytes, wFlags)

HANDLE	hMem;
WORD	wBytes;
WORD	wFlags;

{
  /* Check if this is a fixed block */
  if(!((WORD)hMem & LA_MOVEABLE))
      hMem = (HANDLE)((PSTR)hMem - TAGSIZE);  /* Get the true handle */
  /* Check if the caller wants to Free/Discard the memory */
  if(wBytes != 0)
      wBytes += TAGSIZE;
  /* NOTE:- if wBytes == 0, it is a special case */
  if(!(hMem = LocalReAlloc(hMem, wBytes, wFlags)))
      return(NULL);
  /* Check if it is a fixed block */
  if(!((WORD)hMem & LA_MOVEABLE))
      hMem = (HANDLE)((PSTR)hMem + TAGSIZE);
  return(hMem);
}

WORD	FAR	PASCAL	UserLocalSize(hMem)

HANDLE	hMem;

{
  /* Check if this is a fixed block */
  if(!((WORD)hMem & LA_MOVEABLE))
      hMem = (HANDLE)((PSTR)hMem - TAGSIZE);  /* Get the true handle */
  return(LocalSize(hMem) - TAGSIZE);
}

#endif



