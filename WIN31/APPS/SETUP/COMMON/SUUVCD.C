/***************************************************************************

MODULE: suUVCD.c -- USER VERIFICATION / COPY DISINCENTIVE


   Copyright (C) Microsoft, 1990

HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/8/90     Created

   PAK               12/28/90    Extracted code that will be used by both
                                 Dos and Win from dsuuvcd.c

   PAK               12/30/90    The checksum of the strings in Setup.ini
                                 is now verified.  If correct the User and
                                 company name are extracted for later
                                 insertion into shell.dll

   PAK               1/30/91     Moved name insertion (into shell.dll) into
                                 this procedure.  I changed the algorithm
                                 for writing the user info into shell.dll.
                                 I now read a block of the file into memory
                                 and search for a search tag instead of
                                 "Unknown User".  The User Name and
                                 Organization name are now stored in a
                                 STRINGTABLE resource along with a search
                                 tag in shell.dll

                                 STRINGTABLE

                                    16       "Search Tag"
                                    17       "John Smith"
                                    18       "John's Company"
                                 
                                 These three strings must be in the same
                                 resource segment as well as have consecutive
                                 ID's.  Resources are grouped in segments
                                 of 16, according to their ID's. String
                                 ID's (N*16) through (N*16)+15 would be
                                 stored in the same resource segment.

***************************************************************************/
#ifndef DOSONLY
#include <windows.h>
#endif

#include <string.h>
#include <stdio.h>
#include <io.h>
#include <dos.h>
#include <fcntl.h>
#include <share.h>

#include "sulib.h"

//
// PRIVATE definitions
//
#define SIGNATURE       "BUMBTTIPVMETUBSUTISVHHJOH"

// This must be identical to the search tag inserted in the shell.dll
// string table resource
//
#define SEARCH_TAG      "BOULAMITE"
#define SRCH_TAG_LENGTH 9

#define SRCH_BUFF_SZ    1024

void AppendSigToString(char *);


/***************************************************************************

IsOriginalSetupIni
------------------

DESCRIPTION:

   This procedure determines if the setup.ini file is original. i.e. the
   SETUP.INI which is contained on the disks when they are shipped.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/12/90    Created

   PAK               12/30/90    The checksum of the strings in Setup.ini
                                 is now verified.  If correct the User and
                                 company name are extracted for later
                                 insertion into shell.dll

***************************************************************************/
unsigned FAR PASCAL IsOriginalSetupIni(int iFH, char *szUserName,
                                       char *szOrgName, BOOL bExtractUsrInfo)
{
   int  iLength, i, j;
   long lXSum;
   char cXor = 0;
   char cSix;
   short sBitsLeft;
   char *pszName;
   char szStr[2][INI_STRING_LENGTH+1]; // NULL termination required for
                                       // strcmp

   if (lseek(iFH, 0L, SEEK_END) != SETUP_INI_LENGTH)
      return(CORRUPT_INI_FILE);

   // Back to beginning
   lseek(iFH, 0L, SEEK_SET);

   // read half of file into szStr[0] (omit CR /LF)
   iLength = read(iFH, szStr[0], (unsigned int) SETUP_INI_LENGTH/2 - 2);
   szStr[0][iLength] = 0;

   // Skip over CR+LF
   lseek(iFH, 2L, SEEK_CUR);

   // read other half of file into szStr[1] (omit CR/LF)
   iLength = read(iFH, szStr[1], (unsigned int) SETUP_INI_LENGTH/2 - 2);
   szStr[1][iLength] = 0;

   if(!strcmp(szStr[0],"vXR26xdEtgjkas@2346gfvbnmm122882fPt201?s2qQa") &&
      !strcmp(szStr[1],"Txny9k4vuyPaulke281ion09n638ks23.56sHroArkJt"))
      {
      lseek(iFH, 0L, SEEK_SET);
      return(IS_ORIGINAL_INI);
      }

   for(i = 0 ; i < 2; i++)
      {
      lXSum = 0;

      for( j = 0 ; j < (INI_STRING_LENGTH-2) ; j++)
         lXSum += (LONG) AsciitoSix(szStr[i][j]);

      if(szStr[i][INI_STRING_LENGTH-2] != SixtoAscii((char)
                                          ((LONG) lXSum%64)))
         return (CORRUPT_INI_FILE);

      if(szStr[i][INI_STRING_LENGTH-1] != SixtoAscii((char)
                                          ((LONG) (lXSum>>6)%64)))
         return (CORRUPT_INI_FILE);
      }
   //
   // CkeckSum is OK, so extract Name and Company Info from Setup.ini
   //

   if ( bExtractUsrInfo )
   {
      // Initialize strings, since we are or'ing six bits at a time
      for( j = 0 ; j < MAX_NAME_LENGTH ; j++)
         szUserName[j] = szOrgName[j] = 0;

      // Decode the User and Company Names
      pszName = szUserName;
      for ( i = 0 ; i < 2 ; i++)
      {
         for( j = 0 ; j < (INI_STRING_LENGTH-4) ; j++)
         {
            cXor = (char)((cXor+25)%64);
            cSix = AsciitoSix(szStr[i][j]);
            cSix^= cXor;
            sBitsLeft = ((j*6)%8)-2;
            pszName[(j*6)/8] |= sBitsLeft>0 ? cSix>> sBitsLeft :
                                                cSix<<-sBitsLeft;
            if(sBitsLeft > 0)
               pszName[(j*6)/8 + 1] |= (cSix<<(8-sBitsLeft));
         }
         // This is not pretty but there are only two strings to work with
         //  so it is OK
         pszName = szOrgName;
      }
   }
   return(PREV_USE_INI_FILE);
}

