/*
 *      File:   dump.c
 *
 * $Revision:   1.5  $
 *
 *     $Date:   13 Jan 1990 18:08:30  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/dump.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/dump.c_v  $
 * 
 *    Rev 1.5   13 Jan 1990 18:08:30   steved
 * 
 * 	Changed size of character array used to pass the font escape string
 * 	to LoadFontString.
 * 
 *    Rev 1.4   27 Oct 1989 13:12:48   steved
 * 
 * 	Added debug code.
 * 
 *    Rev 1.3   16 Aug 1989 16:00:32   steved
 * 
 * 	Modified code that determines whether printer is DeskJet or
 * 	DeskJet PLUS.  Changed eps_line_out and ch_line_out.
 * 
 *    Rev 1.2   13 Jun 1989 10:12:20   steved
 * 
 * 	Created new max look ahead constants for DeskJet (1/3 inch)
 * 	and DeskJet PLUS (2/3 inch).  Added code to set the max
 * 	look ahead based on lpDevice->prtIndex.  Added code to set
 * 	point_size and num_passes based on lpDevice->prtIndex (this
 * 	happens only if we cannot lock the fontsummary).
 * 
 *    Rev 1.1   24 May 1989  9:34:06   steved
 * 
 * 	Reversed code for portrait and landscape in first part of
 * 	code to workaround C5.1 compiler bug.  Compiler was not
 * 	generating a segment for bmp (far pointer to char).  Reversing
 * 	code caused segment to be generated.  Bug submitted to MS.
 * 
 *    Rev 1.0   18 Feb 1989 18:07:12   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */



#undef LASERJET
#include "generic.h"
#include "resource.h"
#include "strings.h"
#define FONTMAN_UTILS
#include "fontman.h"
#define SEG_PHYSICAL
#ifdef LASERJET
#include "memoman.h"
#endif
#include "utils.h"
#include "message.c"
#include "lockfont.c"

#define MAXINBYTES              127
#define MAX_LOOK_AHEAD_DJ       100  /* 1/3 inch */
#define MAX_LOOK_AHEAD_DJ_PLUS  200  /* 2/3 inch */
#define ONE_PASS                 49  /* ascii character '1' */
#define TWO_PASS                 50  /* ascii character '2' */
#define THREE_PASS               51  /* ascii character '3' */
#define FOUR_PASS                52  /* ascii character '4' */

#ifdef DEBUG
	#undef LOCAL_DEBUG
#endif

#ifdef LOCAL_DEBUG
	#define DBGtrace(msg)            DBMSG(msg)
	#define DBGErr(msg)              DBMSG(msg)
	#define DBGdump(msg)             DBMSG(msg)
	#define DBGepslineout(msg)       DBMSG(msg)
	#define DBGchlineout(msg)        DBMSG(msg)
	#define DBGsendtoprinter(msg)    DBMSG(msg)
#else
	#define DBGtrace(msg)            /* null */
	#define DBGErr(msg)              /* null */
	#define DBGdump(msg)             /* null */
	#define DBGepslineout(msg)       /* null */
	#define DBGchlineout(msg)        /* null */
	#define DBGsendtoprinter(msg)    /* null */
#endif

/* Forward Procs */
short far PASCAL dump(LPDEVICE);
static short eps_line_out(LPDEVICE, LPSTR, short, short);
static void epsstrip(LPSTR, short);
short far PASCAL ch_line_out(LPDEVICE, short, char);
static void changeFont(LPDEVICE, short);
static char CalcRaw(WORD, LPSTR, LPSTR);
static short PackBits(LPDEVICE, WORD);
static void  send_to_printer(LPDEVICE, LPSTR, short); 
short text_output = 0;

/*	dump		
 *
 *	Dump bitmap to printer, strip out extra white space, send out text, 
 *	compact the graphics.
 */
