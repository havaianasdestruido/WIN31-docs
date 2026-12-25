/************************************************************************/
/*	File: WMCap2.c							*/
/*		This file contains the routines for the Fast Window     */
/*	frame drawing stuff.						*/
/*	Written by: Sankar.						*/
/*	Written on: 03/28/91.						*/
/************************************************************************/

/* 
 * NOTE: If FASTFRAME is false then this whole file is not included in the
 * link process.
 */

#ifdef FASTFRAME

#include  "user.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  DeleteFrameBitmaps() -						    */
/*									    */
/*  NOTE: The frame bitmaps are kept in pairs of ACTIVE and INACTIVE colored*/
/*  bitmaps. If the active and inactive colors are the same, then we use the*/
/*  same bitmap for both active and inactive frames/captions.		    */
/*        You can delete these bitmaps (using this function) only in pairs. */
/*--------------------------------------------------------------------------*/
void FAR PASCAL DeleteFrameBitmaps(int	iStartIndex, int iEndIndex)
{
  HBITMAP    (*phBitmap)[2];	/* phBitmap is a ptr to a 2 element array */

  phBitmap = (HBITMAP (*)[2]) Frame.hFrameBitmap[iStartIndex];

  while(iStartIndex <= iEndIndex)
    {
      if((*phBitmap)[FB_ACTIVE])
	  DeleteObject((*phBitmap)[FB_ACTIVE]);
      /* Check if the same bitmap is used as active and inactive bitmaps */
      if(((*phBitmap)[FB_ACTIVE] != (*phBitmap)[FB_INACTIVE]) && 
          					(*phBitmap)[FB_INACTIVE])
          DeleteObject((*phBitmap)[FB_INACTIVE]);  /* If not, delete inactive bitmap too */
      (*phBitmap)[FB_ACTIVE] = (*phBitmap)[FB_INACTIVE] = NULL;

      phBitmap++;	/* Move to the next set of active and inactive bitmaps */
      iStartIndex++;
    }
}

/*--------------------------------------------------------------------------*/
/* This brush could be a Stock object also; We should not call UnrealizeObject
 * or SetBrushOrg on stock objects; More over there is no need to align the
 * brush for pure colored solid brushes; So, we find out whether the
 * brush is dithered or not;
 */
