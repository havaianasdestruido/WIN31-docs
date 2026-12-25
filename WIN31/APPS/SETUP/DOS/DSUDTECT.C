/***************************************************************************

MODULE: dsudtect.c


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:


***************************************************************************/
#include <string.h>
#include <dos.h>
#include <stdlib.h>
#include <stdio.h>
#include "hw_asm_c.inc"
#include "dsu_hdr.h" // standard header for DOS portion of setup

/* Local Prototypes */

BOOL IsPS2AdapterPresent(unsigned, unsigned);
BOOL ParseTigaEnvLine(char *, char *, short, char *);
BOOL IsTigaCDInstalled(void);
BOOL FAR PASCAL StdModeRunTest(void);
static void MungeOurCmdLine(void);
static void GetVideoModeString(char *);
static void ExecHimem(void);


/* int GetDisplayID(void)
 *
 *  Will return display type. Requires machineid.
 *
 * ENTRY: None
 * EXIT:  Returns Video adapter type
 *
 */
int GetDisplayID(void)
{
   int     iID;
   int     Type_8514;

   if (fnIsMicroChannel() && IsPS2AdapterPresent(IBM_XGA_ID, VIDEO_SUBSYSTEM))
      return IBM_XGA;

   if (IsTigaCDInstalled())
      return TIGA_CD;

   if (IsCompaqAVGA())
      return COMPAQ_AVGA;

   switch (iID = VideoAdapter())   {
      case EGA_COLOR:      /* EGA driving a color display */
         /* determine the amount of EGA memory. */
         switch (EGAmemory())   {
            case MEM_64K:
               return EGA_64K;
            case MEM_128K:
               return EGA_128K;
            case MEM_192K:
               return EGA_192K;
            default:
               return EGA_256K;
         }
         break;
      case VGA:
      case VGA_MONO:
         if ( !ArcnetCardPresent() && (Type_8514 = detect8514()) )
            return Type_8514;
         else if (IsTsengLabsVGA())
            return VGA;
         else if (ChipTechVGA())
            return CTVGA;
         else if (V7VGA())
            return VIDEO7VGA;
         else
            return iID;
      default:
         return iID;
   }
}

/* int GetKeybID(void);
 *
 *
 *
 */
int GetKeybID(void)
{
   char KeybID_Bytes[5];
   int  Num_ID_Bytes;
   int  keytype = UNKNOWN_KEYB;

   Num_ID_Bytes = GetKeybID_Bytes(KeybID_Bytes, 0x05);

   if (Num_ID_Bytes > 0)
   {
      switch(KeybID_Bytes[0] & 0x00ff)
      {
         case 0x02:
            keytype = OLI_83KEY;
            break;

         case 0x01:
            keytype = OLI_102KEY;
            break;

         case 0x10:
            keytype = OLI_86KEY;
            break;

         case 0x40:
            keytype = OLI_A101_102KEY;
            break;

         case 0x42:
            keytype = XT_83KEY;
            break;

         case 0x9c:
            keytype = PCXT_84KEY;
            break;

         case 0x04:
            keytype = ATT_302;
            break;

         case 0xfe:
            Num_ID_Bytes = GetKeybID_Bytes(KeybID_Bytes, 0xf2);
            if (Num_ID_Bytes > 0)
            {
               if ((KeybID_Bytes[0] & 0x00ff) == 0xfa)
                  keytype = PCAT_86KEY;
               else if ((KeybID_Bytes[0] & 0x00ff) == 0xfe)
                  keytype = PCAT_86KEY;
               else if (Num_ID_Bytes >= 3 &&
                        ((KeybID_Bytes[1] & 0x00ff) == 0xAB) &&
                        ((KeybID_Bytes[2] & 0x00ff) == 0x41))
                  keytype = PCAT_ENHANCED;
               else
                  keytype = UNKNOWN_KEYB;
            }
            else
               keytype = UNKNOWN_KEYB;
            break;

         default:
            keytype = UNKNOWN_KEYB;
            break;
      }
   }
   else
      keytype = PCXT_84KEY;

   //
   // Sometimes enhanced keyboards get detected as 84/86 key keyboards
   // So we will look into the ROM DATA area (40:96) and see if the
   // Enhanced Keyboard bit is set.  If it is we will assume that the
   // detection failed to detect the presence of an enhanced keyb.
   //
   if ((keytype == PCXT_84KEY) || (keytype == PCAT_86KEY))
   {
      if (fnIsEnhancedKeyb())
         keytype = PCAT_ENHANCED;
   }

   /* Lastly, check for HP DIN keyboard. */

   if (fnHP_DIN())
      keytype = HP_DIN;

   return(keytype);
}