short far PASCAL dump(lpDevice)
	LPDEVICE lpDevice;
	{		     
	LPSTR bmp;			
	short y, height, widthbytes, ypos;
	int err = SUCCESS;

	DBGdump(("dump(): ENTER\n"));

	widthbytes = lpDevice->epBmpHdr.bmWidthBytes;
	height = lpDevice->epBmpHdr.bmHeight;

	DBGtrace(("   In dump:	epScaleFac = %d	height = %d	widthbytes = %d\n", lpDevice->epScaleFac,
				 height, widthbytes));

	if (lpDevice->epType == (short) DEV_LAND)
		ypos = lpDevice->epXOffset - (lpDevice->epPF.BandWidth << lpDevice->epScaleFac);
	else
		ypos = lpDevice->epYOffset - (lpDevice->epPF.BandHeight << lpDevice->epScaleFac);

  	DBGtrace(("   In dump:	ypos = %d\n", ypos));

	ymoveto(lpDevice, ypos);

	DBGtrace(("   In dump:	after call to ymoveto\n"));
	
	if (lpDevice->epType != (short)DEV_LAND)
		{

		DBGtrace(("   In dump:	portrait mode\n"));
		
		bmp = lpDevice->epBmp;
			     
		for (y = 0; y < height; y++)
			{  
			epsstrip(bmp, widthbytes);
			err = eps_line_out(lpDevice, bmp, widthbytes, y);
			bmp += widthbytes;
			}
		}
	else			/* landscape mode */

		{
		/* need to transpose for landscape mode
		 */
		char xpos1[BYTESIZE], xpos2[BYTESIZE];
		register short heightbytes, scanline;
		short x;
		LPSTR buffer;


#ifdef LASERJET
		stripbits = FALSE;			/* no bit stripping in landscape */
#endif

		DBGtrace(("   In dump:	landscape mode\n"));
		
		heightbytes = height / 8;	/* in bytes */

		for (scanline = 0; scanline < widthbytes; scanline++)
			{			      
			bmp = lpDevice->epBmp + scanline;

			for (y = heightbytes; y;)
				{		
				y--;
				for (x = BYTESIZE; x; bmp += widthbytes)
					xpos1[--x] = *bmp;
						   
				dmTranspose(xpos1, xpos2, 1);
				buffer = lpDevice->epBuf + y;

				for (x = 0; x < BYTESIZE; buffer += heightbytes)
					*buffer = xpos2[x++];
				}

		    	epsstrip(buffer = lpDevice->epBuf, height);	    
		
			for (x = 0; x < BYTESIZE; x++, buffer += heightbytes)
				err = eps_line_out(lpDevice, buffer, heightbytes, scanline*BYTESIZE + x); 
			}
		}

	DBGdump(("dump(): EXIT, returning %d\n", err));

	return (err);
	}

/*	eps_line_out - resets the printer to accept n bytes in graphics mode
 *		 calculate n by taking out null bytes at the end of the raster line;
 *		 Call ch_line_out if a text_baseline lies within the look_ahead value
 *               of the current graphics row.  Also call PackBits to compact the
 *               graphics.  Count empty raster rows and send vertical movement cmd.
 *	buf - long pointer to stream of bitmap ready to be sent to the printer
 *	buflen - length of the data stream
 *	y - raster row in the current band.
 */
