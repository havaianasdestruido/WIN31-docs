/***************************************************************************
 *  BASE37.C
 *
 *		Converts ASCII strings to and from the Base37 format used to
 *		encode version numbers.
 *
 ***************************************************************************/

#include "verpriv.h"

/* ----- Symbols ----- */
#define STRIP_LEFT_BLANKS 1
#define STRIP_RIGHT_BLANKS 2

#define PAD_RIGHT_BLANKS 1

/* ----- Function prototypes ----- */

	NOEXPORT WORD Base37WordToAscii(
		WORD wBase37,
		LPSTR lpstr,
		WORD wFlags);

	NOEXPORT WORD Base37AsciiToWord(
		LPSTR lpstr,
		WORD wFlags);

	NOEXPORT WORD ToBase37(
		WORD wAscii);

	NOEXPORT WORD ToString(
		WORD b37);


/* ----- Functions ----- */

/*  Base37ToString
 *		Converts a Base37 number to an ASCII string.
 *		The string should be at least 8 bytes long.  It will be NULL
 *		terminated.
 */

BOOL FAR PASCAL Base37ToString(
	LPSTR lpstr,				/* Return string (8 bytes long) */
	BASE37 b37,					/* Packed Base37 number */
	WORD wFlags)				/* B37_PADDED or B37_NOPADDED */
{
  WORD wLen;

  /* Convert the upper word to a string */
  if ((wLen = Base37WordToAscii(HIWORD(b37), lpstr,
		(wFlags & B37_PADDED) ? 0 : STRIP_LEFT_BLANKS)) == 0xffff)
	  return(FALSE);
  lpstr += wLen;

  /* Add the decimal point */
  *lpstr++ = '.';

  /* Convert the lower word */
  if ((wLen = Base37WordToAscii(LOWORD(b37), lpstr,
		(wFlags & B37_PADDED) ? 0 : STRIP_RIGHT_BLANKS)) == 0xffff)
	  return(FALSE);

  /* Zero terminate the string */
  lpstr[wLen] = '\0';
  return(TRUE);
}


/*  Base37FromString
 *		Converts an ASCII string into a Base37 number.  Non Base37 characters
 *		will be ignored.  The return value will be from low byte to high byte
 *		in normal numeric order.  Characters must be grouped into two 1-3
 *		digit strings seperated by a point ('.').
 */

BOOL FAR PASCAL Base37FromString(
	LPSTR lpstrSource,
	BASE37 FAR *lpBase37)
{
	WORD wBase37High;
	WORD wBase37Low;

	/* Convert the first half */
	if((wBase37High = Base37AsciiToWord(lpstrSource, 0)) == 0xffff)
		return(FALSE);

	/* Find the decimal seperator.  Error if string longer than 3 chars
	 * but no '.'
	 */
	for (wBase37Low=0; *lpstrSource; ++lpstrSource, ++wBase37Low)
	  {
		if (wBase37Low >= 3)
			return(FALSE);

		if (*lpstrSource == '.')
		  {
			++lpstrSource;
			break;
		  }
	  }

	/* Do the second half */
	if ((wBase37Low = Base37AsciiToWord(lpstrSource, PAD_RIGHT_BLANKS))
		  == 0xffff)
		return(FALSE);

	/* Combine and return */
	*lpBase37 = (BASE37)(((DWORD)wBase37High << 16) | wBase37Low);
	return(TRUE);
}


/* ----- Helper functions ----- */

/*  Base37WordToAscii
 *		Converts a WORD to an ASCII string (0 to 3 digits).
 *		Returns the length of the string.
 *		wFlags can be STRIP_LEFT_BLANKS or STRIP_RIGHT_BLANKS.
 */

NOEXPORT WORD Base37WordToAscii(
	WORD wBase37,
	LPSTR lpstr,
	WORD wFlags)
{
	int i, j;
	WORD wTemp;

	/* Get up to three digits; notice that we stop the loop if wBase37
	 * is 0 and we are stripping left blanks, and we don't start storing
	 * until we get a non-blank if we are stripping right blanks
	 */
	for (i=j=0; j<3 && (wBase37 || wFlags!=STRIP_LEFT_BLANKS); ++j)
	{
		lpstr[i] = (BYTE)ToString(wBase37 % 37);
		wBase37 /= 37;
		if (i || *lpstr!=' ' || wFlags!=STRIP_RIGHT_BLANKS)
			++i;
	}

	if (wBase37)
		return(0xffff);

	/* We need to invert the string (just a swap of 2 bytes
	 * since the string is at most 3 characters).
	 */
	if (i > 1)
	{
		wTemp = (WORD)lpstr[i-1];
		lpstr[i-1] = lpstr[0];
		lpstr[0] = (BYTE)wTemp;
	}

	/* Return the string length */
	return i;
}


/*  Base37AsciiToWord
 *		Converts 1 to 3 ASCII digits to a Base37 WORD.
 *		wFlags tells whether to pad with implied spaces on the right
 */

NOEXPORT WORD Base37AsciiToWord(
	LPSTR lpstr,
	WORD wFlags)
{
	int i;
	WORD wBase37=0, wTemp;

	/* Get up to 3 digits */
	for (i=0; i<3; ++i)
	{
		if ((wTemp=ToBase37((WORD)*lpstr++)) == 0xfffe)
			break;
		else if (wTemp == 0xffff)
			return(0xffff);

		/* Convert the next character */
		wBase37 *= 37;
		wBase37 += wTemp;
	}

	/* Pad with blanks on the right if necessary */
	if (wFlags == PAD_RIGHT_BLANKS)
	{
		for ( ; i<3; ++i)
			wBase37 *= 37;
	}

	/* return the WORD */
	return wBase37;
}


/*  ToBase37
 *		Converts an Ascii character to a Base37 digit.
 *		Returns 0xffff for an invalid digit.
 */

NOEXPORT WORD ToBase37(
	WORD wAscii)
{
	/* Check for a digit */
	if (wAscii >= '0' && wAscii <= '9')
		return wAscii - '0' + 1;

	/* Check for a letter.  If so, map upper and lower case to be the same */
	else if ((wAscii >= 'A' && wAscii <= 'Z') ||
		(wAscii >= 'a' && wAscii <= 'z'))
		return (wAscii | 32) - 'a' + 11;

	/* Space is the lowest value */
	else if (wAscii == ' ')
		return 0;

	/* '.' and '\0' are not errors */
	else if (wAscii=='.' || wAscii=='\0')
		return 0xfffe;

	/* Otherwise, invalid digit */
	else
		return 0xffff;
}

/*  ToString
 *		Converts a Base37 digit to Ascii.
 */

NOEXPORT WORD ToString(
	WORD b37)
{
	/* Space is less than 0 */
	if (b37 == 0)
		return ' ';

	/* Move everything down one place to accomodate the space */
	--b37;

	/* Check for a digit */
	if (b37 < 10)
		return b37 + '0';

	/* Assume valid and treat as a letter.  Always return as upper case */
	else
		return b37 - 10 + 'A';
}

