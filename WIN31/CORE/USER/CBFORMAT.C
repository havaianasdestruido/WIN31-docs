/****************************************************************************/
/*									    */
/*  CBFORMAT.C -							    */
/*									    */
/*	Clipboard Format Management Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  FindClipFormat() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

PCLIP FAR FindClipFormat(WORD format)
{
  CLIP *pClip;
  int  iFmt;

  if (format != 0 && (pClip = pClipboard) != NULL)
    {
      for (iFmt=cNumClipFormats; iFmt-- != 0; )
	{
	  if (pClip->fmt == format)
	      return(pClip);

	  pClip++;
	}
    }
  return(NULL);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  IsClipboardFormatAvailable() -					    */
/*									    */
/*--------------------------------------------------------------------------*/


BOOL API IsClipboardFormatAvailable(register WORD fmt)
{
    return (FindClipFormat(fmt) != NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetClipboardFormatName() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IGetClipboardFormatName(fmt, lpchBuffer, cchMax)

register WORD fmt;
LPSTR	      lpchBuffer;
int	      cchMax;

{
  return(((WORD)fmt < 0xBFFF ? 0 : GetAtomName((ATOM)fmt, lpchBuffer, cchMax)));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CountClipboardFormats() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int API CountClipboardFormats()
{
  return(cNumClipFormats);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetPriorityClipboardFormat()					    */
/*									    */
/*     To prioritize the clipboards formats.				    */
/*									    */
/*   Returns:								    */
/*		Format, if it is found.					    */
/*		-1, if none of the given formats exist or		    */
/*		0 if the clipboard is empty or				    */
/*		 unable to lock the clipboard handle.    		    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IGetPriorityClipboardFormat(WORD FAR *lpPriorityList, int Count)
{
    register CLIP  *pClip;
    WORD   iFmt;

    if (cNumClipFormats == 0)
	return 0;

    if (pClipboard == NULL)
	return 0;

    while (Count-- > 0)
    {
	WORD fmt = *lpPriorityList;

	if (fmt)
	{
	    pClip = pClipboard;
	    for (iFmt = cNumClipFormats; iFmt-- != 0; pClip++)
	    {
		if (pClip->fmt == fmt)
		    return(fmt);
	    }
	}
	lpPriorityList++;
    }

    return(-1);  /* There is no matching format */
}
