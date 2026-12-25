/* rtfmem.c
 *
 *   Quick and dirty memory layer to avoid memory fragmentation.
 * This layer will return a pointer to a large static buffer, if
 * it is unused and big enough.  Otherwise, it will call malloc()
 */


#include "_rtf.h"

#include <malloc.h>
#include <memory.h>
#include <string.h>


AssertData

#define cchMax    1024

static char rgchGlobalBuffer[cchMax];
BOOL fRTFBufferFree = fTrue;            /* Is global buffer free? */

#ifdef FAILALLOC
char szIn[20];
#endif /* FAILALLOC */

PV PvAlloc(cb)
unsigned int cb;
{
  PV pv;

  if (!fRTFBufferFree || cb > cchMax)
  {
#ifdef FAILALLOC
    printf("\nFail? ");
    if (*gets(szIn) != '\0')
      return pNil;
#endif /* FAILALLOC */
    pv = malloc( cb );
    return pv;
  }
  fRTFBufferFree = fFalse;
  return rgchGlobalBuffer;
}



VOID  FreePv(pv)
PV pv;
{
  if (pv == rgchGlobalBuffer)
    fRTFBufferFree = fTrue;
  else
    free(pv);
}



PV PvReallocPv(pv, cb)
PV pv;
unsigned int cb;
{
  PV pvNew;

  if (pv == rgchGlobalBuffer)
    if (cb < cchMax)
      return pv;
    else
    {
      pvNew = PvAlloc( cb );
      memcpy( pvNew, pv, cchMax );
      FreePv( pv );
      return pvNew;
    }

#ifdef FAILALLOC
  printf("\nFail? ");
  if (*gets(szIn) != '\0')
    return pNil;
#endif /* FAILALLOC */

  pvNew = realloc( pv, cb );
  return pvNew;
}


SZ SzDup( sz )
SZ sz;
  {
  PV pv = PvAlloc( strlen( sz ) + 1 );

  if (pv != pNil)
    strcpy( pv, sz );
  return pv;
  }
