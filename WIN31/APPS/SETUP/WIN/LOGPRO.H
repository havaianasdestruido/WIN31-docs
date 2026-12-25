/****************************************************************************
 *
 * logpro.h
 *
 * routines for logging profile string writes.  allows multiple writes to
 * be loged and then written all at once.
 *
 ****************************************************************************/

// initalize the list

#define InitProfileLog()	((LPLOG_ENTRY)NULL)

// add to the list

LPLOG_ENTRY PUBLIC LogProfileWrite(LPLOG_ENTRY lptr, LPSTR szSection, LPSTR szKey, LPSTR szValue, LPSTR szIniFile);

// commit the list

BOOL PUBLIC WriteProfileLog(LPLOG_ENTRY lptr);

// free the list

BOOL PUBLIC FreeProfileLog(LPLOG_ENTRY lptr);