/*--------------------------------------------------------------------------*/
BOOL NEAR PASCAL IsPureColoredSolidBrush(HDC  hdc, HBRUSH hBrush)
{
  LOGBRUSH	BrushInfo;

  GetObject(hBrush, sizeof(LOGBRUSH), (LPSTR)&BrushInfo);
  if(BrushInfo.lbStyle == BS_SOLID)
    if(GetNearestColor(hdc, BrushInfo.lbColor) == BrushInfo.lbColor)
      return(TRUE);  /* Yup it is a pure colored Solid brush */
  return(FALSE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateCaptionBitmaps() - 						    */
/*	This creates one huge bitmap that contains all the different parts  */
/*	required to draw a caption bar.				            */
/*									    */
/*   NOTE: This bitmap must be wide enough for the widest possible window   */
/*	   That is why we use the screen width (rgptMinMax[1].x)            */
/*									    */
/*--------------------------------------------------------------------------*/

HBITMAP FAR PASCAL  CreateCaptionBitmaps()
{
  HBITMAP hbm;

  /* Create a bitmap big enough for two captions and Min Max bitmaps */
  hbm = CreateCompatibleBitmap(hdcBits,
  			rgptMinMax[1].x + (cxSize + cxBorder) +
			oemInfo.bmReduce.cx + oemInfo.bmRestore.cx,
			(cyCaption - cyBorder)*2);

  if (hbm)
      SetObjectOwner(hbm, hInstanceWin);

  return (hbm);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetCaptionBitmapsInfo()						    */
/*									    */
/*    This function computes the dimensions of various parts of Caption bar */
/*  and fills up Caption[] with the details.				    */
/*	This array is useful in identifying the location and dimensions of  */
/*  various areas (parts) of the Caption bar bitmap.			    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL GetCaptionBitmapsInfo(FRAMEBITMAP Caption[], HBITMAP hCaptionBitmap)
{
  /* This function computes and fills in the details of different parts of
     the caption bar into the array provided; 
   */
  /* Index 0 = Area 0 (SYSMENU followed by caption bar);
     Index 1 = Area 1 (Min and Max bitmaps attached to the tail of Area 0);
     Index 2 = Area 2 (MDI CHILD SYSMENU followed by caption bar);
     Index 3 = Area 3 (has Min and Restore bitmaps at the tail of Area 2);
     Index 4 = Area 4 (is nothing but the MIN bitmap of Area 1);
     Index 5 = Area 5 (is nothing but the MAX bitmap of Area 1);
     Index 6 = Area 6 (is nothing but the RESTORE bitmap of area 3);
   */
  BITMAP	BitmapInfo;

  GetObject(hCaptionBitmap, sizeof(BITMAP), (LPSTR)&BitmapInfo);

  /* Fill in the details of the Area 0 */
  Caption[0].x = Caption[0].y = 0;
  Caption[0].dx = BitmapInfo.bmWidth - (oemInfo.bmReduce.cx + oemInfo.bmRestore.cx);  
  Caption[0].dy = cyCaption - cyBorder;

  /* Fill in the details of the Area 1 */
  Caption[1].x = Caption[0].dx;
  Caption[1].y = 0;
  Caption[1].dx = (oemInfo.bmReduce.cx + oemInfo.bmZoom.cx); /* Min and Max bitmaps */
  Caption[1].dy = Caption[2].dy = Caption[3].dy = Caption[4].dy = 
  Caption[5].dy = Caption[0].dy;

  /* Fill in the details of Area 2 */
  Caption[2].x = 0;
  Caption[2].y = Caption[0].dy;
  Caption[2].dx = Caption[0].dx;

  /* Fill in the details of Area 3 */
  Caption[3].x = Caption[2].dx;
  Caption[3].y = Caption[2].y;
  Caption[3].dx = Caption[1].dx;

  /* Fill in the details of Areas 4, 5 and 6*/
  Caption[4].x = Caption[1].x;
  Caption[4].y = Caption[5].y = 0;
  Caption[4].dx = oemInfo.bmReduce.cx;
  Caption[5].dx = oemInfo.bmZoom.cx;
  Caption[4].dy = Caption[5].dy = Caption[0].dy;
  Caption[5].x = Caption[6].x = Caption[1].x+Caption[4].dx;
  Caption[6].y = Caption[3].y;
  Caption[6].dx = oemInfo.bmRestore.cx;
  Caption[6].dy = Caption[3].dy;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawIntoCaptionBitmaps()						    */
/*    Draw the different parts of Window Caption bar into		    */
/*    the given bitmap; Use the CaptionInfo[] array to find out the         */
/*    location and dimensions of various areas of the bitmap. 	            */
/*									    */
/*--------------------------------------------------------------------------*/
BOOL FAR PASCAL DrawIntoCaptionBitmaps( HDC   hdc,
					HBITMAP  hCaptionBitmap,
					FRAMEBITMAP CaptionInfo[],
					BOOL	 fActive)
{
  HBRUSH	hbrOld = NULL;
  HBITMAP	hOldBitmap = NULL;
  BOOL		fRetValue = FALSE;
  int		cybmTop;
  int		yTotal, xTotal;

  cybmTop = cyCaption - cySize - cyBorder * 2;
  if(!(hOldBitmap = SelectObject(hdc, hCaptionBitmap)))
      return(FALSE);

  /* BitBlt the SysMenu bitmap */
  BitBlt(hdc, 0, cybmTop, cxSize, cySize, hdcBits, resInfo.dxClose, 0, SRCCOPY);
  /* BitBlt the Min Bitmap */
  BitBlt(hdc, CaptionInfo[1].x, cybmTop, oemInfo.bmReduce.cx, cySize,
                    hdcBits, resInfo.dxReduce, 0, SRCCOPY);
  /* BitBlt the Max Bitmap */
  BitBlt(hdc, CaptionInfo[5].x, cybmTop, oemInfo.bmZoom.cx, cySize, 
  		    hdcBits, resInfo.dxZoom, 0, SRCCOPY);
  /* BitBlt the MDI Child SYS menu bitmap */
  BitBlt(hdc, 0, CaptionInfo[2].y + cybmTop, cxSize, cySize, hdcBits, 
  		    resInfo.dxClose + cxSize, 0, SRCCOPY);
  /* BitBlt the Min Bitmap in Area 3 */
  BitBlt(hdc, CaptionInfo[1].x, CaptionInfo[3].y + cybmTop, oemInfo.bmReduce.cx, 
  		    cySize, hdcBits, resInfo.dxReduce, 0, SRCCOPY);
  /* BitBlt the Restore Bitmap in Area 3 */
  BitBlt(hdc, CaptionInfo[5].x, CaptionInfo[3].y + cybmTop, oemInfo.bmRestore.cx, 
  		    cySize, hdcBits, resInfo.dxRestore, 0, SRCCOPY);

  /* Draw the active or inactive color on the caption bar */
  if(!(hbrOld = SelectObject(hdc, (fActive ? sysClrObjects.hbrActiveCaption :
  					sysClrObjects.hbrInactiveCaption))))
      goto SelObj_Error;   /* Report Error */
  yTotal = (cyCaption - cyBorder) * 2;
  PatBlt(hdc, cxSize+cxBorder, 0, CaptionInfo[1].x - (cxSize+cxBorder),
         	    yTotal, PATCOPY);
  /* Draw the Vertical Black line */
  if(!SelectObject(hdc, sysClrObjects.hbrWindowFrame))
      goto SelObj_Error;   /* Report Error */
  PatBlt(hdc, cxSize, 0, cxBorder, yTotal, PATCOPY);
  /* Draw the Horizontal Black Lines */
  PatBlt(hdc, 0, cyCaption-cyBorder*2, 
  	(xTotal = CaptionInfo[1].x+2*(cxSize+cxBorder)), cyBorder, PATCOPY);
  PatBlt(hdc, 0, yTotal - cyBorder, xTotal, cyBorder, PATCOPY);

  fRetValue= TRUE;	/* Report success */

  /* Select old brushes and bitmaps */
SelObj_Error:
  if(hbrOld)
      SelectObject(hdc, hbrOld);
  SelectObject(hdc, hOldBitmap); /* Select old bitmap back into it */

  return(fRetValue);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateBorderHorzBitmaps()						    */
/*	This function creates a huge bitmap that contains the Horizontal    */
/*	parts of Window Frame and dialog frames. The width of this bitmap   */
/*	must be big enough for the widest window possible; That is why the  */
/*	the screen Width  (rgptMinMax[1].x) is used; 			    */
/*									    */
/*--------------------------------------------------------------------------*/
HBITMAP FAR CreateBorderHorzBitmaps(BOOL fDlgFrame)
{
  HBITMAP hbm;
  /* Create a bitmap big enough for the Horizontal Frame bitmaps */
  hbm = CreateCompatibleBitmap(hdcBits, 
  				  rgptMinMax[1].x, 	      /* Widest Window possible */
				  (fDlgFrame ? 		      /* Is it for Dlg Frame ?  */
				    ((1+CLDLGFRAME)*cyBorder*2) : /* Height of Dlg Frames */
  				    (cySzBorderPlus1 << 1)));   /* Height of Window Frames */

  if (hbm)
      SetObjectOwner(hbm, hInstanceWin);

  return(hbm);
}

/*--------------------------------------------------------------------------*/
/*									    */
/* GetHorzBitmapsInfo()							    */
/*    This function computes the dimensions of various parts of window or  */
/*  Dlg frames that form a part of the Horizontal bitmap and fills up the   */
/*  BorderHBitmap[] with the details.					    */
/*	This array is useful in identifying the location and dimensions of  */
/*  various areas (parts) of the Horizontal bitmap.			    */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR PASCAL GetHorzBitmapsInfo(FRAMEBITMAP  BorderHBitmap[], BOOL fDlgFrame, HBITMAP hHorzBitmap)
{
  /* Index 0 = Area 0 (Top left corner of Window Frame upto left notch);
     Index 1 = Area 1 (Top horizontal Window Frame minus Area 0);
     Index 2 = Area 2 (Bottom left corner of Window frame upto left notch);
     Index 3 = Area 3 (Bottom horizontal Window Frame Minus Area 2);
   */

  int	    iNotch;
  BITMAP BitmapInfo;

  GetObject(hHorzBitmap, sizeof(BITMAP), (LPSTR) &BitmapInfo);

  BorderHBitmap[0].x = BorderHBitmap[2].x = 
  BorderHBitmap[0].y = BorderHBitmap[1].y = 0;

  BorderHBitmap[0].dy = BorderHBitmap[1].dy = 
  BorderHBitmap[2].dy = BorderHBitmap[3].dy =
  BorderHBitmap[2].y  = BorderHBitmap[3].y  = (fDlgFrame ? (1+CLDLGFRAME)*cyBorder :
  							   cySzBorderPlus1);

  iNotch = cxSize + cxSzBorder + cxBorder;

  BorderHBitmap[1].x = BorderHBitmap[0].dx = 
  BorderHBitmap[3].x = BorderHBitmap[2].dx = iNotch+cxBorder;

  BorderHBitmap[1].dx = BorderHBitmap[3].dx = BitmapInfo.bmWidth - (iNotch+cxBorder);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawIntoHorzBitmaps()						    */
/*    Draw the different Horizontal parts of Window frame and Dlg frame into*/
/*    the given bitmap; Use the BorderHBitmap[] array to find out the       */
/*    location and dimensions of various areas of the bitmap. 	            */
/*       The brush origin is kept at the top left corner of the windowframe */
/*    or Dlg frame.							    */
/*									    */
/*--------------------------------------------------------------------------*/
BOOL FAR PASCAL DrawIntoHorzBitmaps(HDC  	hdc,
				    HBITMAP	hHorzBitmap,
				    FRAMEBITMAP BorderHBitmap[],
				    BOOL	fActive,
				    BOOL	fDlgFrame)
{
  RECT	    rcWindow;
  HBITMAP   hOldBitmap;
  HBRUSH    hbrSave = NULL;
  HBRUSH    hbrBorder = NULL;
  int	    iNotch;
  BOOL	    fRetValue = FALSE;

  if(!(hOldBitmap = SelectObject(hdc, hHorzBitmap)))
      return(FALSE);

  /* Let us draw the outer frame */
  rcWindow.left = rcWindow.top = 0;
  rcWindow.right = BorderHBitmap[1].x + BorderHBitmap[1].dx;
  rcWindow.bottom = BorderHBitmap[2].y + BorderHBitmap[2].dy;
  hbrBorder = (fDlgFrame ? (fActive ? sysClrObjects.hbrActiveCaption : 
				      sysClrObjects.hbrInactiveCaption):
  			   (fActive ? sysClrObjects.hbrActiveBorder :
  		         	      sysClrObjects.hbrInactiveBorder));

  /* By default the brush origin is set to (0, 0) */
  if(!(hbrSave = SelectObject(hdc, hbrBorder)))
      goto End_Horz;

  PatBlt(hdc, 0, 0, rcWindow.right, rcWindow.bottom, PATCOPY);

  DrawFrame(hdc, (LPRECT)&rcWindow, 1, DF_WINDOWFRAME);

  if(fDlgFrame)
    {
      /* If it is just dialog frame, our job is done; So, return */
      fRetValue = TRUE;   /* Return Success */
      goto End_Horz;
    }

  /* Else, it is a thick frame, we must draw the notches also; So, proceed */

  /* Let us draw the frame that forms the part of the notches */
  iNotch = cxSize + cxSzBorder + cxBorder;

  rcWindow.left = iNotch;
  rcWindow.right -= iNotch;
  DrawFrame(hdc, (LPRECT)&rcWindow, 1, DF_WINDOWFRAME);

  rcWindow.left = cxSzBorder;
  rcWindow.right = rgptMinMax[1].x - cxSzBorder;
  rcWindow.top = BorderHBitmap[2].y - cyBorder;
  rcWindow.bottom = rcWindow.top + cyBorder*2;
  /* Draw two lines here */
  DrawFrame(hdc, (LPRECT)&rcWindow, 1, DF_WINDOWFRAME);

  fRetValue = TRUE;	/* Report success */

End_Horz:
  if(hbrSave)
      SelectObject(hdc, hbrSave);
  SelectObject(hdc, hOldBitmap);
  return(fRetValue);
}
				

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateBorderVertBitmaps()						    */
/*	This function creates a huge bitmap that contains the vertical      */
/*	parts of Window Frame and dialog frames. The height of this bitmap  */
/*	must be big enough for the talest window possible; That is why the  */
/*	the screen height (rgptMinMax[1].y) is used; The reason for chosing */
/*	the height to be a multiple of 8 is to avoid the brush alignment    */
/*      problem when these bitmaps are drawn with the horizontal parts from */
/*	the Horizontal bitmaps.						    */
/*									    */
/*--------------------------------------------------------------------------*/
HBITMAP FAR CreateBorderVertBitmaps(BOOL  fDlgFrame)
{
  HBITMAP hbm;

  hbm = CreateCompatibleBitmap(hdcBits,
  	   (fDlgFrame ? (1+CLDLGFRAME) * cxBorder * 2 : 
	   		cxSzBorderPlus1 * 2),
	   ((rgptMinMax[1].y+7)/8)*8); /* Make the height a multiple of 8 */

  if (hbm)
      SetObjectOwner(hbm, hInstanceWin);

  return(hbm);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetVertBitmapsInfo()						    */
/*									    */
/*    This function computes the dimensions of various parts of window and  */
/*  Dlg frames that form a part of the Vertical bitmap and fills up the     */
/*  BorderVBitmap[] with the details.					    */
/*	This array is useful in identifying the location and dimensions of  */
/*  various areas (parts) of the vertical bitmap.			    */
/*	The index of the array that stands for a given area is explained:   */
/*  Index  Area        Description   					    */
/*  -----  ----        -----------					    */
/*    0      0	 Top left Vertical part of Window Frame upto the notch.	    */
/*    1      1   Top right Vertical part of Window Frame upto the notch.    */
/*    2      2   Left vertical part of Window frame minus Area 0.           */
/*    3      4   Right vertical part of Window frame minus Area 1.          */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR PASCAL GetVertBitmapsInfo(FRAMEBITMAP BorderVBitmap[], BOOL fDlgFrame, HBITMAP hVertBitmap)
{
  BITMAP    BitmapInfo;

  GetObject(hVertBitmap, sizeof(BITMAP), (LPSTR)&BitmapInfo);

  BorderVBitmap[0].y = BorderVBitmap[1].y = 
  BorderVBitmap[0].x = BorderVBitmap[2].x = 0;

  BorderVBitmap[0].dx = BorderVBitmap[1].dx = 
  BorderVBitmap[2].dx = BorderVBitmap[3].dx = 
  BorderVBitmap[1].x = BorderVBitmap[3].x = (fDlgFrame ? 
  					       	(1+CLDLGFRAME)*cxBorder : 
					       	cxSzBorderPlus1);

  BorderVBitmap[0].dy = BorderVBitmap[1].dy = 
  BorderVBitmap[2].y = BorderVBitmap[3].y = cySize+cyBorder;

  BorderVBitmap[2].dy = BorderVBitmap[3].dy = BitmapInfo.bmHeight - (cySize+cyBorder);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawIntoVertBitmaps()						    */
/*    Draw the different vertical parts of Window frame and Dlg frame into  */
/*    the given bitmap; Use the BorderVBitmap[] array to find out the       */
/*    location and dimensions of various areas of the bitmap. 	            */
/*    Use BorderHBitmap[] to solve brush alignment problems incase of       */
/*    dithered brushes.							    */
/*       The brush origin is kept at the top left corner of the windowframe */
/*									    */
/*--------------------------------------------------------------------------*/
BOOL FAR PASCAL DrawIntoVertBitmaps(HDC hdc,
				    HBITMAP     hVertBitmap,
				    FRAMEBITMAP BorderHBitmap[],
				    FRAMEBITMAP BorderVBitmap[],
				    BOOL	fActive,
				    BOOL	fDlgFrame)
{
  RECT	     rcWindow;
  HBITMAP    hOldBitmap;
  HBRUSH     hbrSave;
  HBRUSH     hbrFrame;
  WORD	     cyBitmap;
  BOOL	     fFrameDithered;
  BOOL	     fRetValue = FALSE;

  cyBitmap = BorderVBitmap[2].y + BorderVBitmap[2].dy;

  if(!(hOldBitmap = SelectObject(hdc, hVertBitmap)))
      return(FALSE);	/* Return Error */

  rcWindow.left = rcWindow.top = 0;
  rcWindow.right = BorderVBitmap[0].dx;
  rcWindow.bottom = cyBitmap;

  /* Paint the active or inactive color */
  hbrFrame = (fDlgFrame ? 
  			(fActive ? sysClrObjects.hbrActiveCaption :
  			           sysClrObjects.hbrInactiveCaption):
			(fActive ? sysClrObjects.hbrActiveBorder : 
  		       		   sysClrObjects.hbrInactiveBorder));

  /* This brush could be a Stock object also; We should not call UnrealizeObject
   * or SetBrushOrg on stock objects; More over there is no need to align the
   * brush for pure colored solid brushes; So, we find out whether the
   * brush is dithered or not;
   */
  if(fFrameDithered = !IsPureColoredSolidBrush(hdc, hbrFrame))
    {
      UnrealizeObject(hbrFrame);
      SetBrushOrg(hdc, 0, -BorderHBitmap[0].dy);
    }
  if(!(hbrSave = SelectObject(hdc, hbrFrame)))
      goto Err_Vert;	/* Return Error */
  PatBlt(hdc, rcWindow.left, rcWindow.top, rcWindow.right, rcWindow.bottom, PATCOPY);

  rcWindow.left = rcWindow.right;
  rcWindow.right = rcWindow.left + BorderVBitmap[1].dx;
  if(fFrameDithered)   /* We need to align brushes only for dithered brushes */
    {
      SelectObject(hdc, hbrSave);	/* Select the old brush back into DC */
      UnrealizeObject(hbrFrame);
      SetBrushOrg(hdc, -(BorderHBitmap[0].dx + BorderHBitmap[1].dx
  		     - BorderVBitmap[0].dx - BorderVBitmap[0].dx), -BorderHBitmap[0].dy);
      if(!SelectObject(hdc, hbrFrame))	/* Now only the origin is set properly */
          goto Err_Vert;
    }
  PatBlt(hdc, rcWindow.left, rcWindow.top, rcWindow.right, rcWindow.bottom, PATCOPY);

  /* Draw the border lines */
  if(!SelectObject(hdc, sysClrObjects.hbrWindowFrame))
      goto Err_Vert;
  
  /* Draw the vertical lines first */
  PatBlt(hdc, 0, 0, cxBorder, cyBitmap, PATCOPY);
  PatBlt(hdc, BorderVBitmap[1].x + BorderVBitmap[1].dx - cxBorder, 0, cxBorder, cyBitmap, PATCOPY);

  if(!fDlgFrame)
    {
      /* If it is for thick frame, we need to draw the following lines */
      PatBlt(hdc, BorderVBitmap[1].x - cxBorder, 0, cxBorder * 2, cyBitmap, PATCOPY);

      /* Draw the horizontal lines (Notches)*/
      PatBlt(hdc, 0, cySize, cxSzBorderPlus1 * 2, cyBorder, PATCOPY);
      PatBlt(hdc, 0, cyBitmap - cySize, cxSzBorderPlus1 * 2, cyBorder, PATCOPY);
    }

  fRetValue = TRUE;	/* Return Success */

Err_Vert:
  if(hbrSave)
      SelectObject(hdc, hbrSave);
  SelectObject(hdc, hOldBitmap);
  return(fRetValue);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateFastFrameBitmap() -						    */
/*    This is a generic function that can create any of the fast frame      */
/*    bitmap (Horizontal/vertical parts of Thickframe/Dlg Frame or caption  */
/*--------------------------------------------------------------------------*/
HBITMAP NEAR PASCAL CreateFastFrameBitmap( int	iFrameIndex) 
{
  BOOL	   fDlgFrame = TRUE;

  switch(iFrameIndex)   /* Which part of the frame we want to create */
    {
      case FB_HORZ:
      	  fDlgFrame = FALSE;
	  /* Interntional fall thro */
      case FB_DLG_HORZ:
  	  return(CreateBorderHorzBitmaps(fDlgFrame));
	  break;
          
      case FB_VERT:
      	  fDlgFrame = FALSE;
	  /* Interntional fall thro */
      case FB_DLG_VERT:
     	  return(CreateBorderVertBitmaps(fDlgFrame));
	  break;

      case FB_CAPTION:
      	  return(CreateCaptionBitmaps());
	  break;
      default:
      	  return(NULL);
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateBorderBitmaps() -						    */
/*   Only FB_HORZ, FB_DLG_HORZ and FB_CAPTION are valid inputs into this    */
/*   function;								    */
/*   If the input is FB_HORZ or FB_DLG_HORZ, it will create both horz and   */
/*   vertical bitmaps; If FB_CAPTION, it will create the caption bitmap;    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL CreateBorderBitmaps(int iFrameIndex)
{
  BOOL  fSameColor;
  BOOL  fCaption;

  fCaption = (iFrameIndex == FB_CAPTION);

  /* Should we use the Dlg frame color or thick frame color ?*/
  if(fCaption || (iFrameIndex == FB_DLG_HORZ))
    {
      /* Check if the Active and Inactive Dlg frame colors are the same */
      fSameColor = (((LONG *)&sysColors)[COLOR_ACTIVECAPTION] == ((LONG *)&sysColors)[COLOR_INACTIVECAPTION]);
    }
  else
      /* Check if Active and Inactive frames have the same color */
      fSameColor = (((LONG *)&sysColors)[COLOR_ACTIVEBORDER] == ((LONG *)&sysColors)[COLOR_INACTIVEBORDER]);

  /* Create the Thick Frame bitmaps for active color */
  if(!(Frame.hFrameBitmap[iFrameIndex][FB_ACTIVE] = CreateFastFrameBitmap(iFrameIndex)))
      return(FALSE);
  if(!fCaption)  /* If not caption, then create vertical part of bitmap also */
      if(!(Frame.hFrameBitmap[iFrameIndex+1][FB_ACTIVE] = CreateFastFrameBitmap(iFrameIndex+1)))	/* Active */
          return(FALSE);

  if(fSameColor)
    {
      Frame.hFrameBitmap[iFrameIndex][FB_INACTIVE] = Frame.hFrameBitmap[iFrameIndex][FB_ACTIVE];
      Frame.hFrameBitmap[iFrameIndex+1][FB_INACTIVE] = Frame.hFrameBitmap[iFrameIndex+1][FB_ACTIVE];
    }
  else
    {
      /* Create Bitmaps for Inactive color also */
      if(!(Frame.hFrameBitmap[iFrameIndex][FB_INACTIVE] = CreateFastFrameBitmap(iFrameIndex)))
	  return(FALSE);
      if(!fCaption)
          if(!(Frame.hFrameBitmap[iFrameIndex+1][FB_INACTIVE] = CreateFastFrameBitmap(iFrameIndex+1)))	/* Active */
	      return(FALSE);
    }
  return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawIntoFastFrameBitmap() -						    */
/*									    */
/*--------------------------------------------------------------------------*/
BOOL NEAR PASCAL DrawIntoFastFrameBitmap(int	  	iFrameIndex,
					 HDC	 	hDC,
					 HBITMAP  	hBitmap,
					 PFRAMEBITMAP 	pHBitmapDetails,
					 PFRAMEBITMAP 	pVBitmapDetails,
					 BOOL		fActive) 
{
  BOOL	   fDlgFrame = TRUE;

  switch(iFrameIndex)   /* Which part of the frame we want to create */
    {
      case FB_HORZ:
      	  fDlgFrame = FALSE;
	  /* Intentional fall thro */
      case FB_DLG_HORZ:
  	  return(DrawIntoHorzBitmaps(hDC, hBitmap, pHBitmapDetails, fActive, fDlgFrame));
	  break;
          
      case FB_VERT:
      	  fDlgFrame = FALSE;
	  /* Interntional fall thro */
      case FB_DLG_VERT:
  	  return(DrawIntoVertBitmaps(hDC, hBitmap, pHBitmapDetails, pVBitmapDetails, fActive, fDlgFrame));
	  break;

      case FB_CAPTION:
  	  return(DrawIntoCaptionBitmaps(hDC, hBitmap, pHBitmapDetails, fActive));
	  break;
      default:
      	  return(FALSE);
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawIntoBorderBitmaps() -						    */
/*       This is the common routine that will draw all the three types of   */
/*   frame bitmaps (Thickframe, Dlg Frame, Caption);			    */
/*   Only FB_HORZ, FB_DLG_HORZ and FB_CAPTION are valid inputs into this    */
/*   function;								    */
/*   If the input is FB_HORZ or FB_DLG_HORZ, it will draw into both horz and*/
/*   vertical bitmaps; If FB_CAPTION, it will draw into the caption bitmap; */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL DrawIntoBorderBitmaps( int 		iFrameIndex,
					HDC		hCompDC,
					PFRAMEBITMAP	pHBitmapDetails,
					PFRAMEBITMAP	pVBitmapDetails)
{
  BOOL	fCaption;

  fCaption = (iFrameIndex == FB_CAPTION);

  if(fCaption)
      GetCaptionBitmapsInfo(pHBitmapDetails, Frame.hFrameBitmap[FB_CAPTION][FB_ACTIVE]);
  else
    {
      /* Create data for these bitmaps */
      GetHorzBitmapsInfo(pHBitmapDetails, (iFrameIndex == FB_DLG_HORZ), Frame.hFrameBitmap[iFrameIndex][FB_ACTIVE]);
      /* Create data for these bitmaps */
      GetVertBitmapsInfo(pVBitmapDetails, (iFrameIndex == FB_DLG_HORZ), Frame.hFrameBitmap[iFrameIndex+1][FB_ACTIVE]);
    }

  /* Draw into the bitmaps for active colors */
  if(!DrawIntoFastFrameBitmap(iFrameIndex, hCompDC, Frame.hFrameBitmap[iFrameIndex][FB_ACTIVE], 
  			       pHBitmapDetails, NULL, TRUE)) /* Active */
      return(FALSE);
  if(!fCaption)  /* If it is not a caption, draw the vertical parts of frame also */
      if(!DrawIntoFastFrameBitmap(iFrameIndex+1, hCompDC, Frame.hFrameBitmap[iFrameIndex+1][FB_ACTIVE], 
  			       pHBitmapDetails, pVBitmapDetails, TRUE)) /* Active */
          return(FALSE);	/* Report failure */

  /* check if Active and Inactive colors are different */
  if(Frame.hFrameBitmap[iFrameIndex][FB_ACTIVE] != 
     Frame.hFrameBitmap[iFrameIndex][FB_INACTIVE])
    {
      /* If so, draw the inactive colored bitmaps also */
      if(!DrawIntoFastFrameBitmap(iFrameIndex, hCompDC, Frame.hFrameBitmap[iFrameIndex][FB_INACTIVE], 
  			       pHBitmapDetails, NULL, FALSE)) /* Inactive */
	  return(FALSE);
      if(!fCaption) /* If it is not a caption, draw the vertical part of frame also */
     	  if(!DrawIntoFastFrameBitmap(iFrameIndex+1, hCompDC, Frame.hFrameBitmap[iFrameIndex+1][FB_INACTIVE], 
  			       pHBitmapDetails, pVBitmapDetails, FALSE)) /* Inactive */
              return(FALSE);	/* Report failure */
    }
  /* Else, the same active colored bitmap is used for inactive color also */
  return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  RecreateFrameBitmaps() -						    */
/*     This is called at boot time and also whenever the border width       */
/*     changes sothat the border bitmaps are to be recreated.    	    */
/*									    */
/*--------------------------------------------------------------------------*/
BOOL FAR PASCAL RecreateFrameBitmaps(void)
{
  HDC   hCompDC;

  /* We will not create fast frame bitmaps if:
   *     1. User does not want fast frame stuff (by setting WIN.INI setting) OR
   *     2. we have less than 1000KB memory;
   */
  if(Frame.clBorderWidth == -1)    	/* User doesn't want it  */
        return(FALSE);

  /* If we are low in memory, we will release the exisiting bitmaps if any */
  if(GetFreeSpace(0) < (1000 * 1024L))    /* Already low in memory */
        goto MemFailure;   /* No we can't create the bitmaps;*/

  /* check if the new border width is bigger than the old  or 
   * it is smaller by more than 4 (if so , we must shrink them).
   * NOTE: The value 4 is chosen only arbitrarily; If we really want to find out
   * whether we will really save any memory by releasing and recreating the
   * frame bitmaps, we must find out we must calculate the width in terms of
   * bytes and find out whether we cross the word boundary.
   */
  if((clBorder > Frame.clBorderWidth) || ((Frame.clBorderWidth - clBorder) > 4))
    {
      /* We have to necessarily create the bitmaps; So, delete the old
       * bitmaps first
       */
      DeleteFrameBitmaps(FB_HORZ, FB_VERT);  /* Del only Frame bitmaps */

      /* Create the Thick Frame bitmaps for active color */
      if(!CreateBorderBitmaps(FB_HORZ))
          goto MemFailure;

      Frame.clBorderWidth = clBorder; 
    }

  if (!(hCompDC = CreateCompatibleDC(hdcBits)))
      goto DelDC_MemFailure;
  
  /* Draw into the Horz and Vertical parts of Thickframe border bitmaps */
  if(!DrawIntoBorderBitmaps(FB_HORZ, hCompDC, &Frame.ActBorderH[0], &Frame.ActBorderV[0]))
      goto DelDC_MemFailure;

  /* Check if Dlg Frame bitmaps are already present */
  if(!(Frame.hFrameBitmap[FB_DLG_HORZ][FB_ACTIVE]))
    {
      /* Create the Dlg Frame bitmaps for active color */
      if(!CreateBorderBitmaps(FB_DLG_HORZ))
          goto DelDC_MemFailure;
    }

  /* Draw into the Horz and Vert parts of Dialog Border bitmaps */
  if(!DrawIntoBorderBitmaps(FB_DLG_HORZ, hCompDC, &Frame.DlgFrameH[0], &Frame.DlgFrameV[0]))
      goto DelDC_MemFailure;

  /* Check if Caption bitmaps are already present */
  if(!(Frame.hFrameBitmap[FB_CAPTION][FB_ACTIVE]))
    {
      /* Create the Caption bar bitmaps */
      if(!CreateBorderBitmaps(FB_CAPTION))
	  goto DelDC_MemFailure;
    }
  /* Draw into the Caption bitmaps */
  if(!DrawIntoBorderBitmaps(FB_CAPTION, hCompDC, &Frame.CaptionInfo[0], NULL))
      goto DelDC_MemFailure;

  DeleteDC(hCompDC);
  return(TRUE);

DelDC_MemFailure:  /* Delete DC and then report error */
  DeleteDC(hCompDC);

MemFailure:
  /* Delete all the bitmaps including Caption bitmaps! */
  DeleteFrameBitmaps(FB_HORZ, FB_CAPTION);
  Frame.clBorderWidth=0;
  return(FALSE);
}

/*--------------------------------------------------------------------------*/
/*  UpdateIndividualFrameBitmaps() -						    */
/*     Based on the changes in the active and inactive colors, we may have  */
/*  to create a bitmap or delete a bitmap; This takes care of this.	    */
/*--------------------------------------------------------------------------*/
BOOL  NEAR  PASCAL  UpdateIndividualFrameBitmaps(WORD	  	wColorFlags,
						 int		iFrameIndex,
						 HBITMAP  	(*phBitmapH)[2],
						 HBITMAP	(*phBitmapV)[2],
						 int		iActiveColor,
						 int		iInactiveColor)
{
  /* Suppose, the active and inactive frame colors were the same before the
   * colors are changed by the user, then there would be one bitmap for both
   * active and inactive colors; If the colors are different now, then we must
   * create one more bitmap to draw with the new color;
   *     If the colors were different before the changes were done, and they
   * are the same after the changes, then we must delete one unwanted bitmap;
   */
  BOOL	fSameColor;
  BOOL  fSameBitmap;
  int	iDelIndex;
  int   iAssignIndex;
  BOOL	fCaption;
  HBITMAP hNewBitmap;

  if(!wColorFlags) 	/* No colors have changed */
      return(TRUE);

  /* Are we working on the caption bitmap */
  fCaption = (iFrameIndex == FB_CAPTION);

  /* Check if the new active and inactive colors are the same */
  fSameColor = (((LONG *)&sysColors)[iActiveColor] == ((LONG *)&sysColors)[iInactiveColor]);

  /* Check if we already have just one bitmap for both active and inactive colors */
  fSameBitmap = ((*phBitmapH)[FB_ACTIVE] == (*phBitmapH)[FB_INACTIVE]);

  if(fSameColor)	/* Are the active and inactive colors are going to be the same? */
    {
      if(!fSameBitmap)  /* Do we already have two different bitmaps ? */
        {
	  /* We have two different bitmaps; We need to delete one of them */
	  /* We will delete the one that has been changed */
	  if(wColorFlags & FC_INACTIVEBIT)
	    {
	      iDelIndex = FB_INACTIVE;
	      iAssignIndex = FB_ACTIVE;
	    }
	  else
	    {
	      iDelIndex = FB_ACTIVE;
	      iAssignIndex = FB_INACTIVE;
	    }
	  DeleteObject((*phBitmapH)[iDelIndex]);
	  (*phBitmapH)[iDelIndex] = (*phBitmapH)[iAssignIndex];
	  if(!fCaption)
	    {
	      DeleteObject((*phBitmapV)[iDelIndex]);
	      (*phBitmapV)[iDelIndex] = (*phBitmapV)[iAssignIndex];
	    }
	}
       /* Else, we don't have to change the number of bitmaps */
    }
  else
    { /* We have two different colors for active and inactive colors */
      if(fSameBitmap)
        {
	  /* Sofar we have only one bitmap; So, Create a new one */
	  if(!(hNewBitmap = CreateFastFrameBitmap(iFrameIndex)))
	      return(FALSE);
	  (*phBitmapH)[(wColorFlags & FC_INACTIVEBIT) ? FB_INACTIVE : FB_ACTIVE] = hNewBitmap;
	  if(!fCaption)
	    {
	      if(!(hNewBitmap = CreateFastFrameBitmap(iFrameIndex+1)))
	          return(FALSE);
	      (*phBitmapV)[(wColorFlags & FC_INACTIVEBIT) ? FB_INACTIVE : FB_ACTIVE] = hNewBitmap;
	    }
	}
      /* Else, we don't have to make any changes in the number of bitmaps */
     }
  return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*  UpdateFrameBitmaps() -						    */
/*     Based on the changes in the active and inactive colors, we may have  */
/*  to create some bitmaps or delete some bitmaps; This takes care of this.	    */
/*--------------------------------------------------------------------------*/

BOOL  FAR  PASCAL  UpdateFrameBitmaps(WORD	wColorFlags)
{
  return(UpdateIndividualFrameBitmaps((wColorFlags & FC_STATUSBITS),  /* Thick frame bitmaps */
  				FB_HORZ,
				(HBITMAP (*)[2]) &Frame.hFrameBitmap[FB_HORZ][0],
				(HBITMAP (*)[2]) &Frame.hFrameBitmap[FB_VERT][0],
				COLOR_ACTIVEBORDER,
				COLOR_INACTIVEBORDER) &&
         UpdateIndividualFrameBitmaps(((wColorFlags >> 2) & FC_STATUSBITS), /* Dlg Frame bitmaps */
  				FB_DLG_HORZ,
				(HBITMAP (*)[2]) &Frame.hFrameBitmap[FB_DLG_HORZ][0],
				(HBITMAP (*)[2]) &Frame.hFrameBitmap[FB_DLG_VERT][0],
				COLOR_ACTIVECAPTION,
				COLOR_INACTIVECAPTION) &&
         UpdateIndividualFrameBitmaps(((wColorFlags >> 2) & FC_STATUSBITS), /* Caption bitmaps */
  				FB_CAPTION,
				(HBITMAP (*)[2]) &Frame.hFrameBitmap[FB_CAPTION][0],
				(HBITMAP (*)[2]) NULL,
				COLOR_ACTIVECAPTION,
				COLOR_INACTIVECAPTION));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ReColorFrameBitmaps() -						    */
/*     Based on the changes in the active and inactive colors, we may have  */
/*  to Redraw some pf the bitmaps ; This takes care of this.	    	    */
/*--------------------------------------------------------------------------*/
BOOL  FAR  PASCAL  RecolorFrameBitmaps(WORD	wColorFlags)
{
  BOOL   fResult = FALSE;
  HDC	 hDC;

  if (!(hDC = CreateCompatibleDC(hdcBits)))
      goto Recolor_End;

  if((wColorFlags & FC_STATUSBITS) || (wColorFlags & FC_WINDOWFRAME))
      if(!DrawIntoBorderBitmaps(FB_HORZ, hDC, 
      				&Frame.ActBorderH[0],
				&Frame.ActBorderV[0]))
	  goto Recolor_End;

  if(((wColorFlags >> 2) & FC_STATUSBITS) || (wColorFlags & FC_WINDOWFRAME))
    {
      if(!DrawIntoBorderBitmaps(FB_DLG_HORZ, hDC, 
      				&Frame.DlgFrameH[0],
				&Frame.DlgFrameV[0]) ||
         !DrawIntoBorderBitmaps(FB_CAPTION, hDC, 
      				&Frame.CaptionInfo[0],
				NULL))
	  goto Recolor_End;
    }
  fResult = TRUE;

Recolor_End:
  DeleteDC(hDC);
  return(fResult);
}
#endif  /* FASTFRAME */


