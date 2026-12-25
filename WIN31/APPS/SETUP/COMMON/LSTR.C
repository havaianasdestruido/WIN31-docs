//
// lstr.c - FAR string functions.
//

#include <ctype.h>

#ifndef DOSONLY
#include <windows.h>
#endif

#include "sulib.h"


#ifdef DOSONLY

/*
** int lstrlen(LPSTR lpsz);
**
** strlen() with FAR pointer.
**
** Arguments:  like strlen()
**
** Returns:    int - like strlen()
**
** Globals:    none
*/
int lstrlen(LPSTR lpsz)
{
   register int i;

   for (i = 0; lpsz[i]; i++)
      ;

   return(i);
}


/*
** LPSTR lstrcpy(LPSTR lpszDest, LPSTR lpszSource);
**
** strcpy() with FAR pointers.
**
** Arguments:  like strcpy()
**
** Returns:    LPSTR - like strcpy()
**
** Globals:    none
*/
LPSTR lstrcpy(LPSTR lpszDest, LPSTR lpszSource)
{
   LPSTR lpsz = lpszDest;

   while (*lpsz++ = *lpszSource++)
      ;

   return(lpszDest);
}


/*
** LPSTR lstrcat(LPSTR lpszFirst, LPSTR lpszSecond);
**
** strcat() with FAR pointers.
**
** Arguments:  like strcat()
**
** Returns:    LPSTR - like strcat()
**
** Globals:    none
*/
LPSTR lstrcat(LPSTR lpszFirst, LPSTR lpszSecond)
{
   lstrcpy(lpszFirst + lstrlen(lpszFirst), lpszSecond);

   return(lpszFirst);
}


/*
** int lstrcmp(LPSTR lpszFirst, LPSTR lpszSecond);
**
** strcmp() with FAR pointers.
**
** Arguments:  like strcmp()
**
** Returns:    int - like strcmp()
**
** Globals:    none
*/
int lstrcmp(LPSTR lpszFirst, LPSTR lpszSecond)
{
   int nRet = 0;

   while (! (nRet = (unsigned char)(*lpszFirst)
                    - (unsigned char)(*lpszSecond)) &&
          *lpszSecond)
   {
      lpszFirst++;
      lpszSecond++;
   }

   if (nRet < 0)
      nRet = -1;
   else if (nRet > 0)
      nRet = 1;

   return(nRet);
}

/*
** int lstrcmpi(LPSTR lpszFirst, LPSTR lpszSecond);
**
** strcmpi() with FAR pointers.
**
** Arguments:  like strcmpi()
**
** Returns:    int - like strcmpi()
**
** Globals:    none
*/
int lstrcmpi(LPSTR lpszFirst, LPSTR lpszSecond)
{
   int nRet = 0;

   while (! (nRet = (unsigned char)toupper(*lpszFirst)
                    - (unsigned char)toupper(*lpszSecond)) &&
          *lpszSecond)
   {
      lpszFirst++;
      lpszSecond++;
   }

   if (nRet < 0)
      nRet = -1;
   else if (nRet > 0)
      nRet = 1;

   return(nRet);
}

#endif


/*
** int lstrcmpni(LPSTR lpszFirst, LPSTR lpszSecond, int nCount);
**
** strcmpni() with FAR pointers.
**
** Arguments:  like strcmpni()
**
** Returns:    int - like strcmpni()
**
** Globals:    none
*/
int lstrcmpni(LPSTR lpszFirst, LPSTR lpszSecond, int nCount)
{
   int nRet = 0;

   if (nCount <= 0)
      return(nRet);

   while (nCount &&
          ! (nRet = (unsigned char)toupper(*lpszFirst)
                    - (unsigned char)toupper(*lpszSecond)) &&
          *lpszSecond)
   {
      lpszFirst++;
      lpszSecond++;
      nCount--;
   }

   if (nRet < 0)
      nRet = -1;
   else if (nRet > 0)
      nRet = 1;

   return(nRet);
}


#pragma message("\n***** lstrchr() is NOT DBCS-aware. *****\n")

/*
** LPSTR lstrchr(LPSTR lpsz, char ch);
**
** strchr() with far pointers.
**
** Arguments:  like strchr()
**
** Returns:    LPSTR - like strchr()
**
** Globals:    none
*/
LPSTR lstrchr(LPSTR lpsz, char ch)
{
   while (*lpsz && *lpsz != ch)
      lpsz++;

   if (*lpsz == ch)
      return(lpsz);

   return(NULL);
}


