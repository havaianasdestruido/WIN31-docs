/*
 *      File:   charwdth.c
 *
 * $Revision:   1.2  $
 *
 *     $Date:   18 Jan 1990 12:28:46  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/charwdth.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/charwdth.c_v  $
 * 
 *    Rev 1.2   18 Jan 1990 12:28:46   steved
 * 
 * 	Modification for TypeDirector.  We do not want to make any alterations
 * 	to the font height or width if we have a TypeDirector font.
 * 
 *    Rev 1.1   07 Aug 1989 11:22:44   robinm
 * 
 * 	Added PVCS header
 */
 
/***************************************************************************\
 *							Include  Files
\***************************************************************************/

#include "generic.h"
#include "resource.h"
#define FONTMAN_UTILS
#include "fontman.h"


/***************************************************************************\
 *							Debug Definitions
\***************************************************************************/

#undef DBGdumpwidth

/***************************************************************************\
 *							Forward Procedures
\***************************************************************************/

int far PASCAL GetCharWidth(LPDEVICE, short far *, WORD, WORD, LPFONTINFO, LPDRAWMODE, LPTEXTXFORM);


/***************************************************************************\
 *								  Code
\***************************************************************************/

/****************************************************************************\
 *
 *  name:			PCL_GetCharWidth
 *
 *	description:	GetCharWidth entry point to lock/unlock data segment.
 *
 *	return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

int FAR PASCAL
PCL_GetCharWidth(lpDevice, lpBuffer, firstChar, lastChar, lpFont, lpDrawMode, lpXform)
	LPDEVICE lpDevice;
	short far *lpBuffer;
	WORD firstChar, lastChar;
	LPFONTINFO lpFont;
	LPDRAWMODE lpDrawMode;
	LPTEXTXFORM lpXform;
{
    int rc;

    LockSegment(-1);

    rc = GetCharWidth(lpDevice, lpBuffer, firstChar, lastChar, lpFont,
		lpDrawMode, lpXform);

    UnlockSegment(-1);

    return rc;
}

/****************************************************************************\
 *
 *  name:			GetCharWidth
 *
 *	description:
 *
 *		Return the character widths from firstChar to lastChar.  This
 *		procedure is the same as the width-getting code in str_out(),
 *		if you change it there, you should change it here.
 *
 *	return value:
 *
 *  globals:		None
 *
 *  called by:		PCL_GetCharWidth
 *
 *  history:
 *
\****************************************************************************/

far PASCAL GetCharWidth(lpDevice, lpBuffer, firstChar, lastChar, lpFont,
		lpDrawMode, lpXForm)
	LPDEVICE lpDevice;
	short far *lpBuffer;
	WORD firstChar;
	WORD lastChar;
	LPFONTINFO lpFont;
	LPDRAWMODE lpDrawMode;
	LPTEXTXFORM lpXForm;
	{
	short far *widthptr;
	int algfont;
#ifdef LASERJET
	short overhang;
#endif						  
	WORD dfFirstChar = lpFont->dfFirstChar;
	WORD dfLastChar = lpFont->dfLastChar;

	DBMSG(("In GetCharWidth\n"));

	if (!lpBuffer)
		return FALSE;
		       
#ifdef LASERJET
	/*	Synthesized bold.
	 */
	overhang = FakeBoldOverhang(lpFont, lpXForm);
#endif

	/*	Get width of string -- if it is variable pitch, then load
	 *	the width table and build up the widths.  If it is fixed pitch,
	 *	or we fail to load the width table, then use dfPixWidth.
	 */
	if ((lpFont->dfPitchAndFamily & 0x1) &&
		(widthptr = (short far *)LoadWidthTable(lpDevice,
			((LPPRDFONTINFO)lpFont)->indFontSummary, (int far *)&algfont)))
		{							
		for (; firstChar <= lastChar; ++firstChar, ++lpBuffer)
			{
			if (firstChar == 0xA0)
				{
				/*	Detect fixed space and return width of normal space.
				 */
				*lpBuffer = widthptr[' ' - dfFirstChar];
				}
			else if ((firstChar >= dfFirstChar) &&
					(firstChar <= dfLastChar))
				*lpBuffer = widthptr[firstChar - dfFirstChar];
			else
				*lpBuffer = widthptr[lpFont->dfDefaultChar];

			/*  Modification for TypeDirector.  For TD there should be no
			 *  algorithmic fonts.  Thus, we do not want to add any extra 
			 *  to the width information.
			 */
			if (algfont != NO_ALG_CAPS)
				{
				if (algfont == HEIGHT_HWIDTH)
					*lpBuffer = (*lpBuffer + 1) / 2;
				if (firstChar != (BYTE)0x20)
					{
					if (lpFont->dfWeight == FW_BOLD || lpFont->dfWeight == FW_EXTRABOLD)
						if (lpFont->dfWeight == FW_BOLD || algfont == HEIGHT_HWIDTH)
							*lpBuffer += 1;
						else
							*lpBuffer += 2;
					}
				}
#ifdef LASERJET
			/*	Add in overhang for synthesized bold.
			 */
			*lpBuffer += overhang;
#endif 

			#ifdef DBGdumpwidth
			DBMSG(("GetCharWidth(): width [%c%d] = %d\n", firstChar,
				(WORD)firstChar, (short)*lpBuffer));
			#endif
			}

		UnloadWidthTable(lpDevice, ((LPPRDFONTINFO)lpFont)->indFontSummary);
		}
	else
		{
		for (; firstChar <= lastChar; ++firstChar, ++lpBuffer)
			{
			*lpBuffer = lpFont->dfPixWidth;
			}
		}

	return TRUE;
	}