static short eps_line_out(lpDevice, buf, buflen, y)
	LPDEVICE lpDevice;			
	LPSTR buf;
	short buflen,
	      y;			
	{	
	register LPSTR bufptr;				
	short ypos, n, err = SUCCESS;
	WORD	topack;
	ESCtype escape;
	short maxlookahead;

	DBGepslineout(("eps_line_out(): ENTER\n"));

	/* Determine maxlookahead value based on printer.  HACK:  In resource
	 * file, DEVNAME_BASE+0, +1, & +2 are DeskJet.  DEVNAME_BASE+3, +4, +5,
	 * +6, & +7 are DeskJet PLUS.  Should rewrite this someday to parse
	 * the string in the resource file to determine which printer we have.
	 */
	switch (lpDevice->prtIndex)
		{
		case DESKJET_None:
		case DESKJET_128K:
		case DESKJET_256K:
			maxlookahead = MAX_LOOK_AHEAD_DJ;
			break;
		case DESKJET_PLUS_None:
		case DESKJET_PLUS_128K:
		case DESKJET_PLUS_256K:
		case DESKJET_PLUS_384K:
		case DESKJET_PLUS_512K:
			maxlookahead = MAX_LOOK_AHEAD_DJ_PLUS;
			break;
		default:
			maxlookahead = MAX_LOOK_AHEAD_DJ;  /* set to smallest look ahead */
			break;
		}

	/*strip off trailing white
	 */
	for (bufptr = buf + buflen; buflen; --buflen)
		if (*--bufptr)	      
			break;					
	DBGtrace(("In eps_line_out(): next text_baseline = %d buflen = %d\n",
				 lpDevice->text_baseline, buflen));

	text_output = 0;			
	/* Calculate absolute vertical position */
	if (lpDevice->epType == (short) DEV_LAND)
		ypos = lpDevice->epXOffset - (lpDevice->epPF.BandWidth << lpDevice->epScaleFac) +
				 (y << lpDevice->epScaleFac);
	else
		ypos = lpDevice->epYOffset - (lpDevice->epPF.BandHeight << lpDevice->epScaleFac) +
				 (y << lpDevice->epScaleFac);

	DBGtrace(("In eps_line_out(): ypos = %d\n", ypos));
						  
	/* Do we have to mix text and graphics?? */
	if (lpDevice->epMode & TEXTFLAG)  
		{				   

  	   DBGtrace(("In eps_line_out(): mix text & graphics\n"));

		/* Check to see if the baseline of the next text in the queue
		   is within the look_ahead value of your current position */
		if (lpDevice->text_baseline <= ypos + maxlookahead)	
			{
			/* Postion vertically if previous raster rows were empty */

		  	if (lpDevice->empty_raster_row)			     
				{			  
				ymoveto(lpDevice, ypos);
				lpDevice->empty_raster_row = 0;
				}
		  	/* Send out text */				       			   
			
			if (!(ch_line_out(lpDevice, ypos, TRUE)))
				lpDevice->epMode &= ~TEXTFLAG;
			
			}
		}
	/* If text was actually sent out, reposition for the next raster row */

	if (text_output)
		{					   	
		ymoveto(lpDevice, ypos);
		xmoveto(lpDevice, lpDevice->epXOffset);
		lpDevice->empty_raster_row = 0;	
		}
	/* If buflen != 0 then there is data in the current raster row. */

	if (buflen)
		{
               	if (lpDevice->empty_raster_row)
			{
			ymoveto(lpDevice, ypos);
			lpDevice->empty_raster_row = 0;	
	  		}  

		n = buflen;
	   	buflen = 0;     	  
		lpDevice->buffer_ptr = buf;
	  	lpDevice->compact_ptr = (LPSTR)lpDevice->compactbuf;  	  
 		
 		/* Compact the current raster row */	  
		while (n) 
			{
			topack = (n < MAXINBYTES) ? n : MAXINBYTES;
			buflen += PackBits(lpDevice, topack);
			n -= topack;
			}	  
		/* Send out graphics ESC sequence */			  
		n = MakeEscape((lpESC)&escape, HP_RESET, buflen);
		err = myWrite(lpDevice,(LPSTR)&escape, n);
		/* Send out compacted raster data */			
	  	err = myWrite(lpDevice, (LPSTR)lpDevice->compactbuf, buflen); 

#ifdef DEBUG
	/*	debugEsc((LPSTR)&escape, n);  */
#endif
		}				
	else	/*empty raster line  */
	  	lpDevice->empty_raster_row++;   

	DBGepslineout(("eps_line_out(): EXIT, returning %d\n", err));

	return (err);
	}

#ifdef DEBUG
static void debugEsc(pstr, count)
	LPSTR pstr;
	short count;
	{
	int i = 0;
	short escflag;
	DBGtrace(("string: "));

	for (i = 0; i < count; i++, pstr++)
		if (*pstr == '\033')
			DBGtrace(("ESC"));
		else
			DBGtrace(("%c", *pstr));

	DBGtrace(("\n"));
	}
#endif


/*	invert bitmap, incoming data has 1 as white on the screen,
 *	turn it into zero so that it is not printed on the printer
 */
