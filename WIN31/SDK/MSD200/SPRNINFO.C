/*********************************************************************
 * Microsoft Diagnostics Version 2.0
 *
 * A diagnostic utility to detect as much useful information about a
 *   customer's computer system as is possible.
 *
 * Microsoft Diagnostics:  We detect the World.
 *
 * SPRNINFO.C - Source file for generating info strings for display
 *              or report.
 ********************************************************************/


/* Include Files */

#include "msd.h"

/********************************************************************
 * SprintInfo - Converts data structure into an array of strings.
 *
 * wRecordType     - Record type requested.
 * pStructWithInfo - Pointer to record containing the data.
 * szSumStrings    - Summary strings.  NULL if full strings are to
 *                   be reported, non-NULL if summary strings are to
 *                   be filled.
 * fReportFlag     - TRUE if printing to a report.
 *
 * Returns: Pointer to the array of string pointers.  NULL pointer
 *          indicates that an error occured.
 ********************************************************************/

PSZ * SprintInfo (WORD wRecordType,
                  VOID *pStructWithInfo,
                  CHAR szSumStrings[][MAX_SUMM_INFO + 5],
                  BOOL fReportFlag)
{
  PSZ *ppszStrings = NULL;  /* Pointer to the array of pointers to the */
                            /*   string area.                          */


  if (szSumStrings != NULL                         &&
      (wRecordType < IDI_FIRST_RECORD_TO_SUMMARIZE ||
       wRecordType > IDI_LAST_RECORD_TO_SUMMARIZE))
    return (NULL);

  switch (wRecordType)
    {
      case IDI_CUSTOMER_INFORMATION:
        {
          /* Put the customer titles and strings together */

          ppszStrings = SprintCustInfo (pStructWithInfo);

          /* Return the pointer to ppszStrings */

          break;
        }

      case IDI_SUMMARY_SCREEN:
        {
          ppszStrings = SprintSummaryInfo (paszButtonNames, pStructWithInfo);

          break;
        }

      case IDI_COMPUTER_RECORD:
        {
          ppszStrings = SprintComputerInfo (pStructWithInfo, szSumStrings);

          break;
        }

      case IDI_MEMORY_RECORD:
        {
          ppszStrings = SprintMemInfo (MEM_ALL,
                                       pStructWithInfo,
                                       szSumStrings,
                                       TRUE);

          break;
        }

      case IDI_VIDEO_RECORD:
        {
          ppszStrings = SprintVideoInfo (pStructWithInfo, szSumStrings);

          break;
        }

      case IDI_NETWORK_RECORD:
        {
          ppszStrings = SprintNetworkInfo (pStructWithInfo, szSumStrings);

          break;
        }

      case IDI_OS_VERSION_RECORD:
        {
          ppszStrings = SprintOsVersionInfo (pStructWithInfo, szSumStrings);

          break;
        }

      case IDI_MOUSE_RECORD:
        {
          ppszStrings = SprintMouseInfo (pStructWithInfo, szSumStrings);

          break;
        }

      case IDI_OTHER_ADAPTERS_RECORD:
        {
          ppszStrings = SprintOtherInfo (pStructWithInfo, szSumStrings);

          break;
        }

      case IDI_DISK_DRIVE_RECORD:
        {
          ppszStrings = SprintDiskInfo (pStructWithInfo, szSumStrings);

          break;
        }

      case IDI_LPT_RECORD:
        {
          ppszStrings = SprintLptInfo (pStructWithInfo, szSumStrings);

          break;
        }

      case IDI_COM_RECORD:
        {
          ppszStrings = SprintComInfo (pStructWithInfo, szSumStrings);

          break;
        }

      case IDI_IRQ_RECORD:
        {
          ppszStrings = SprintIrqInfo (pStructWithInfo);

          break;
        }

      case IDI_TSR_PROGRAMS_RECORD:
        {
          ppszStrings = SprintTsrInfo (pStructWithInfo, TRUE);

          break;
        }

      case IDI_DEVICE_DRIVERS_RECORD:
        {
          ppszStrings = SprintDeviceDriverInfo (pStructWithInfo);

          break;
        }

      default:
        ppszStrings = NULL;
        break;
    }


  return (ppszStrings);
}