/*
** LPSTR MyLstrcpyn(LPSTR lpszDest, LPSTR lpszSource, int nCount);
**
** Like strcpy(), but the copy is limited to nCount bytes.  The destination
** string is always null-terminated.
**
** Arguments:  like strncpy()
**
** Returns:    LPSTR - like strncpy()
**
** Globals:    none
**
** N.b., this function actually behaves quite differently than strncpy()!  It
** does NOT pad out the destination buffer with null characters, and it
** ALWAYS null terminates the destination buffer.
**
*/
LPSTR MyLstrcpyn(LPSTR lpszDest, LPSTR lpszSource, int nCount)
{
   LPSTR lpszStart = lpszDest;

   nCount++;
   while (--nCount && (*lpszDest++ = *lpszSource++))
      ;

   if (! nCount)
      *lpszDest = '\0';

   return(lpszStart);
}

/*
** LPSTR lstrstri(LPSTR lpszSrc, LPSTR lpszSearchStr);
**
** Like strstr(). The destination and source strings are always
** null-terminated.
**
** Arguments:  like strstr()
**
** Returns:    LPSTR or NULL
**
** Globals:    none
**/

LPSTR lstrstri(LPSTR lpszSrcStr, LPSTR lpszSearchStr)
{
   unsigned len;              // Get length of search string.
   LPSTR    lpszEndPtr;

   lpszEndPtr = lpszSrcStr + lstrlen(lpszSrcStr);

   len = lstrlen(lpszSearchStr);

   while (! ISEOL(*lpszSrcStr))
   {
      if (! lstrcmpni(lpszSrcStr, lpszSearchStr, len))
         return(lpszSrcStr);

      lpszSrcStr = OFFSET(AnsiNext(lpszSrcStr));

      if ( (unsigned) (lpszEndPtr - lpszSrcStr ) < len )
         break;

   }

   return(NULL);
}

/*
** lmemcpy(LPSTR lpDest, LPSTR lpSource, int nCount);
**
** Analog of CRT fmemmove function to copy buffer in far memory.
**
**/
LPSTR lmemcpy(LPSTR lpDest, LPSTR lpSource, int nCount)
{

_asm{
      cld
      lds  si,lpSource
      les  di,lpDest
      mov  cx,nCount
      rep  movsb
    }

 return(lpDest);
}

/*
** lmemcpyb(LPSTR lpDest, LPSTR lpSource, int nCount);
**
** Analog of lmemcpy but copy begins from the last byte and proceeds
** in revers direction
**
**/
LPSTR lmemcpyb(LPSTR lpDest, LPSTR lpSource, int nCount)
{

_asm{
      lds  si,lpSource
      les  di,lpDest
      mov  cx,nCount
      mov  ax,cx
      dec  ax
      add  ax,si
      mov  si,ax
      mov  ax,cx
      dec  ax
      add  ax,di
      mov  di,ax
      std
      rep  movsb
      cld
    }

 return(lpDest);
}


/*
** lmemcmp(LPSTR lpDest, LPSTR lpSource, int nCount);
**
** Analog of CRT fmemcmp function to copy buffer in far memory.
**
**/
int lmemcmp(LPSTR lpDest, LPSTR lpSource, int nCount)


{
   int nReturnCode;

   _asm
   {
      pushf                      ; Save work registers.
      push  ds
      push  si
      push  es
      push  di

      lds   si, lpDest           ; Initialize string pointers.
      les   di, lpSource

      mov   cx, nCount           ; Length of buffers to compare.
      cld                        ; Scan forward.
      repz  cmpsb                ; Look for the first non-match.

      mov   nReturnCode, 0       ; Return 0 if no non-matches found.
      jz    Done

      mov   nReturnCode, 1       ; return 1 if first operand is above

      mov   ah,byte ptr [si]     ; compare non-match bytes
      cmp   ah,byte ptr [di]
      ja    Done                 ; !! non-signed comparison
      
      mov   nReturnCode, -1      ; Return -1 if any first is lower.

Done:
      pop   di                   ; Restore work registers.
      pop   es
      pop   si
      pop   ds
      popf
   }

   return(nReturnCode);
}

/*
** memsearch
**
** Search for given element in the given array.
** If found returns address of found element in array
** If not - returns NULL - doesn't add element if not found
**
*/
void *memsearch(void *lpString, void *lpBase, int nCount, int width,
                 BOOL ( *fnComp)(void *,void *))
{
   register int i = 0;
   char         *lPtr;

   /* Walk through array comparing elements         */

   lPtr = lpBase;
   for ( i=0; i < nCount; i++, lPtr += width)
      if ( !fnComp(lpString,lPtr) )
         break;

   /* return NULL if not found and pointer if found */

   return ( (i >= nCount) ? NULL : lPtr);
}