static void epsstrip(buf, n)
	LPSTR buf;
	register short n;			
	{
	while (n--)
		{
		*buf = ~*buf;
		buf++;
		}
	}


/* ch_line_out
*
*  output all the character strings before y, return zero if there is
*  nothing left in the queue of character strings;
*
*  Also, to correctly mix text and graphics with minimal throughput degradation,
*  the look_ahead value must be dynamically changed.
*
*	lpDevice 	- Device structure
*	y	 	- if vary_look_ahead is true then y is the current vertical
*			  position; if false then print all text up to y.
*	vary_look_ahead - flag indicating if we are mixing text and graphics. If
*			  not, then we need not worry about a look_ahead value.  
*/

short far PASCAL ch_line_out(lpDevice, y, vary_look_ahead)
LPDEVICE lpDevice;  
short y;						 
char vary_look_ahead;
{
	register LPFONTSUMMARYHDR lpFontSummary;
	short  i, j, maxlookahead;				
	unsigned short tag;
        ELEMENT far * ele;	 
        LPSTR base,pstr;
        HANDLE yPQ;	      	
	short point_size = 0;
	char num_passes, locked = 1;
	short err;

	DBGchlineout(("ch_line_out(): ENTER\n"));

	/* Determine maxlookahead value based on printer.
	 */
	switch (lpDevice->prtIndex)
		{
		case DESKJET_None:
		case DESKJET_128K:
		case DESKJET_256K:
			maxlookahead = MAX_LOOK_AHEAD_DJ;
			break;
		case DESKJET_PLUS_None:
		case DESKJET_PLUS_128K:
		case DESKJET_PLUS_256K:
		case DESKJET_PLUS_384K:
		case DESKJET_PLUS_512K:
			maxlookahead = MAX_LOOK_AHEAD_DJ_PLUS;
			break;
		default:
			maxlookahead = MAX_LOOK_AHEAD_DJ;  /* set to smallest look ahead */
			break;
		}
				   	
        yPQ = lpDevice->epYPQ;
	/* Acquire access to the text queue */
        base = GlobalLock(lpDevice->epHeap);

/* 	lmemset((LPSTR)lpDevice->local_queue, 0, sizeof(lpDevice->local_queue));   */

	DBGtrace(("In ch_line_out: y = %d, base = %lp", y, base ));   
	
      	if (!vary_look_ahead)   /* Use the passed in y value as is. There	     
				   is no graphics between the current
				   vertical position and y.  */
		{
		DBGtrace(("!vary_look_ahead\n"));

		if (lpDevice->start_queue != lpDevice->index)
			send_to_printer(lpDevice, base, y);  

	        for (;;)
        		{		  
		
		        if ((tag = MinPQ(yPQ)) == 0xFFFF)
				break;

   		        ele = (ELEMENT far *) (base + tag);
				
			lpDevice->text_baseline = ele->y;
			DBGtrace(("ele->y = %d\n", ele->y));   

        	        if (ele->y > y)
				break;

	                if (tag != ExtractPQ(yPQ))
        	                {
                	        /* FatalExit(0x05) */	
				break;
	                        }  						  

#ifdef DEBUG			
			DBGtrace(("	string = "));
			pstr = ele->pstr;
			for (i = 0; i < ele->count; i++, pstr++)
				DBGtrace(("%c", *pstr));
			DBGtrace(("\n"));
#endif					
			/* Position for text */
	                ymoveto(lpDevice, ele->y);
        	        xmoveto(lpDevice, ele->x);
					       
			/* Font change necessary? */
			if (ele->ctl != lpDevice->current_ctl) 
				{
				changeFont(lpDevice, ele->ctl);
				lpDevice->current_ctl = ele->ctl;
				}
						   
			/* Send out text */
	                myWrite(lpDevice, ele->pstr, ele->count);
        	        lpDevice->epCurx += ele->size;
			text_output = 1;
			}			  
		}
		else	/* Look_ahead value needs to be varied for two pass
			   fonts mixed with graphics. */
			{					
			DBGtrace(("vary_look_ahead\n"));
		        if ((tag = MinPQ(yPQ)) != 0xFFFF)
				{
	   		        ele = (ELEMENT far *) (base + tag);

				if (lpDevice->start_queue == lpDevice->index)
					lpDevice->text_baseline = ele->y;
				DBGtrace(("ele->y = %d\n", ele->y));   

				if (!(lpFontSummary = lockFontSummary(lpDevice)))
					{
					locked = 0;
					DBGtrace(("could *not* lock FontSummary\n"));
					}
		
				/* Does the next text to be printed lie within
				   the MAXIMUM look_ahead value? */				

				lpDevice->max_point_size = 0;

				for (i = lpDevice->start_queue; i != lpDevice->index;
					  (i < (LOCAL_Q_SIZE - 2)) ? i++ : (i = 0))
					{
					if (locked)
						{
						point_size = lpFontSummary->f[((ELEMENT far *)(base +
                               lpDevice->local_queue[i]))->ctl].dfPoints;
						num_passes = lpFontSummary->f[((ELEMENT far *)(base +
                               lpDevice->local_queue[i]))->ctl].num_passes;
						}
					else
						/* If couldn't lock FontSummary, assume worst case */
						switch (lpDevice->prtIndex)
							{
							case DESKJET_None:
							case DESKJET_128K:
							case DESKJET_256K:
								point_size  = 14;
								num_passes  = TWO_PASS;
								break;
							case DESKJET_PLUS_None:
							case DESKJET_PLUS_128K:
							case DESKJET_PLUS_256K:
							case DESKJET_PLUS_384K:
							case DESKJET_PLUS_512K:
								point_size  = 30;
								num_passes  = FOUR_PASS;
								break;
							default:
								point_size  = 14;
								num_passes  = TWO_PASS;
								break;
							}
				
					DBGtrace(("	point_size = %d", point_size));				
					DBGtrace(("	num_passes = %c", num_passes));
				
					if (point_size > lpDevice->max_point_size)
						{		  
  						lpDevice->max_point_size = point_size;   
						lpDevice->look_ahead = point_size * 6;
						}
					DBGtrace(("	lpDevice->look_ahead = %d", lpDevice->look_ahead));


					}


				while (ele->y <= y + maxlookahead)
					{
					/* Check to see if we have access to the FontSummary table */

					if (locked)
						{
						point_size = lpFontSummary->f[ele->ctl].dfPoints;
						num_passes = lpFontSummary->f[ele->ctl].num_passes;
						}
					else
						/* If couldn't lock FontSummary, assume worst case */
						switch (lpDevice->prtIndex)
							{
							case DESKJET_None:
							case DESKJET_128K:
							case DESKJET_256K:
								point_size  = 14;
								num_passes  = TWO_PASS;
								break;
							case DESKJET_PLUS_None:
							case DESKJET_PLUS_128K:
							case DESKJET_PLUS_256K:
							case DESKJET_PLUS_384K:
							case DESKJET_PLUS_512K:
								point_size  = 30;
								num_passes  = FOUR_PASS;
								break;
							default:
								point_size  = 14;
								num_passes  = TWO_PASS;
								break;
							}
				
					DBGtrace(("	point_size = %d", point_size));
					DBGtrace(("	num_passes = %c", num_passes));
				
					if (point_size > lpDevice->max_point_size)
						{		  
  						lpDevice->max_point_size = point_size;   
						lpDevice->look_ahead = point_size * 6;
						}
					DBGtrace(("	lpDevice->look_ahead = %d", lpDevice->look_ahead));
										
					/* Put pointer to heap onto the local queue */
					lpDevice->local_queue[lpDevice->index] = tag;

					if (lpDevice->index < (LOCAL_Q_SIZE - 2))
						lpDevice->index++;   
					else
						lpDevice->index = 0;

					DBGtrace(("	lpDevice->index = %d", lpDevice->index));
					DBGtrace(("	count = %d\n", ((ELEMENT far *)(base +
                        lpDevice->local_queue[lpDevice->index-1]))->count));
	
		        	        if (tag != ExtractPQ(yPQ))
						{
						DBGtrace(("ExtractPQ tag != MinPQ tag\n"));
						}

#ifdef DEBUG
				DBGtrace(("EXTRACTING FROM QUEUE\n"));
					DBGtrace(("	y = %d	", ele->y));
					DBGtrace(("	string = "));
					pstr = ele->pstr;
					for (j = 0; j < ele->count; j++, pstr++)
						DBGtrace(("%c", *pstr));

					DBGtrace(("\n"));
					DBGtrace(("	tag = %d\n", tag)); 
#endif	
					

				        if ((tag = MinPQ(yPQ)) == 0xFFFF)			     
						{
						DBGtrace(("	MinPQ Error\n"));
						break;
						}

	   			        ele = (ELEMENT far *) (base + tag);			     
					if (lpDevice->start_queue == lpDevice->index)
						lpDevice->text_baseline = ele->y;
					DBGtrace(("	next ele->y to be compared = %d\n", ele->y));
											       
					}	
													     

					      							
#ifdef LASERJET

				for( ; i < lpDevice->index; i++)  /* Stuff still in lpDevice->local_queue */
               {                              /* needs to be put back in the text queue */
#ifdef DEBUG
					DBGtrace(("	next baseline = %d\n", lpDevice->text_baseline));
					DBGtrace(("PUTTING ENTRIES BACK IN TEXT QUEUE.\n"));

					DBGtrace(("	y = %d	",
					         ((ELEMENT far *) (base + lpDevice->local_queue[i]))->y));
					DBGtrace(("	string = "));
					pstr = ((ELEMENT far *) (base + lpDevice->local_queue[i]))->pstr;
					for (j = 0;
					     j < ((ELEMENT far *) (base + lpDevice->local_queue[i]))->count;
					     j++, pstr++)
						DBGtrace(("%c", *pstr));

					DBGtrace(("\n"));
#endif	
					

					tag = (unsigned short)((LPSTR)((ELEMENT far *)
					      (base + lpDevice->local_queue[i])) - base); 
					DBGtrace(("	tag = %d\n", tag)); 
					if ((err = InsertPQ(lpDevice->epYPQ, tag,
				       ((ELEMENT far *) (base + lpDevice->local_queue[i]))->y)) == ERROR)
						DBGtrace(("NO ROOM IN THE TEXT QUEUE\n"));

					}				
#endif
				
				unlockFontSummary(lpDevice);
				}			
			send_to_printer(lpDevice, base, y);
			}						 



        GlobalUnlock(lpDevice->epHeap);

	DBGchlineout(("ch_line_out(): EXIT, returning %s\n",
		(((tag == 0xFFFF) && (lpDevice->start_queue == lpDevice->index))
		? "FALSE" : "TRUE")));

	return (((tag == 0xFFFF) && (lpDevice->start_queue == lpDevice->index))
		? FALSE: TRUE);
}