/***************************************************************************

ParseTigaEnvLine
----------------

DESCRIPTION:

   This procedure



HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/8/91      Created

***************************************************************************/
BOOL ParseTigaEnvLine(char *szTigaVar, char *szDest, short n, char *szFlag)
{
   char  *szToken;
   char  cChar;

   if ( !(szToken = strstr(szTigaVar, szFlag)) &&
        !(szToken = strstr(szTigaVar, strupr(szFlag)))
      )
      return FALSE;

   szToken += strlen(szFlag);

   while ( (n--) && (cChar = *szToken++) && cChar != ' ')
      *szDest++ = cChar;

   if (n)
      {
      *szDest = '\0';
      return TRUE;
      }

   return FALSE;
}



/***************************************************************************

IsTigaCDInstalled
-----------------

DESCRIPTION:

   This procedure



HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/8/91      Created

***************************************************************************/
BOOL IsTigaCDInstalled(void)
{
   char  *szTigaVar;
   char  szIntrNum[8];
   short iIntrNum;
   union REGS regs;

   if (!(szTigaVar = getenv("TIGA")))
      return FALSE;

   if (!ParseTigaEnvLine(szTigaVar, szIntrNum, sizeof(szIntrNum), "-i"))
      iIntrNum = 0x7f;
   else
      sscanf(szIntrNum, "%x", &iIntrNum);

   if ( !_dos_getvect(iIntrNum) )
      return FALSE;

   regs.x.ax = 0x4321;

   if (int86(iIntrNum, &regs, &regs))
      return FALSE;

   regs.h.ah = 0x01;

   int86(iIntrNum, &regs, &regs);
   if (regs.x.bx != 0x1234)
      return FALSE;

   if (regs.h.cl == 0)
      return FALSE;

   return TRUE;
}



/***************************************************************************

IsPS2AdapterPresent
-------------------

DESCRIPTION:

   This procedure



HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/11/91     Created

***************************************************************************/
BOOL IsPS2AdapterPresent(unsigned uAdapterID, unsigned uType)
{
   unsigned u;

   if (uType == VIDEO_SUBSYSTEM)
      {
      if (MotherBoardVideoSubsytem() == uAdapterID)
         return TRUE;
      }

   // Search remaining 8 slots (mother board is slot 0) for uAdapterID
   for (u = 1; u <= 8 ; u++)
      {
      if (GetPS2AdapterID(u) == uAdapterID)
         return TRUE;
      }

   return FALSE;
}


/*
** static void GetVideoModeString(char szVideoMode[]);
**
** Determine 8-digit hex value describing original video mode to pass on to
** execed Setup (2 ==> Vmode, 2 ==> Rows, 4 ==> CursorInf).
**
** Arguments:  szVideoMode - buffer to hold 8-digit video mode + null
**                           terminator
**
** Returns:    void
**
** Globals:    none
*/
static void GetVideoModeString(char szVideoMode[])
{
   sprintf(szVideoMode, "%.2x", Vmode);
   szVideoMode += 2;

   sprintf(szVideoMode, "%.2x", Rows);
   szVideoMode += 2;

   sprintf(szVideoMode, "%.4x", CursorInf);
   szVideoMode += 4;

   *szVideoMode = '\0';
}


