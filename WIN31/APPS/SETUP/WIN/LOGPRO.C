/***************************************************************************

MODULE: LogPro.c

    Routines for logging profile string writes.  allows multiple writes to
    be logged and then written all at once.


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:


***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "logpro.h"

#define FALLOC(n)    (VOID FAR *)MAKELONG(0, GlobalAlloc(GPTR, (DWORD)n))
#define FFREE(n)     GlobalFree((HANDLE)HIWORD((LONG)n))



/***************************************************************************
 * 
 * LPLOG_ENTRY PUBLIC LogProfileWrite(LPLOG_ENTRY lproot, 
 *				      LPSTR szSection, 
 *				      LPSTR szKey, 
 *				      LPSTR szValue, 
 *				      LPSTR szIniFile)
 *
 * insert a profile write entry onto the list of entries.  maintains the
 * order of the list so that writes with the same section, key pairs occur
 * in the proper order.
 *
 * in:
 *	lproot	pointer to the list of profile write entries
 *	...	standard WritePrivateProfile() parameter list
 *
 * returns:
 *	pointer to the start of the profile log list
 *	NULL	out of memory situation, old list is freed.  in this
 *		case the caller should abort the writing of the list
 *
 **************************************************************************/

LPLOG_ENTRY PUBLIC LogProfileWrite(LPLOG_ENTRY lproot, LPSTR szSection, LPSTR szKey, LPSTR szValue, LPSTR szIniFile)
{
	LPLOG_ENTRY lp, lpnew, lptrail;

	lpnew = FALLOC(sizeof(LOG_ENTRY));

	if (!lpnew) {			// out of memory
		DPRINTF(("alloc  failed\n"))
		FreeProfileLog(lproot);
		return NULL;		// we have failed
	}

	lstrcpy(lpnew->szSection, szSection);
	lstrcpy(lpnew->szKey, szKey);
	lstrcpy(lpnew->szValue, szValue);
	lstrcpy(lpnew->szIniFile, szIniFile);

	lpnew->lpNext = NULL;		// terminate the list

	DPRINTF(("LogProfileWrite(%ls %ls %ls %ls)\n", szSection, szKey, szValue, szIniFile))

	// here we have to insert this at the end of the list
	// because the order of the entries are important

	if (lproot) {			// does the list exist yet?
		DPRINTF(("add to list\n"))

		lptrail = lproot;

		lp = lproot->lpNext;

		while (lp) {
			lptrail = lp;	// keep a pointer one behind
			lp = lp->lpNext;
		}

		lptrail->lpNext = lpnew;

		return lproot;

	} else {

		DPRINTF(("new list\n"))

		return lpnew;		// new list, this is the first element
	}

}


/**************************************************************************
 *
 * BOOL PUBLIC WriteProfileLog(LPLOG_ENTRY lptr)
 * 
 * write out the profile log
 *
 **************************************************************************/

BOOL PUBLIC WriteProfileLog(LPLOG_ENTRY lptr)
{
	LPLOG_ENTRY lptemp;
   LPSTR       psz;

	DPRINTF(("writeprofilelog\n"))

	while (lptr) {

		lptemp = lptr;

		lptr = lptr->lpNext;

      if ( lptemp->szValue[0] )
         psz = lptemp->szValue;
      else
         psz = NULL;

		WritePrivateProfileString(lptemp->szSection, lptemp->szKey, psz, lptemp->szIniFile);
		DPRINTF(("WritePrivateProfileString(%ls, %ls, %ls, %ls)\n", (LPSTR)lptemp->szSection, (LPSTR)lptemp->szKey, psz, (LPSTR)lptemp->szIniFile))

//		FFREE(lptemp);
	}

	return TRUE;
}


/**************************************************************************
 *
 * BOOL PUBLIC FreeProfileLog(LPLOG_ENTRY lptr)
 * 
 * free the profile log (aborts the write operation)
 *
 **************************************************************************/

BOOL PUBLIC FreeProfileLog(LPLOG_ENTRY lptr)
{
	LPLOG_ENTRY lptemp;

	DPRINTF(("freeprofilelog\n"))

	while (lptr) {

		lptemp = lptr;

		lptr = lptr->lpNext;

		FFREE(lptemp);
	}

	return TRUE;
}