static void  send_to_printer(lpDevice, base, y)
LPDEVICE lpDevice;
LPSTR base;		   
short y;
{
LPSTR pstr;
short  i, j;				

	DBGsendtoprinter(("send_to_printer(): ENTER\n"));

	/* Send to the printer all of the text that has 
	   a baseline less than the current vertical
	   postition + the computed look_ahead value */

	DBGtrace(("start_queue = %d	index = %d    text_baseline = %d\n", lpDevice->start_queue,
				lpDevice->index, lpDevice->text_baseline));
	i = lpDevice->start_queue;
	DBGtrace(("local_queue[start]->y = %d	look_ahead = %d    y = %d\n",
            ((ELEMENT far *) (base + lpDevice->local_queue[i]))->y, lpDevice->look_ahead, y));
			
	for (i = lpDevice->start_queue; (i != lpDevice->index) &&
		 (((ELEMENT far *) (base + lpDevice->local_queue[i]))->y <= 
			y + lpDevice->look_ahead); (i < (LOCAL_Q_SIZE - 2)) ? i++ : (i = 0))    
		{
					   
#ifdef DEBUG
		DBGtrace(("SENDING TO PRINTER\n"));
		DBGtrace(("	string = "));
		pstr = ((ELEMENT far *) (base + lpDevice->local_queue[i]))->pstr;
		for (j = 0; j < ((ELEMENT far *) (base + lpDevice->local_queue[i]))->count; j++, pstr++)
			DBGtrace(("%c", *pstr));

		DBGtrace(("\n"));
		DBGtrace(("i = %d", i));
		DBGtrace(("	local_x = %d", ((ELEMENT far *) (base + lpDevice->local_queue[i]))->x));
		DBGtrace(("	local_y = %d", ((ELEMENT far *) (base + lpDevice->local_queue[i]))->y));
		DBGtrace(("\n"));
#endif	
					
		/* Position for the text */
               	ymoveto(lpDevice, ((ELEMENT far *) (base + lpDevice->local_queue[i]))->y);
      		        xmoveto(lpDevice, ((ELEMENT far *) (base + lpDevice->local_queue[i]))->x);
						
		/* Do we need to change the font? */
		if (((ELEMENT far *) (base + lpDevice->local_queue[i]))->ctl != lpDevice->current_ctl) 
			{
			changeFont(lpDevice, ((ELEMENT far *) (base + lpDevice->local_queue[i]))->ctl);
			lpDevice->current_ctl = ((ELEMENT far *) (base + lpDevice->local_queue[i]))->ctl;
			}
		/* Send out the text */
		myWrite(lpDevice, (LPSTR)((ELEMENT far *) (base + lpDevice->local_queue[i]))->pstr,
		        ((ELEMENT far *) (base + lpDevice->local_queue[i]))->count);
		lpDevice->epCurx += ((ELEMENT far *) (base + lpDevice->local_queue[i]))->size;
		text_output = 1;					      
		if ((i + 1) < (LOCAL_Q_SIZE - 1))
			lpDevice->start_queue = i + 1;
		else
			lpDevice->start_queue = 0;			
			
		if (i != lpDevice->index)
			lpDevice->text_baseline = ((ELEMENT far *) (base + lpDevice->local_queue[i]))->y;
		}

	DBGsendtoprinter(("send_to_printer(): EXIT\n"));

}



