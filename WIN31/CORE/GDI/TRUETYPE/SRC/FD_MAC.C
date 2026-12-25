/******************************Module*Header*******************************\
* Module Name: fd_mac.c
*
* Created: 20-Mar-1991 10:58:34
* Author: Jean-francois Peyroux [jeanp]
*
*	  Microsoft Confidential
*
*	  Copyright (c) Microsoft Corporation 1989, 1990
*
*         All Rights Reserved
*
* Copyright (c) 1990,91 Microsoft Corporation
*
*
* Conversion routines from Mac character code and Mac langageID to
* Unicode character code and OS2 langage ID
*
* This routines are in a separate segment. The data tables are setup within
* the code segment in order to have the tables discardable. Puting the table
* within a data segment would have been made them preload moveable.
*
* Public routines:
*   Unicode2Mac
*   Mac2Lang
*
\**************************************************************************/


#include  <os2.h>
#include  "..\fd_lib\os_spe.h"
#include  "pmifi.h"
#include  "FixMath.h"
#include  "FSCdefs.h"
#include  "fd_royal.h"

/*
** Easy case, a Unicode character code is whithin the range [160..255]
** This table gives: Mac = achUnicode2Mac [Unicode].
*/

static unsigned char _BASED (_segname ("_CODE")) achUnicode2Mac [96] =
{
  202, 193, 162, 163, 219, 180, 124, 164,
  172, 169, 187, 199, 194, 45, 168, 248,
  161, 177, 0, 0, 171, 181, 166, 225,
  252, 0, 188, 200, 0, 0, 0, 192,
  203, 231, 229, 204, 128, 129, 174, 130,
  233, 131, 230, 232, 237, 234, 235, 236,
  0, 132, 241, 238, 239, 205, 133, 0,
  175, 244, 242, 243, 134, 0, 0, 167,
  136, 135, 137, 139, 138, 140, 190, 141,
  143, 142, 144, 145, 147, 146, 148, 149,
  0, 150, 152, 151, 153, 155, 154, 214,
  191, 157, 156, 158, 159, 0, 0, 216
};

/*
** Bad case, this is to handle Unicode character value beyond 255
**
** To find a Mac chacter code for a char > 255, first scan the first
** table comparing a Unicode code to each entry in the table till
** one entry match.
** The position in the first table is the index into the second table
** to where the mac character code can be found.
*/

GLYPH _BASED (_segname ("_CODE")) achExtraUnicodeInMac [] =
{
  0x2020, 0x2022, 0x2122, 0x192, 0x2026, 0x2013, 0x2014,
  0x201c, 0x201d, 0x2018, 0x2019, 0x178, 0x2039, 0x203a,
  0x2021, 0x201a, 0x201e, 0x2030, 0x152, 0x153
};

unsigned char _BASED (_segname ("_CODE")) achMacCharExtra [] =
{
  160, 165, 170, 196, 201, 208, 209,
  210, 211, 212, 213, 217, 220, 221,
  224, 226, 227, 228, 206, 207
};


/*
** Converts the OS2 langageID to the to the Mac langage ID
*/

unsigned _BASED (_segname ("_CODE")) aCvLang [32] =
{
  0, 12, 0, 0, 0, 0, 0, 7,
  14, 0, 6, 13, 1, 10, 0, 15,
  3, 11, 21, 4, 9, 0, 8, 0,
  0, 0, 18, 0, 0, 5, 22, 17
};

/************************** Public Routine *****************************\
* GLYPH far Unicode2Mac (int ch)
*
* Map a Unicode code point to a Mac code point.
*
* History:
*  Fri Dec 08 11:28:35 1990    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

GLYPH far Unicode2Mac (int ch)
{
    // easy case Unicode == Mac
  if (ch >= 160)
  {
      // Not to bad 160 <= Unicode < 256, Mac = achUnicode2Mac [Unicode]
    if (ch < 256)
      ch = achUnicode2Mac [ch-160];
    else
    {
        // Worst case Unicode >=256
      register i;

      for (i = 0 ; i < sizeof (achMacCharExtra) / sizeof (achMacCharExtra [0]); i++)
        if (achExtraUnicodeInMac [i] == (GLYPH) ch)
        {
          ch = achMacCharExtra [i];
          goto U2M_Exit;
        }
      ch = 127;
    }
  }
U2M_Exit:
  return ch;
}

/************************** Public Routine *****************************\
* int far Mac2Lang (int Id)
*
* Converts the OS2 langageID to the to the Mac langage ID
*
* History:
*  Fri Dec 08 11:28:35 1990    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

int far Mac2Lang (int Id)
{
  return aCvLang [Id & 0x1f];
}