/***************************************************************************

MungeSetupIni
-------------

DESCRIPTION:

   This procedure encrypts the user and organization names and the current
   date into the setup.ini file.  The current contents of SETUP.INI are
   overwritten.  This, of course, is only done if SETUP.INI was the original
   version of SETUP.INI (the one that is contained on the original disks)


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/12/90    Created

   PAK               1/31/91     Since a write protect error is not reported
                                 until the file is actually closed we will
                                 close setup.ini.  If the close fails we
                                 will reopen setup.ini for writing and return
                                 FALSE which will indicate to the calling
                                 program that the disk is write protected.

***************************************************************************/
BOOL FAR PASCAL MungeSetupIni(szSetupIni, piFH, szUserName, szOrgName)
char *szSetupIni;
int  *piFH;
char *szUserName;
char *szOrgName;

{
   int               i, j;
   struct dosdate_t  date;
   unsigned char     aDate[4];
   char              szOutBuf[SETUP_INI_LENGTH];
   unsigned char     cXor = 0;
   char              *szName[2];
   unsigned short    usAction;
   long              lXSum;

   _dos_getdate(&date);
   aDate[0] = (unsigned char) date.day;
   aDate[1] = (unsigned char) date.month;
   aDate[2] = (unsigned char) (date.year%256);
   aDate[3] = (unsigned char) (date.year/256);

   AppendSigToString(szUserName);
   AppendSigToString(szOrgName);

   szName[0] = szUserName;
   szName[1] = szOrgName;

   // Compress the strings
   for( i = 0 ; i < 2 ; i++ )
      {
      for( j = 0 ; j < (INI_STRING_LENGTH-4) ; j++ )
         {
         cXor = (unsigned char)((cXor+25)%64);
         usAction = (unsigned short) szName[i][(j*6)/8]*256+
                    ((unsigned short) szName[i][(j*6)/8+1]&255);
         usAction >>= 10 - ((j*6) % 8);
         usAction &= 0x3f;
         usAction ^= cXor;
         szOutBuf[j + i*(INI_STRING_LENGTH+2)] = SixtoAscii((char) usAction);
         }
      }

   // Put half of date on the end of one string and half on the other
   szOutBuf[INI_STRING_LENGTH - 4] = SixtoAscii(aDate[0]);
   szOutBuf[INI_STRING_LENGTH - 3] = SixtoAscii(aDate[1]);

   szOutBuf[SETUP_INI_LENGTH - 6] = SixtoAscii(aDate[2]);
   szOutBuf[SETUP_INI_LENGTH - 5] = SixtoAscii(aDate[3]);

   for(i = 0 ; i < 2 ; i++)
      {
      lXSum = 0;

      for( j = 0 ; j < INI_STRING_LENGTH-2 ; j++)
         lXSum += (LONG) AsciitoSix(szOutBuf[i*(INI_STRING_LENGTH+2) + j]);

      szOutBuf[(INI_STRING_LENGTH-2) + i*(INI_STRING_LENGTH+2)] =
                                    SixtoAscii((char)(lXSum%64));
      szOutBuf[(INI_STRING_LENGTH-1) + i*(INI_STRING_LENGTH+2)] =
                                    SixtoAscii((char)((lXSum>>6)%64));
      }
   
   szOutBuf[INI_STRING_LENGTH] = 0x0D;
   szOutBuf[INI_STRING_LENGTH+1] = 0x0A;
   
   szOutBuf[SETUP_INI_LENGTH-2] = 0x0D;
   szOutBuf[SETUP_INI_LENGTH-1] = 0x0A;

   // if the diskette is write-protected, the write call will actually
   // return that it has written all the desired bytes.  The Harderror
   // will not actually occur until the file is closed, but in any case
   // will be ignored by the DOS half. 
   //
   // So what to we do? Well let's close the file here and reopen it if
   // the close fails, since although the close returns failure the file
   // is nonetheless closed and the file handle is no longer valid.
   //
   // It will be necessary
   // to disable Windows trapping of Int24 Errors in the Windows Half
   // using SetErrorMode.
   //
   if ((write(*piFH,szOutBuf,SETUP_INI_LENGTH) < SETUP_INI_LENGTH))
      return FALSE;

   if (close(*piFH) < 0)
      {
      *piFH = open (szSetupIni, O_RDWR | O_BINARY | SH_DENYRW);
      return FALSE;
      }

   return TRUE;
}