static void changeFont(lpDevice, ctl)
LPDEVICE lpDevice;  
short ctl;		   
{
char temp[FONT_ESCAPE_LENGTH];
short err;

/*DBGtrace(("changeFont(): fontind to print is %d\n", ctl)); */
  
if (LoadFontString(lpDevice, (LPSTR)temp, sizeof (temp), fontescape, ctl))
	{
/*	DBGtrace(("changeFont(): escape is %ls\n", (LPSTR)temp));  */
	/*	Send escape sequence to set font.
	 */
	err = myWrite(lpDevice, (LPSTR)temp, lstrlen((LPSTR)temp));
				
	}
else 
#ifdef LASERJET
if (!DownLoadSoft(lpDevice, ctl))
	{
	if (!(lpDevice->epFontSub))
		{
		/*send wrning message
		 */
   		WarningMsg(lpDevice, SOFT_LIMIT);
		lpDevice->epFontSub = TRUE;
		}
#endif

	/*send escape for default courier			  
	 */
	err = myWrite(lpDevice, FONT_DEFAULT);
/*	}	    */

}


/* this should be a Mac ToolBox lookalike
 * n must be <= 127
 */
static short PackBits(lpDevice, n)
LPDEVICE lpDevice;
WORD	n;
{
	LPSTR	lpIn = lpDevice->buffer_ptr;
	LPSTR	lpOut = lpDevice->compact_ptr;
	char	runcount;
	char	rawrunbuf[MAXINBYTES];
	LPSTR	pRaw;
	char	nraw;
	char	state;
	char	rawcount;
	char	twins;
	short	buflen = 0;
	short   err = SUCCESS;		     

	if (n <= 0 || n > 127) {
		DBGtrace(("PackBits: n=%u\n", n));
		err = ERROR;
		goto cu0;
	}

	/* calculate raw run counts
	 */
	nraw = CalcRaw (n, lpIn, rawrunbuf);
	if (nraw <= 0 || nraw > 127) {
		DBGtrace(("PackBits: nraw=%u\n",nraw));
		err = ERROR;
		goto cu0;
	}

	/* initialize a few things
	 */
	pRaw = rawrunbuf;
	state = INITIAL;

	/* go through the raw run count array
	 */
	while (nraw--) {

		rawcount = *pRaw++;

		if (rawcount < 1 || rawcount > 127) {
			DBGtrace(("PackBits: rawcount=%d\n",rawcount));
			err = ERROR;
			goto cu0;
		}

		if (state == INITIAL) {
			if (rawcount == 1) {
				state = LITERAL;
				runcount = 1;
			} else if (rawcount == 2) {
				state = UNDECIDED;
				runcount = 2;
			} else {	/* rawcount >= 3 */
				/* state = INITIAL; */
				/* write replicate run and update ptrs
				 */
				*lpOut++ = -(rawcount - 1);
				*lpOut++ = *lpIn;
				buflen += 2;
				lpIn += rawcount;
			}

		} else if (state == LITERAL) {
			if (rawcount < 3) {
				runcount += rawcount;
			} else {
				state = INITIAL;
				/* write literal run and update ptrs
				 */
				*lpOut++ = runcount - 1;
				if (runcount < 1 || runcount > 127) {
					DBGtrace(("PackBits: runcount=%d\n",runcount));
					goto cu0;
				}
				lmemcpy (lpOut, lpIn, runcount);
				lpOut += runcount;
				buflen += runcount + 1;
				lpIn += runcount;
				/* write replicate run and update ptrs
				 */
				*lpOut++ = -(rawcount - 1);
				*lpOut++ = *lpIn;
				buflen += 2;
				lpIn += rawcount;
			}

		} else {	/* state = UNDECIDED */
			if (rawcount == 1) {
				state = LITERAL;
				runcount++;
			} else if (rawcount == 2) {
				/* state = UNDECIDED */
				runcount += 2;
			} else {	/* rawcount >= 3 */
				state = INITIAL;
				if (runcount < 1 || runcount > 127) {
					DBGtrace(("PackBits: runcount=%d\n",runcount));
					goto cu0;
				}
				/* write out runcount/2 twin replicate runs */
				for (twins = (runcount>>1); twins--; ) {
					*lpOut++ = 0xFF;
					*lpOut++ = *lpIn;
					buflen += 2;
					lpIn += 2;
				}
				/* write out this replicate run
				 */
				*lpOut++ = -(rawcount - 1);
				*lpOut++ = *lpIn;
				buflen += 2;
				lpIn += rawcount;
			}
		} /* end of UNDECIDED case */

	} /* end of main for loop */

	/* clean up hanging states
	 */
	if (state == LITERAL) {
		if (runcount < 1 || runcount > 127) {
			DBGtrace(("PackBits: runcount=%d\n",runcount));
			goto cu0;
		}
		/* write out literal run
		 */
		*lpOut++ = runcount - 1;
		lmemcpy (lpOut, lpIn, runcount);
		lpOut += runcount;
		buflen += runcount + 1;
		lpIn += runcount;
	}
	else if (state == UNDECIDED) {
		if (runcount < 1 || runcount > 127) {
			DBGtrace(("PackBits: runcount=%d\n",runcount));
			goto cu0;
		}
		/* write out runcount/2 twin replicate runs
		 */
		for (twins = (runcount>>1); twins--; ) {
			*lpOut++ = 0xFF;
			*lpOut++ = *lpIn;
			buflen += 2;
			lpIn += 2;
		}
	}  
lpDevice->buffer_ptr = lpIn;
lpDevice->compact_ptr = lpOut;

cu0: return(buflen);

} /* that's all, folks */


static char CalcRaw (n, lpIn, rawrunbuf)
WORD	n;
LPSTR	lpIn;
LPSTR	rawrunbuf;
{
	char ncounts = 0;
	char thisbyte;
	char cnt = 1;
	char runbyte = *lpIn++;

	while (--n) {
		thisbyte = *lpIn++;
		if (thisbyte == runbyte) {
			cnt++;
		} else { /* write prev raw run, & start a new one */
			*rawrunbuf++ = cnt;
			ncounts++;
			cnt = 1;
			runbyte = thisbyte;
		}
	}
	*rawrunbuf = cnt;
	return (++ncounts);
}


