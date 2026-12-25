/* Stuff testing wants so we will put it in its very own file.
 */

#include "user.h"
#ifdef PMODE
#undef PASCAL
#define PASCAL _loadds pascal
#endif
#include "testing.h"

#ifdef PMODE
#undef PASCAL
#define PASCAL pascal
#endif

LONG API UserSeeUserDo(WORD wMsg, WORD wParam, LONG lParam)
/* effects: Generic entry point for testing stuff. 
 */
{
  switch (wMsg)
    {
      case SD_LOCALALLOC:
        /* Alloc lParam bytes using memory flags specified by wParam and
	 * return the handle. 
	 */
	return((LONG)(WORD)UserLocalAlloc(ST_USERSEEUSERDOALLOC,
                              wParam, LOWORD(lParam)));
        break;

      case SD_LOCALFREE:
        /* Free memory specified by wParam 
	 */
	return((LONG)(WORD)LocalFree((HANDLE)wParam));
        break;

      case SD_LOCALCOMPACT:
        /* Return the number of free bytes available.  lParam specifies how
	 * many bytes to compact.  
	 */
	return((LONG)(WORD)LocalCompact(LOWORD(lParam)));
        break;

      case SD_GETUSERMENUHEAP:
        /* Return the handle to the menu heap.  NULL if not available. 
	 */
	return((LONG)(WORD)hMenuHeap);
        break;

      case SD_GETCLASSHEADPTR:
        /* Get the pointer to the head of the linked list of Class structs */
	return((LONG)(WORD)pclsList);
	break;

      default:
        return(-1L);
    }

  return(0L);
}