/*
** static void MungeOurCmdLine(void);
**
** Prepare our command line for the execed Setup that will receive it.
**
** Arguments:  void
**
** Returns:    void
**
** Globals:    none
**
** Appends a switch of the form " /V:VideoMode" to the command line in the
** PSP.  VideoMode is an 8-digit hex value describing the original video mode
** to preserve (2 ==> Vmode, 2 ==> Rows, 4 ==> CursorInf).
**
** _psp:80h points at the start of the command tail.  Its format is a 1-byte
** length field, followed by the command tail, terminated by a 0xd that is
** not included in the length.  The entire command tail structure cannot
** exceed 127 bytes.
*/
static void MungeOurCmdLine(void)
{
   LPSTR lpszCommandTail, lpszEnd;
   BYTE byteLength;
   int nNewLength;
   char szVideoMode[8 + 1];         /* 8 hex digits + null terminator */

   /* Set up pointer to command tail.  (A far pointer is an offset followed
    * by a segment.) */
   *(WORD *)(&lpszCommandTail) = 0x80;
   *((WORD *)(&lpszCommandTail) + 1) = _psp;

   /* Get current length of command tail. */
   byteLength = *lpszCommandTail;

   /* Calculate new command tail length =
    * old command tail length + one space + Setup exec switch + 8 hex digits.
    */
   nNewLength = byteLength + 1 + strlen(SETUP_EXEC_SWITCH) + 8;

   /* Make sure we're not going to overrun the command tail. */
   if (nNewLength + 2 > 127)
           fnPaintErrorText(CommandLineTooLong, NULL, FATAL, ExitOpt, 0);

   /* Fill in new command tail length. */
   *lpszCommandTail = (BYTE)nNewLength;

   /* Find end of old command tail (location of 0xd terminator). */
   lpszEnd = lpszCommandTail + 1 + byteLength;

   /* Add space separator and Setup exec switch. */
   *lpszEnd++ = ' ';
   lstrcpy(lpszEnd, SETUP_EXEC_SWITCH);
   lpszEnd += lstrlen(lpszEnd);

   /* Build up video mode value. */
   GetVideoModeString(szVideoMode);

   /* Add video mode value. */
   lstrcpy(lpszEnd, szVideoMode);
   lpszEnd += lstrlen(lpszEnd);
   *lpszEnd = 0xd;
}


/*
** static void ExecHimem(void);
**
** Spawns the HIMEM.EXE XMS TSR.
**
** Arguments:  void
**
** Returns:    void
**
** Globals:    none
**
** If spawning HIMEM.EXE fails, or if HIMEM.EXE exits with a non-0 return
** code, displays an appropriate FATAL error message, and exits Setup.
*/
static void ExecHimem(void)
{
   char szExeName[MAX_INF_LINE_LEN];
   char szArgs[MAX_INF_LINE_LEN];
   char szFullPathName[MAX_INF_LINE_LEN];

   // Get HIMEM.EXE program name.
   if (! infGetProfileString(NULL, "winexec", "exechimem",
                             szExeName,sizeof(FILESPEC)))
   {
           char *sptr = SERR_008;
           fnPaintErrorText(CorruptInf, &sptr, FATAL, ExitOpt, 0);
   }

   // Get HIMEM.EXE command line arguments.
   if (! infGetProfileString(NULL, "winexec", "himemcmd",
                             szArgs,sizeof(szArgs)) )
   {
           char *sptr = SERR_009;
           fnPaintErrorText(CorruptInf, &sptr, FATAL, ExitOpt, 0);
   }

   // Clear the work area.
   CLEARSCREEN(STDWINDOWCOLOR);

   // Tell the user we're exec'ing HIMEM.EXE.
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR, szExecHimemStatus, NULL);

   // Position cursor one line below banner for error message displays.
   fnPutCursor(0, 16);

   // Get path name for HIMEM.EXE.
   strcpy(szFullPathName, szSetupPath);

   // Add HIMEM.EXE to the fully qualified path name.
   catpath(szFullPathName, szExeName);

   // We use out own PSP to exec Setup after Himem.  To pass information to
   // the execed Setup, we munge our own command line, which is then passed
   // to the execed Setup.
   MungeOurCmdLine();

   // Prepare for exec.
   CleanUp(FALSE);

   // Spawn HIMEM.EXE
   DosExec(szFullPathName, szArgs, 0,Vmode, Rows, CursorInf);
}

