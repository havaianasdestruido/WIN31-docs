/***************************************************************************

MODULE:

   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/22/91    Created

***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"

/* Double buffering states for SMARTDRV.EXE. */

#define NORMAL_DOUBLE_BUFFER           0     /* /double_buffer  */
#define FORCE_DOUBLE_BUFFER            1     /* /double_buffer+ */
#define DISABLE_DOUBLE_BUFFER          2     /* /double_buffer- */
#define NO_DOUBLE_BUFFER               3     /* no switch       */

/* SmartDrv double buffering switches. */

#define NEW_DOUBLE_BUFFER_SWITCH       "/d"
#define OLD_DOUBLE_BUFFER_SWITCH       "/b"
#define ENABLE_SUFFIX_CHAR             '+'
#define DISABLE_SUFFIX_CHAR            '-'

#define NORMAL_DOUBLE_BUFFER_SWITCH    "/DOUBLE_BUFFER"
#define FORCE_DOUBLE_BUFFER_SWITCH     "/DOUBLE_BUFFER+"
#define NO_DOUBLE_BUFFER_SWITCH        ES

extern PSTR pszDEVICE_EQ;
extern BOOL gbFastDiskInstalled;
extern BOOL gbSysMod;

PSTR  DetermineDBSwitch(PSTR, PSTR);

extern BOOL FAR PASCAL GetSmartDrvVersion(WORD *);

/***************************************************************************

SmartDrvProcessing
------------------

DESCRIPTION:

   This procedure 



HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/22/91    Created

***************************************************************************/
BOOL FAR PASCAL SafeDiskProcessing(void)
{
   WORD  wSDVer = 0;
   PSTR  pszDevPres;
   char  szSDLine[MAXPATHLEN];
   PSTR  pszExistingDBSwitch;
   PSTR  pszDBSwitch;

   GetSmartDrvVersion(&wSDVer);

   /* If user is running a SMARTDRV.EXE that is newer than the one we ship
      with WIN31 do nothing.  In all other cases we will be giving the user
      the WIN31 SMARTDRV.EXE. */
   if ( (HIBYTE(wSDVer) > SD_Major_Ver) ||
        (HIBYTE(wSDVer) == SD_Major_Ver && LOBYTE(wSDVer) > SD_Minor_Ver) )
      return FALSE;

   if ( !ConfigFindRemove(pszDevPres = SMARTDRVSYS, szSDLine, CFR_FIND) &&
        !ConfigFindRemove(pszDevPres = SAFEDISK, szSDLine, CFR_FIND) )
   {
      pszDevPres = NULL;
      szSDLine[0] = '\0';
   }

   /* If we are setting up on a 286 we do not need double buffering. */
   if ( bIs386 )
   {
      /* Get the appropriate existing double buffering switch to scan for. */
      if ( !lstrcmp(SAFEDISK, pszDevPres) )
         pszExistingDBSwitch = NEW_DOUBLE_BUFFER_SWITCH;
      else
         pszExistingDBSwitch = OLD_DOUBLE_BUFFER_SWITCH;

      pszDBSwitch = DetermineDBSwitch(szSDLine, pszExistingDBSwitch);
   }
   else
      *pszDBSwitch = '\0';

   /* Don't need to install SmartDrv as SafeDisk if no double buffering
      is required. In fact, if there is an old SMARTDRV.EXE without
      a DoubleBuffer switch or a SMARTDRV.SYS we will remove it. */
   if ( !*pszDBSwitch )
   {
      if ( pszDevPres )
      {
         ConfigFindRemove(pszDevPres, NULL, CFR_REMOVE_LAST_FIND);
         ConfigIsDirty();
      }
      return TRUE;
   }

   /* If we get to here we have all the information needed to modify
      the Smartdrv.exe entry in CONFIG.SYS. */
   ModifyDeviceEntry(SMARTDRVSYS, SAFEDISK, pszDEVICE_EQ, pszDBSwitch, 0);
   return TRUE;
}

/* DetermineDBSwitch
 *
 * Determines the double buffering switch needed by SmartDrv.
 *
 *
 * ENTRY   : pszConfigLine - Buffer containing previous line from CONFIG.SYS,
 *                          if upgrading SmartDrv.  *pszConfigLine == '\0' if
 *                          fresh SmartDrv installation.
 *
 *         : pszExistingDBSwitch - Switch to look for in pszConfigLine
 *                                 indicating double buffering.
 *
 * RETURNS : PSTR - Double buffer switch to use for SmartDrv.
 *                  (NORMAL_DOUBLE_BUFFER uses /double_buffer,
 *                   FORCE_DOUBLE_BUFFER  uses /double_buffer+,
 *                   NO_DOUBLE_BUFFER     uses no switch.)
 */
PSTR DetermineDBSwitch(PSTR pszConfigLine, PSTR pszExistingDBSwitch)
{
   int   nDBState;
   LPSTR lpszOldDBSwitch;

   /* Set default double buffer state for SmartDrv. */

   if (gbFastDiskInstalled)
      /* Trust the HD controllers if they are FastDisk-compatible. */
      nDBState = NO_DOUBLE_BUFFER;
   else
      nDBState = NORMAL_DOUBLE_BUFFER;

   /* Maintain old double buffering state if upgrading SmartDrv. */

   if (*pszConfigLine)
   {
      /* Look first for forced double buffer switch, then normal double
       * buffer switch.  N.b., we depend upon the forced switch not being a
       * substring of the normal switch, but the converse is ok. */

      if (lpszOldDBSwitch = fnMystrstr(pszConfigLine, pszExistingDBSwitch))
      {
         /* Skip to end of double buffering switch. */

         lpszOldDBSwitch += lstrlen(pszExistingDBSwitch);

         while (ISCHAR(*lpszOldDBSwitch) || *lpszOldDBSwitch == '_')
            lpszOldDBSwitch++;

         if (*lpszOldDBSwitch == ENABLE_SUFFIX_CHAR)
            nDBState = FORCE_DOUBLE_BUFFER;
         else if (*lpszOldDBSwitch == DISABLE_SUFFIX_CHAR)
            nDBState = DISABLE_DOUBLE_BUFFER;
         else
            nDBState = NORMAL_DOUBLE_BUFFER;
      }
   }

   /* Translate double buffer state to a new SmartDrv switch. */

   switch (nDBState)
   {
      case NORMAL_DOUBLE_BUFFER:
         return(NORMAL_DOUBLE_BUFFER_SWITCH);

      case NO_DOUBLE_BUFFER:
      case DISABLE_DOUBLE_BUFFER:
         return(NO_DOUBLE_BUFFER_SWITCH);

      case FORCE_DOUBLE_BUFFER:
      default:                                  /* Paranoid default. */
         return(FORCE_DOUBLE_BUFFER_SWITCH);
   }
}