/***************************************************************************

MungeShellDll
-------------

DESCRIPTION:

   This procedure pads the user and organization names with spaces and
   attempts to insert them in SHELL.DLL.  If the insertion into SHELL.DLL
   fails for some reason an error text is displayed but since the
   installation is complete there are no other adverse effects of not
   munging SHELL.DLL.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/13/90    Created

   PAK               1/30/91     Moved name insertion (into shell.dll) into
                                 this procedure.  I changed the algorithm
                                 for writing the user info into shell.dll.
                                 I now read a block of the file into memory
                                 and search for a search tag instead of
                                 "Unknown User".  The User Name and
                                 Organization name are now stored in a
                                 STRINGTABLE resource along with a search
                                 tag in shell.dll

                                 STRINGTABLE

                                    16       "Search Tag"
                                    17       "John Smith"
                                    18       "John's Company"
                                 
                                 These three strings must be in the same
                                 resource segment as well as have consecutive
                                 ID's.  Resources are grouped in segments
                                 of 16, according to their ID's. String
                                 ID's (N*16) through (N*16)+15 would be
                                 stored in the same resource segment.

   PAK               4/3/91      We are no longer modifying Shell.Dll.  We
                                 are now modifying USER.EXE

***************************************************************************/
BOOL FAR PASCAL MungeShellDll(szDir, szUserName, szOrgName)
char *szDir;
char *szUserName;
char *szOrgName;
{
   int      i, iLen, iFH;
   char     szSearchTag[SRCH_TAG_LENGTH + 1];  
   unsigned uNumCharsMatched = 0;
   char     cBuff[SRCH_BUFF_SZ];
   int      iNumRead, iCur;
   char     szShellDll[MAXPATHLEN+MAX_FILE_SPEC];


   // Pad UserName with spaces up to NAME_LENGTH (30)
   iLen = strlen(szUserName);
   for (i = iLen ; i < NAME_LENGTH ; i++)
      szUserName[i] = ' ';
   szUserName[i] = 0;

   // Pad OrgName with spaces up to NAME_LENGTH (30)
   if (szOrgName)
      {
      iLen = strlen(szOrgName);
      for (i = iLen ; i < NAME_LENGTH ; i++)
         szOrgName[i] = ' ';
      szOrgName[i] = 0;
      }

   // Form fully qualified pathname to where SHELL.DLL can be found
   strcpy(szShellDll, szDir);
   catpath(szShellDll, USER_EXE);

   iFH = open (szShellDll, O_RDWR | O_BINARY | SH_DENYRW);

   // if open is successful search for search tag in shell.dll.
   if (iFH != -1)
      {
      strcpy(szSearchTag,SEARCH_TAG);

      // read in a block of bytes from SHELL.DLL
      while ((iNumRead = read(iFH, &cBuff, SRCH_BUFF_SZ)) > 0)
         {
         // go through block looking for tag
         for (iCur = 0; iCur < iNumRead; iCur++)
            {
            if (cBuff[iCur] == szSearchTag[uNumCharsMatched])
               { 
               uNumCharsMatched++;

               if (uNumCharsMatched == SRCH_TAG_LENGTH)
                  { // found the TAG
                  // Adjust File pointer
                  lseek(iFH, iCur - iNumRead + 2, SEEK_CUR);

                  // write UserName
                  //
                  // DO NOT write NULL terminator; we are writing into 
                  // resource table of shell.dll, and strings are stored 
                  // without their NULL termination
                  //
                  if (write(iFH, szUserName, NAME_LENGTH) < NAME_LENGTH)
                     {
                     close(iFH);
                     return(FALSE);
                     }

                  // if there is an OrgName to write, write it.
                  if (szOrgName)
                     {
                     lseek(iFH, 1, SEEK_CUR);
                     if (write(iFH, szOrgName, NAME_LENGTH) < NAME_LENGTH)
                        {
                        close(iFH);
                        return(FALSE);
                        }
                     }

                  close(iFH);
                  return (TRUE);
                  }
               }
            else
               {
               uNumCharsMatched = 0;
               if (cBuff[iCur] == *szSearchTag)
                  uNumCharsMatched = 1;
               }
            }
         }

      close(iFH);
      }

   return(FALSE);
}



