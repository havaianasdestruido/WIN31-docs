/*
 * $Revision:   1.5  $
 *
 *     $Date:   03 Oct 1989 16:45:34  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/strings.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/strings.h_v  $
 * 
 *    Rev 1.5   03 Oct 1989 16:45:34   steved
 * 
 * 	Changes to put cartridge fonts back in resource file as PCM files.
 * 
 *    Rev 1.4   12 Aug 1989  9:44:10   steved
 * 
 * 	Added more win.ini strings.
 * 
 *    Rev 1.3   01 Aug 1989 11:10:52   robinm
 * 
 * 	Cleaned up file.
 * 
 *    Rev 1.2   29 Jul 1989 12:23:30   robinm
 * 
 * 	Added more WININI definitions
 * 
 *    Rev 1.1   17 Jul 1989  8:10:28   robinm
 * 
 * 	Added defines for new menu selects for new user interface
 * 
 *    Rev 1.0   18 Feb 1989 15:32:30   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

#define NULL_PORT         1
#define ERROR_BASE       10
#define WARNING_BASE     50
#define DEVNAME_BASE    100
#define CART_BASE       200
#define ROM_ESC_BASE    300
#define CART_ESC_BASE   400
#define WININI_BASE    1000

/*	Strings read from the win.ini file.
 */
#define WININI_PAPER        (WININI_BASE)
#define WININI_COPIES       (WININI_BASE+1)
#define WININI_ORIENT       (WININI_BASE+2)
#define WININI_PRTRESFAC    (WININI_BASE+3)
#define WININI_TRAY         (WININI_BASE+4)
#define WININI_PRTINDEX     (WININI_BASE+5)
#define WININI_NUMCART      (WININI_BASE+6)
#define WININI_DUPLEX       (WININI_BASE+7)
/* cartridge indices should be last in this list */
#define WININI_CARTINDEX    (WININI_BASE+8)
#define WININI_CARTINDEX1   (WININI_BASE+9)
#define WININI_CARTINDEX2   (WININI_BASE+10)
#define WININI_CARTINDEX3   (WININI_BASE+11)
#define WININI_CARTINDEX4   (WININI_BASE+12)
#define WININI_CARTINDEX5   (WININI_BASE+13)
#define WININI_CARTINDEX6   (WININI_BASE+14)
#define WININI_CARTINDEX7   (WININI_BASE+15)
#define WININI_TXWHITE      (WININI_BASE+16)
#define WININI_OPTIONS      (WININI_BASE+17)
#define WININI_FSVERS       (WININI_BASE+18)
#define WININI_PRTCAPS      (WININI_BASE+19)
#define WININI_PAPERIND     (WININI_BASE+20)
#define WININI_CARTRIDGE    (WININI_BASE+21)
#define WININI_LAST         (WININI_BASE+22)

#define FSUM_NAME           (WININI_LAST+1)
#define FSUM_MEMLIMIT       (WININI_LAST+2)
#define FSUM_FILEPREFIX     (WININI_LAST+3)
#define FSUM_FILEEXTENSION  (WININI_LAST+4)
#define FSUM_MESSAGE        (WININI_LAST+5)
#define FSUM_MSGLAST        (FSUM_MESSAGE+20)

#define IDS_NUMCARTS        (FSUM_MSGLAST+1)
#define IDS_NOCARTS         (FSUM_MSGLAST+2)
#define IDS_WINDOWS         (FSUM_MSGLAST+3)
#define IDS_SPOOLER         (FSUM_MSGLAST+4)

#define IDS_UPPER           (FSUM_MSGLAST+5)
#define IDS_LOWER           (FSUM_MSGLAST+6)
#define IDS_MANUAL          (FSUM_MSGLAST+7)
#define IDS_ENVELOPE        (FSUM_MSGLAST+8)
#define IDS_AUTO            (FSUM_MSGLAST+9)

#define IDS_POINT           (FSUM_MSGLAST+10)
#define IDS_BOLD            (FSUM_MSGLAST+11)
#define IDS_ITALIC          (FSUM_MSGLAST+12)

#define IDS_DUPVBIND        (FSUM_MSGLAST+13)
#define IDS_DUPHBIND        (FSUM_MSGLAST+14)
#define IDS_DUPLBIND        (FSUM_MSGLAST+15)
#define IDS_DUPSBIND        (FSUM_MSGLAST+16)

#define IDS_LETTER          (FSUM_MSGLAST+17)
#define IDS_LEGAL           (FSUM_MSGLAST+18)
#define IDS_LEDGER          (FSUM_MSGLAST+19)
#define IDS_EXEC            (FSUM_MSGLAST+20)
#define IDS_A3              (FSUM_MSGLAST+21)
#define IDS_A4              (FSUM_MSGLAST+22)
#define IDS_B5              (FSUM_MSGLAST+23)

#define SF_SOFTFONTS        (FSUM_MSGLAST+24)

#define NULL_CART           (FSUM_MSGLAST+25)

#define NO_QUEUE_MEMORY     (FSUM_MSGLAST+26)

#ifdef SOFTFONTS_ENABLED
#define SFID_DOT            (FSUM_MSGLAST+27)
#endif

/* error string constants */
#define MAX_PERM_DL         (ERROR_BASE +1)

/* warning string constants */
#define SOFT_LIMIT          (WARNING_BASE +1)
