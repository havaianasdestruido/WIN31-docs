/*
 * memoman.h
 *
 * Copyright (C) 1988,1989 Aldus Corporation.  All rights reserved.
 * Copyright (C) 1989 Microsoft Corporation.
 * Copyright (C) 1989 Hewlett-Packard Company.
 * Company confidential.
 *
 * $Revision:   1.1  $
 *
 *     $Date:   02 Aug 1989  9:28:20  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/memoman.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/memoman.h_v  $
 * 
 *    Rev 1.1   02 Aug 1989  9:28:20   steved
 * 
 * 	Added description.
 * 
 * 
 *    Rev 1.0   02 Aug 1989  9:23:10   steved
 *
 * 	Obtained from HPPCL driver.  Will probably be needed for softfonts
 * 	and externalization of cartridges.	
 * 
 */

#define MINMEM	    50000	/*minimum KB to image a page, don't let
                                    soft fonts use more than this*/
#define MAXSOFTNUM  32		/*maximum number of fonts that may be
                                  downloaded*/
#define MAXSOFTPERPG 16		/*maximum number of fonts that may be used
                                  per page*/

#define CharMEM(i)  ((17*i)>>2)	    /*i= number of characters*/

/*number of bytes per raster line*/
#define RasterMEM(i) (i+10)	    /*i= number of bytes on raster line*/

#ifdef SEG_PHYSICAL
BOOL FAR PASCAL DownLoadSoft(LPDEVICE, short);
void FAR PASCAL UpdateSoftInfo(LPDEVICE, LPFONTSUMMARYHDR, short);
#endif