/***************************************************************************

AppendSigToString
-----------------

DESCRIPTION:

   This procedure will append characters from a signature string to the 
   name passed in, if there is room.  If there is still more room left
   after the signature string has been appended, the string will be padded
   with NULL characters.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/15/90    Created

***************************************************************************/
void AppendSigToString(char *szName)
{
   int   iLen; // Space left after NULL termination


   iLen = NAME_LENGTH - strlen(szName) - 1;

   if ( iLen > 0 )
      strncpy(&szName[NAME_LENGTH - iLen], SIGNATURE, iLen);
}


/***************************************************************************

StripSpaces
-----------

DESCRIPTION:

   This procedure will remove spaces at the beginning and at the end of
   a string.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/14/90    Created

***************************************************************************/
void FAR PASCAL StripSpaces(char *buf)
{
   char szTemp[MAX_NAME_LENGTH];
   char *ptr = buf;

   while(*ptr == ' ')
      ptr++;

   strcpy(szTemp,ptr);
   strcpy(buf,szTemp);
   
   ptr = buf + strlen(buf);  // Point to null (at end of string)
   ptr = OFFSET(AnsiPrev(buf, ptr)); // Go back one character
   
   // As long as character is ' ' go to prev char
   // (lead byte of DBC cannot be ' ')
   while(*ptr == ' ' && ptr >= buf)
      ptr = OFFSET(AnsiPrev(buf, ptr));

   ptr = OFFSET(AnsiNext(ptr));
   
   *ptr = 0;
}


/***************************************************************************

AsciitoSix
----------

DESCRIPTION:

   This procedure converts an encoded character to a six bit number

   Value table:  z-a -> 00-25
                  ?  -> 26
               02468 -> 27-31
                 A-Z -> 32-57
               97531 -> 58-62
                  .  -> 63
               undef -> 37





HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/14/90    Created

***************************************************************************/
char FAR PASCAL AsciitoSix(char in)
{
   if(in>='a' && in<='z')
      return((char) (25 - (in-'a')));
   if(in>='A' && in<='Z')
      return((char) (32 + (in-'A')));
   if(in=='?')
      return((char) 26);
   if(in=='.')
      return((char) 63);
   if(in<'0' || in>'9')  /* undef */
      return((char) 37);
   if(in&1) /* Odd # */
      return((char) (62 - ((in-'1')>>1)));
   else
      return((char) (27 + ((in-'0')>>1)));
}



/***************************************************************************

SixtoAscii
----------

DESCRIPTION:

   This procedure converts a six bit number to an encoded character



HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/14/90    Created

***************************************************************************/
char FAR PASCAL SixtoAscii(unsigned char in)
{
   if(in > 63)
      return ('F');
   if(in<26)
      return((char) ('z'-in));
   if(in==26)
      return('?');
   if(in<32)
      return((char) ((in-27)*2 +'0'));
   if(in<58)
      return((char) (in-32+'A'));
   if(in<63)
      {
      in = (char) (62-in);
      return((char) (in*2+'1'));
      }
   return('.');
}
