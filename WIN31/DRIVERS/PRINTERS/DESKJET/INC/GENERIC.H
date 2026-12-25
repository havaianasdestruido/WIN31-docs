/*
 * $Revision:   1.3  $
 *
 *     $Date:   12 Aug 1989  9:33:40  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/generic.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/generic.h_v  $
 * 
 *    Rev 1.3   12 Aug 1989  9:33:40   steved
 * 
 * 	Format change.
 * 
 *    Rev 1.2   13 Jul 1989 11:44:02   robinm
 * 
 * 	Added paperfmt.h include
 * 
 *    Rev 1.1   02 Apr 1989 17:01:04   steved
 * No change.
 * 
 *    Rev 1.0   18 Feb 1989 15:20:16   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

#define PRD
#define HPPCL

#include "printer.h"
#include "gdidefs.inc"
#include "hppcl.h"
#include "debug.h"
#include "pfm.h"
#include "paperfmt.h"
#include "device.h"

#define DEVICENAME	"hppcl.exe"
#define SYM_BOLD

#define SF_LABEL	"SOFTFONT"
#define CART_LABEL	"CARTRIDGE"

#define MS_FLAG 0
#define PRINTER_TYPE 5
#define RESET_B
#define RESET_E
#define RESET_E_M 0
#define FORMLEN_F_M 1
#define LINESP_F
#define LINESP_F_M 4
#define CHARSP_F
#define CHARSP_F_M 8
#define BOLD_B
#define BOLD_B_M 0
#define BOLD_E
#define ITALLIC_B
#define ITALLIC_B_M 0
#define ITALLIC_E
#define UNDERL_B
#define UNDERL_B_M 0
#define UNDERL_E
#define STRIKEOUT_B_M 2
#define DUNDERL_B
#define DUNDERL_B_M 2
#define DUNDERL_E
#define SUPERS_B
#define SUPERS_B_M 0
#define SUPERS_E
#define SUBS_B
#define SUBS_B_M 0
#define SUBS_E

int FAR PASCAL OffsetClipRect(LPRECT, short, short);


