/*
 * $Revision:   1.0  $
 *
 *     $Date:   18 Feb 1989 15:16:50  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   P:/deskjet/inc/vcs/fonts.h_v  $
 *
 *      $Log:   P:/deskjet/inc/vcs/fonts.h_v  $
 * 
 *    Rev 1.0   18 Feb 1989 15:16:50   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

#define abs(a)  ((a) > 0? (a): (-(a)))

#define DEFAULT_HEIGHT  50
#define DEFAULT_WIDTH   30

#define HP_LOGFONT     1
#define HP_TEXTMETRIC  2
#define HP_FONTINFO    3
#define HP_DONTCARE    4
#define HP_TEXTXFORM   5

#define CHARSET_WEIGHT		14
#define FACENAME_WEIGHT     13
#define PITCH_WEIGHT        11
#define FAMILY_WEIGHT       10
#define LARGE_HEIGHT_WEIGHT  4
#define HEIGHT_WEIGHT        3
#define WIDTH_WEIGHT         0
#define ITALIC_WEIGHT        4
#define WEIGHT_WEIGHT        5      /* this is a right shift */

#define NFACES 4
#define COURIER     0
#define LINEPR      1
#define TMSRMN      2
#define HELV        3