/*  SnarfXMSNoise
 *
 *  Permanently consumes XMS memory which is not valid.  Allows DOSX to work
 *  on EISA machines where DOS5 HIMEM.SYS allocates weird blocks with no real
 *  memory in them...
 */

WORD SnarfXMSNoise(void)
{
    WORD cHandles;
    WORD rghXMS[128];
    WORD i;
    WORD size;
    WORD totalsize = 0L;
    WORD handle;
    static char szTestData[] = "Wassily Kandinsky was the great Russian painter who participated in the Expressionist movement in Germany, taught at the Bauhaus, and edited the Blue Rider Almanac.\0\0\0\0";
    char szTestBuf[sizeof(szTestData)];

/* round size down to a DWORD
 */

/*
 * Oops.  Don't do this.  This rounds UP to the nearest DWORD:
 * #define TESTSIZE ((sizeof(szTestData) + 3) & ~3)
 */

#define TESTSIZE  (sizeof(szTestData) & ~3)
#define P2DW(x)   ((DWORD)(LPSTR)x)

    /* Anal-retentive bounds check. */
    AssertF(TESTSIZE <= sizeof(szTestBuf));

    for (cHandles = 0; cHandles < sizeof(rghXMS)/sizeof(WORD); )
      {
        /* get the largest block size
         */
        size = XmsLargestBlock();
        if (!size)
            break;

        /* allocate that block
         */
        handle = XmsAllocate(size);
        if (!handle)
            break;

        /* test the beginning of the block.  If it's bad, we won't free it.
         */
        if (!XmsMove(handle,0L,0,P2DW(szTestData),TESTSIZE) ||
            !XmsMove(0,P2DW(szTestBuf),handle,0L,TESTSIZE) ||
            memcmp(szTestData,szTestBuf,TESTSIZE))
          {
            continue;
          }

        /* test the end of the block.  If it's bad, we won't free it.
         */
        if (!XmsMove(handle,size-TESTSIZE,0,P2DW(szTestData),TESTSIZE) ||
            !XmsMove(0,P2DW(szTestBuf),handle,size-TESTSIZE,TESTSIZE) ||
            memcmp(szTestData,szTestBuf,TESTSIZE))
          {
            continue;
          }

        /* the block passed both tests...
         * remember it for freeing...
         */
        rghXMS[cHandles++] = handle;
        totalsize += size;
      }

    /* now free all the blocks that are alright
     */
    for (i = 0; i < cHandles; i++)
        XmsFree(rghXMS[i]);

    return totalsize;
}

/* void PrepareForStdMode(void);
 *
 * Function will determine whether it will be possible to setup Windows
 * in standard mode. To make this determination we check for a suitable
 * XMS driver.
 *
 * ENTRY: void
 *
 * EXIT:  void
 */
void PrepareForStdMode(void)
{
   long XmsVer;

   // Anybody home?
#ifdef DEBUG
   if (!XmsInstalled() )
#else
   if (!XmsInstalled() && !IsVirtualMode() )
#endif
   {
      // Have we already tried to exec HIMEM.EXE?
      if (gbWeAreBeingExeced)
         // Yes, something must have gone wrong.  Exit here.
         fnPaintErrorText(HimemExecFailed, NULL, FATAL, ExitOpt, 0);

      // No XMS driver present.  Let's try to install our HIMEM TSR.
      ExecHimem();
   }

   // Check XMS version.

   XmsVer = XmsVersion();

   if ((LOWORD(XmsVer) >= 0x200) && (HIWORD(XmsVer) >= 0x260))
    {
      // XMS driver looks ok.  Steal bogus XMS memory.
      SnarfXMSNoise();
      return;
    }
   else
      // Incompatible XMS driver installed.  Tell the user and bag.
      fnPaintErrorText(IncompatibleXMS, NULL, FATAL, ExitOpt, 0);
}
