//----------------------------------------------------------------------------//
// Filename:	Physical.c						      //
//									      //
// Segment:	Graph							      //
//									      //
//  Contains routines to move the print head and keep track of CAP	      //
//  Contains routines to send command WriteChannel()			      //
//			 or send data: WriteSpoolBuf()			      //
//  Contains Fake(), SelectColor()					      //
//									      //
//  3/1/90	Created Lin Shaw [LinS] 				      //
//  6/27/90	Moved SelectColor from dump.c				      //
//----------------------------------------------------------------------------//

#include "generic.h"


//----------------------------------------------------------------------------//
// function:	XMoveTo
//
// Action:	The driver keeps track of where the CAP is in lpdv->ctl.ptCursor.x
//		This function is called to move CAP to the new 'x' position.
//
//  fFlag:	XM_FINE - use graphics to make fine movements
//			  Default, only use x movement commands, to move as
//			  close as possible.
//		XM_UPDATE - do not send any commands, update internal
//			    lpdv->ctl.ptCursor.x by 'x' amount.  This is used
//			    when sending graphics data or text causes CAP to
//			    be moved, then XMoveTo must be called so lpdv
//			    can keep track of where the cursor is.
//			    Default, move CAP to 'x' position.
//		XM_RELATIVE - x parameter is relative to current x.
//			      Default is absolute. x parameter is the locate to
//			      update.
//		XM_GRAPHICS - x parameter is in graphics resolution units.
//			    Default is in master units.
//		XM_PHYSICAL - x is relative to the physical 0 position
//
// Return: The difference between current position and the asking x position
//
// History: Created LinS
//	    8/22/90 Updated comment block
//	    3/26/91 LinS Added CM_XM_RESET_FONT - font is reset after x movement
//----------------------------------------------------------------------------//

short FAR PASCAL XMoveto(lpdv, x, fFlag)
LPDV lpdv;
short x;	    // expressed in master units unless XM_GRAPHICS is set.
short fFlag;
{
    register WORD fnXMoveto;
    short   diff, relx;

    if (fFlag & XM_GRAPHICS)
	// convert to master units
	x = (x << lpdv->Resolution.ptScaleFac.x) * lpdv->Resolution.ptTextScale.x;

    // add X print origin to get target cursor position, if necessary.
    if (!(fFlag & (XM_RELATIVE | XM_PHYSICAL)))
	x += lpdv->pfPaper.ptPrintOrig.x;

    if (fFlag & XM_UPDATE)
	{
	if (fFlag & XM_RELATIVE)
	    lpdv->ctl.ptCursor.x += x;
	else
	    //lpdv->ctl.ptCursor.x = lpdv->pfPaper.ptPrintOrig.x + x;
	    lpdv->ctl.ptCursor.x = x;

	return 0;
	}

    if (lpdv->ctl.ptCursor.x == x)
	return 0;

#if 0
    fnXMoveto = lpdv->fXMove;

    // reset cursor by sending CR before each x movement commands
    if (x == 0 || fnXMoveto & CM_XM_CR)
	{
	WriteChannel(lpdv, CMD_CM_CR);

	// need to move by the entire x amount
	lpdv->ctl.ptCursor.x = 0;

	if (x == 0)
	    return 0;
	}
#else
    // If a CR has to be sent before each X-move escape, the mini-driver
    // writer should embed CR inside the X-move command!
    if (x == 0  &&  !(lpdv->Resolution.fCursor & RES_CUR_CR_GRX_ORG))
	{
	WriteChannel(lpdv, CMD_CM_CR);
	lpdv->ctl.ptCursor.x = 0;
	return 0;
	}
#endif

    relx = x - lpdv->ctl.ptCursor.x ;

    if (lpdv->fMode & PF_NO_X_MOVE_CMD)
	{
	// We assume that when XMoveTo is called, the current font is always
	// the default font IF the printer has no X movement command.

	short	sDefaultWidth = lpdv->ptDefaultFont.x;

	// convert into master units
	sDefaultWidth *= lpdv->Resolution.ptTextScale.x;

	if (relx < 0)
	    {
	    WriteChannel(lpdv, CMD_CM_CR);
	    relx = x;
	    }
	while (relx >= sDefaultWidth)
	    {
	    WriteSpoolBuf(lpdv, (LPSTR)" ", 1);
	    relx -= sDefaultWidth;
	    }
	// the remaining partial space is done via FineXMoveTo.
	diff = relx;
	fFlag |= XM_FINE;
	goto do_fine;
	}

    if (lpdv->ctl.exitBeforeXmov  &&  lpdv->ctl.graphicsMode)
    {
        WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);
        lpdv->ctl.graphicsMode = FALSE;
    }

    // use absolute movements whenever it is available
    if ((diff = WriteChannel(lpdv, CMD_CM_XM_ABS, x)) == NOOCD)
	{
	diff = RelXMoveto(lpdv, relx);
	if (diff == NOOCD)
	    {
	    WriteChannel(lpdv, CMD_CM_CR);
	    WriteChannel(lpdv, CMD_CM_XM_REL, x);
	    diff = x % lpdv->sMinXRight;
	    }
	}

do_fine:

    // request to make fine movements
    if ((fFlag & XM_FINE) && diff)
	diff = FineXMoveto(lpdv, diff);

    // cause the old font to be reselected
    if ((lpdv->fXMove & CM_XM_RESET_FONT) && lpdv->ctl.sFont > 0)
	SelectTOSFont(lpdv, lpdv->ctl.sFont, 1);

    lpdv->ctl.ptCursor.x = x - diff;

    if (fFlag & XM_GRAPHICS)
	return (diff / lpdv->Resolution.ptTextScale.x) >> lpdv->Resolution.ptScaleFac.x;
    else
	return diff;
}


//----------------------------------*JustifyX*------------------------------//
// Action:  This function is called when relative movement command is
//	    prefered over absolute movement command.
//	    'x' is already in MasterUnits.
//	    NOTE: XM_PHYSICAL flag is not applicable here.
//
// Return:  the difference between current position and the asking x
//	    position
//
// History: Created LinS
//	    8/22/90 Updated comment block
//----------------------------------------------------------------------------//

short FAR PASCAL JustifyX(lpdv, x)
LPDV	lpdv;
short	x;	    // in master units. Always relative to logical 0 position
{
    short diff;
    short   relx;
    //char    ch = 0x20;

    // add X print origin to get the true X cursor position
    x += lpdv->pfPaper.ptPrintOrig.x;

    if (!(relx = x - lpdv->ctl.ptCursor.x))
	return 0;

    if (lpdv->fMode & PF_NO_X_MOVE_CMD)
	{
	// JustifyX is only called when doing text justification, in which
	// case the font has been selected. This font may have different
	// width for the space than the default font width. So, we will
	// directly enter the graphics mode to do the move.
	//
	if (relx > 0)
	    diff = FineXMoveto(lpdv, relx);
	else
	    {
	    WriteChannel(lpdv, CMD_CM_CR);
	    diff = FineXMoveto(lpdv, x);
	    }
	lpdv->ctl.ptCursor.x = x - diff;
	return diff;
	}

    // relx, x are already in MASTER units
    diff = RelXMoveto(lpdv, relx);

    if (diff == NOOCD)
	diff = WriteChannel(lpdv, CMD_CM_XM_ABS, x);

    if (diff == NOOCD)
	{
	WriteChannel(lpdv, CMD_CM_CR);
	WriteChannel(lpdv, CMD_CM_XM_REL, x);
	lpdv->ctl.ptCursor.x = x - (x % lpdv->sMinXRight);
	}
    else
	lpdv->ctl.ptCursor.x = x - diff;

    // cause the old font to be reselected
    if ((lpdv->fXMove & CM_XM_RESET_FONT) && lpdv->ctl.sFont > 0)
	SelectTOSFont(lpdv, lpdv->ctl.sFont, 1);

    return 0;
}

//----------------------------------*JustifyX*------------------------------//
// Action:  This function is called from either JustifyX or XMoveto to
//	    make a relative movement command.
//
//  Return: NOOCD if relative movement command is not available
//	    0 otherwise.
//
// History: Created LinS
//	    8/22/90 Updated comment block
//----------------------------------------------------------------------------//

short NEAR PASCAL RelXMoveto(lpdv, relx)
LPDV	lpdv;
short	relx;
{
    short diff = NOOCD;

    if (relx > 0)
	{
	if (lpdv->sMinXRight != NOOCD)
	    {
	    if (relx / lpdv->sMinXRight)
		WriteChannel(lpdv, CMD_CM_XM_REL, relx);
	    diff = relx % lpdv->sMinXRight;
	    }
	}
    else
	{
	if (lpdv->sMinXLeft != NOOCD)
	    {
	    relx = - relx;
	    if (lpdv->sMinXRight == 1)
		diff = 0;
	    else
		{
		// want to move too much to the left, instead of not enough
		diff = lpdv->sMinXRight - relx % lpdv->sMinXRight;
		relx = relx + lpdv->sMinXRight - 1;
		}
	    WriteChannel(lpdv, CMD_CM_XM_RELLEFT, relx);
	    }
	}
    return diff;
}

//----------------------------------*FineXMoveTo*------------------------------//
// Action:	This function is called to make microspace justification.
//		It is only called when the normal x movement commands cannot
//		move the cursor to the asking position.  For example,
//		resolution is 180 DPI, x move command is 1/120".  To move
//		by 4 pixels in 180 DPI, CM_XM_RIGHT is sent with parameter = 2
//		(1/120") then one graphics pixel is sent (1/180).
//		4/180 = 2/120 + 1/180.
//		'x' is always in MasterUnits.
//
// Return:	the difference between current position and the asking x
//		position
//
// History: Created LinS
//	    8/22/90 Updated comment block
//----------------------------------------------------------------------------//

short NEAR PASCAL FineXMoveto(lpdv, x)
LPDV lpdv;
short	x;
{
    BYTE    rgch[CCHMAXBUF];
    short   tmp;
    WORD    fFunc;
    short   rem;

    // do not use graphics to do microspace justification
    if (lpdv->Resolution.fCursor & (RES_CUR_Y_POS_AUTO | RES_CUR_X_POS_AT_0))
	return x;

    // use graphics to make fine x movements
    // if (lpdv->rgfn[FN_XMOVETO] & FNF_XM_USE_GRAPHICS)
    // don't know any other way.
    fFunc = lpdv->Resolution.fBlockOut;

    // back to device units
    rem = x % lpdv->Resolution.ptTextScale.x;
    x /= lpdv->Resolution.ptTextScale.x;

    if (x > 0)
	{
	short MaxBuf;

	// send fine movement command
	WriteChannel(lpdv, CMD_RES_SENDBLOCK, x);

	MaxBuf = CCHMAXBUF - (CCHMAXBUF % lpdv->ctl.sBytesPerPinPass);
	x *= lpdv->ctl.sBytesPerPinPass;

	// write out so many zeros
	for (; x > 0; x -= tmp)
	    {
	    tmp =  x > MaxBuf ? MaxBuf : x;
	    SetByteValue(rgch, 0x0, tmp);
	    (lpdv->fnCallback.fnOEMGrxFilter)(lpdv, (LPSTR)rgch, tmp);
	    }

	WriteChannel(lpdv, CMD_RES_ENDBLOCK);

	if ((lpdv->Resolution.fBlockOut & RES_BO_RESET_FONT) &&
	    lpdv->ctl.sFont > 0)
	    SelectTOSFont(lpdv, lpdv->ctl.sFont, 1);
	}

    return rem;
}


//----------------------------------*YMoveTo*---------------------------------//
// Action:  The driver keeps track of where the CAP is in lpdv->ctl.ptCursor.y
//	    This function is called to move CAP to the new 'y' position.
//	    y is always in current GRAPHICS resolution units
//	   (NOT master units nor text resolution units).
//
//  fFlag:  YM_UPDATE - the CAP has been moved due to other commands,
//			this routine is called to update lpdv->ctl.ptCursor.y
//			no command is sent
//			Default, make the actual move to 'y'.
//	    YM_RELATIVE - 'y' parameter is relative to current y position.
//			  Default is absolute.
//
//	    YM_GRAPHICS - 'y' parameter is in graphics resolution units.
//			    Default is in text resolution units.
//
//	    YM_PHYSICAL - 'y' is relative to the physical 0 position.
//
// Return:  Nothing.
//
// History: Created LinS
//	    8/22/90 Updated comment block
//----------------------------------------------------------------------------//

short FAR PASCAL YMoveto(lpdv, y, fFlag)
LPDV lpdv;
short y;	// in current text units unless YM_GRAPHICS is set.
short fFlag;
{
    WORD fnYMoveto;
    short   diff = -1;

    if ((fFlag & YM_GRAPHICS) && lpdv->Resolution.ptScaleFac.y)
	// convert to text units
	y = y << lpdv->Resolution.ptScaleFac.y;

    // translate to master units
    y *= lpdv->Resolution.ptTextScale.y;

    // add Y print origin to get target cursor position, if necessary.
    if (!(fFlag & (YM_RELATIVE | YM_PHYSICAL)))
	y += lpdv->pfPaper.ptPrintOrig.y;

    // only update y postion
    if (fFlag & YM_UPDATE)
	{
	// relative update
	if (fFlag & YM_RELATIVE)
	    lpdv->ctl.ptCursor.y += y;
	else
	    // absolute update
	    //lpdv->ctl.ptCursor.y = lpdv->pfPaper.ptPrintOrig.y + y;
	    lpdv->ctl.ptCursor.y = y;
	return 0;
	}

    // Need to check for y == 0, because it could be the initial value
    // of ptCursor.y but we don't know where the CAP is w/o sending
    // ABS position command (page printers only).

    fnYMoveto = lpdv->fYMove;

    if (y == lpdv->ctl.ptCursor.y && (y != 0 || !(fnYMoveto & CM_YM_FAV_ABS)))
	return 0;

    if(lpdv->ctl.exitBeforeYmov  &&  lpdv->ctl.graphicsMode)
    {
        WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);
        lpdv->ctl.graphicsMode = FALSE;
    }

    diff = y - lpdv->ctl.ptCursor.y;

    // small difference, use relative movement
    if (diff < 0 && diff > -10 || !(fnYMoveto & CM_YM_FAV_ABS) || y < 0)
	{
	// send CR if CM_YM_CR bit is set which means either X position has
	// been lost after a Y-move escape or it is required to send a CR
	// before each line-spacing command.
	if (fnYMoveto & CM_YM_CR)
	    XMoveto(lpdv, 0, XM_PHYSICAL);

    	// use line spacing
	if (fnYMoveto & CM_YM_LINESPACING && y > 0)
	    {
	    DEVICECMD dcmd;
	    register short yParam;

	    // deal in master units
	    dcmd.param = y - lpdv->ctl.ptCursor.y;

	    MasterToDevice(lpdv, CMD_CM_YM_LINESPACING, &dcmd);

	    while (dcmd.param)
		{
		yParam = dcmd.param > dcmd.max? dcmd.max: dcmd.param;
		if (yParam != lpdv->ctl.sLineSpacing)
		    {
		    WriteChannel(lpdv, CMD_CM_YM_LINESPACING, yParam);
		    // in device unit
		    lpdv->ctl.sLineSpacing = yParam;
		    }
		WriteChannel(lpdv, CMD_CM_LF);
		dcmd.param -= yParam;
		}
	    diff = dcmd.rem;
	    }
    	else
	    {
	    if (diff < 0)
		diff = WriteChannel(lpdv, CMD_CM_YM_RELUP, -diff);
	    else
		diff = WriteChannel(lpdv, CMD_CM_YM_REL, diff);
	    }
	// try Absolute command, if relative failed. Ignore if it did not
	// get close enough.
	if (diff == NOOCD)
	    diff = WriteChannel(lpdv, CMD_CM_YM_ABS, y);
	}
    else
	{
	// go straight to use absolute y move command.
	if (diff || y == 0)
	    diff = WriteChannel(lpdv, CMD_CM_YM_ABS, y);
	}

    if (diff != NOOCD)
	lpdv->ctl.ptCursor.y = y - diff;

    return diff;
}

#if 0
// This is never used, evalute whether it should be removed

short FAR PASCAL XYMoveto(lpdv, x, y)
LPDV lpdv;
short x;
short y;
{
    YMoveto(lpdv, y, FALSE);
    XMoveto(lpdv, x, XM_FINE);
}
#endif

//----------------------------------*WriteSpoolBuf*---------------------------//
// Action:  This is an intermediate routine for Unidrv to send characters to
//	    the printer via the spooler.  All characters must be sent through
//	    the WriteSpool() call.  WriteSpoolBuf is internal so that Unidrv
//	    can buffer up short command streams before calling WriteSpool.
//	    This routine also checks for error flags returned from WriteSpool.
//
// Return:  Nothing.
//
// History: Created LinS
//	    8/22/90 Updated comment block
//----------------------------------------------------------------------------//

short FAR PASCAL WriteSpoolBuf(lpdv, lpBuf, cch)
LPDV	lpdv;
LPSTR	lpBuf;	    // pointer to buffer containing data to be sent
WORD	cch;	    // number of bytes to send
{
    short   status;

    // check if hJob is still valid

    if (!lpdv->ctl.hJob)
	return -1;

    // spool buffer will overflow,
    if (lpdv->oSpool + cch > CCHSPOOL)
	{
	FlushSpoolBuf(lpdv);

	// flush the buffer and write directly to the spooler
	if (cch > CCHSPOOL)
	    {
	    status = WriteSpool(lpdv->ctl.hJob, lpBuf, cch);
	    if (status == cch)
		lpdv->oSpool = 0;
	    else
		// write failed ...
		{
		DeleteJob(lpdv->ctl.hJob, 0);
		lpdv->oSpool = lpdv->ctl.hJob = 0;
		lpdv->ctl.status = status;
		}
	    return cch;
	    }
	}
    // buffer up the output
 // else
	{
	Copy(lpdv->chSpool + lpdv->oSpool, lpBuf, cch);
	lpdv->oSpool += cch;
	}

    return cch;
}

//----------------------------------*WriteDialogBuf*---------------------------//
// Action:  Flush the current spool buffer in lpdv.  And load a message string
//	    from resource and write out the dialog via WriteDialog
//
// Return:  Nothing.
//
// History: Created LinS 2/07/91
//----------------------------------------------------------------------------//

short FAR PASCAL WriteDialogBuf(lpdv, ids)
LPDV	lpdv;
short	ids;	    // message id
{
    short   cbMsg;
    char    szTmpBuf[MAX_STRING_LENGTH];

    if (!lpdv->ctl.hJob)
	return -1;

    //already initialized in GlEnable().
    //if (!lpdv->hMdUnidrv)
    //	  lpdv->hMdUnidrv = GetModuleHandle(rgchModuleName);

    cbMsg = LoadString(lpdv->hUnidrv, ids, szTmpBuf, sizeof(szTmpBuf));

    FlushSpoolBuf(lpdv);

    WriteDialog(lpdv->ctl.hJob, szTmpBuf, cbMsg);

    return cbMsg;
}


//----------------------------------*FlushSpoolBuf*---------------------------//
// Action:  Called at the end of the page to write out whatever is in the spool
//	    buffer.
//
// Return:  Nothing.
//
// History: Created LinS
//	    8/22/90 Updated comment block
//----------------------------------------------------------------------------//

short FAR PASCAL FlushSpoolBuf(lpdv)
LPDV lpdv;
{
    short status;

    // check if hJob is still valid

    if (!lpdv->ctl.hJob)
	return -1;

    if (lpdv->oSpool)
	{
	status = WriteSpool( lpdv->ctl.hJob,
		    lpdv->chSpool,
		    //GlobalLock(lpdv->hSpool),
		    lpdv->oSpool);
	if (status != lpdv->oSpool)
	    {
	    DeleteJob(lpdv->ctl.hJob, 0);
	    lpdv->ctl.status = status;
	    lpdv->ctl.hJob = 0;
	    }
	lpdv->oSpool = 0;
	}

    return TRUE;
}

//----------------------------------*fake*------------------------------------//
// Action:  This routine is called from most output routines to see if output
//	    performed on a memory bitmap or Unidrv's own lpdv.  If it is our
//	    own lpdv, then the corresponding memory bitmap (banding bitmap)
//	    is returned.  And the incoming pointer is transformed from a point
//	    on a page to a point whose origin is at the upper left hand corner
//	    of the band.
//
// Return:  TRUE if output should be performed, false if no output should be
//	    performed.	It also updates the PF_ANYGRX_BAND dirty flag.
//
// History: Created LinS
//	    8/22/90 Updated comment block
//----------------------------------------------------------------------------//

LPBITMAP FAR PASCAL fake(lpdv, x, y)
LPDV  lpdv;
short far *x, far *y;
{
    // our device?
    if (lpdv->iType == BM_DEVICE)
	{
	if (!(lpdv->fMode & PF_ENUM_GRAPHICS))
	    {
	    lpdv->fMode |= PF_ANYGRX_PAGE;
	    return FALSE;
	    }

	if (lpdv->fMode & PF_DRAFT)
                return FALSE;

	lpdv->fMode |= PF_ANYGRX_BAND;
        if (y)
		*y -= lpdv->ctl.ptOffset.y;
        if (x)
		*x -= lpdv->ctl.ptOffset.x;
	lpdv = (LPDV) ((LPSTR)lpdv + lpdv->oBruteHdr);
	}

    return (LPBITMAP)lpdv;
}

LPDV	FAR PASCAL FixDeviceBlock(lpdv)
LPDV	lpdv;
{
    // memory bitmap
    if (!lpdv->iType)
	lpdv = (LPDV) ((LPBITMAP)lpdv)->bmlpPDevice;
    else
	if (lpdv->iType == DIBSIGNATURE)
	    // cannot find lpdv if given a DIB
	    lpdv = 0;

    return lpdv;
}

//----------------------------------*WriteChannel*----------------------------//
//  Action: Send one command.  This is the only routine called with C-Calling
//	    convention, because it must take variable number of parameters.
//	    Access the CD from the resource heap and perform arithmetic
//	    operations on the parameters if necessary.	Checks for max
//	    limit of the command.  If the resulting parameter is greater than
//	    the max limit, the command will be sent multiple times.
//
//  Parameter:	cmd is the idex into the command table (part of lpdv).
//----------------------------------------------------------------------------//

short FAR cdecl WriteChannel(lpdv, cmd, ...)
LPDV	lpdv;
WORD	cmd;
{
	LPCD	lpcd;
	LPSHORT lpparam;
	//short   i;
	short	rem = 0;		// remainder in master units
	short	divisor = 1;
	OCD	ocd;
	LPDH	lpdh;

	if (!lpdv->ctl.hJob)
	    return 0;

	ocd = lpdv->rgocdCmd[cmd];

	// no command exists for this function
	if (ocd == NOOCD)
	    return NOOCD;

	// get pointer to the command descriptor
	//lpdh = (LPDH)LockResource(lpdv->hResTabs);
	lpdh = lpdv->lpdh;
	lpcd = (LPCD) ((LPSTR)lpdh + lpdh->loHeap + ocd);

	// obtain optional parameters which follow "cmd".
	lpparam = (LPSHORT)&cmd + 1;

	// numeric parameter, translate and check maximum value
	if (lpcd->fType & CMD_FTYPE_EXTENDED)
	    {
	    register LPEXTCD lpextcd;
	    short param;

	    // CHANGE EXPECTED: there may be variable # ("CD.sCount") of
	    // EXTCD's that follow.
	    //
	    lpextcd = (LPEXTCD)(lpcd->rgchCmd + lpcd->wLength);

	    // temporary hack begin
	    if (lpextcd->fMode)
		SendCmd(lpdv, lpcd, lpparam);
	    else
		{
	    // temporary hack ends

	    // extended command descriptor, check parameter
	    if (lpextcd->sUnit > 1)
		divisor = lpextcd->sUnit;

	    // CHANGE EXPECTED: consider new field "EXTCD.sPreAdd".
	    //
	    if (lpextcd->sUnitMult > 1)
		{
		LONG lRemQuo;

		lRemQuo = UMulDiv(*lpparam, lpextcd->sUnitMult, divisor);
		param = LOWORD(lRemQuo);
		rem = HIWORD(lRemQuo) / lpextcd->sUnitMult;
		}
	    else
		{
		param = *lpparam / divisor;
		rem = *lpparam % divisor;
		}

	    param += lpextcd->sUnitAdd;

	    if (param < lpextcd->sMin)
		param = lpextcd->sMin;

	    // will exceed maximum parameter
	    if (lpextcd->sMax)
		for (; param > lpextcd->sMax; param -= lpextcd->sMax)
		    SendCmd(lpdv, lpcd, &lpextcd->sMax);

	    SendCmd(lpdv, lpcd, &param);
		}
	    }
	else
	    SendCmd(lpdv, lpcd, lpparam);

	//UnlockResource(lpdv->hResTabs);

	return rem;
}

//----------------------------------*SendCommand*----------------------------//
//  Action: Send one command.  Called by WriteChannel to format a command with
//	    one parameter in it.
//
//----------------------------------------------------------------------------//

// made far for now, so we can call from fontutil, before DOWNLOADINFO is
// implemented
short FAR  PASCAL SendCmd(lpdv, lpcd, lpparam)
//short NEAR PASCAL SendCmd(lpdv, lpcd, lpparam)
LPDV	lpdv;
LPCD	lpcd;
LPSHORT lpparam;
{
    short   i;
    short   param;
    short   ocmd;		    // offset to rgcmd
    BYTE    rgcmd[CCHMAXCMDLEN];    // build command here
    LPSTR   lpcmd;

    ocmd = 0;
    lpcmd = lpcd->rgchCmd;

    for (i = 0; i < lpcd->wLength; i++)
	{
	rgcmd[ocmd] = lpcmd[i];

	if (rgcmd[ocmd] == CMD_MARKER)
	    {
	    short digit;

	    param = *lpparam++;

	    // case 'd':  parameter as decimal number	  //
	    // case 'D':  same as case 'd' with +/- sign  //
	    // case 'c':  parameter as a single character //
	    // case 'C':  parameter as character plus '0' //
	    // case 'l':  parameter as word LSB first	  //
	    // case 'm':  parameter as word MSB first	  //
	    // case '%':  print a %			  //
	    // case 'Q':  queme method, 1/120" movements  //
	    // case 'q':  queme method, 1/48" movements   //

	    // increment i to skip over
	    i++;

	    // number of digits
	    if (lpcmd[i] > '0' && lpcmd[i] <= '9')
		{
		digit = lpcmd[i] - '0';
		// skip over the digit
		i++;
		}
	    else
		digit = 0;

	    switch (lpcmd[i])
	    {
	    case 'D':
		if (param > 0)
		    rgcmd[ocmd++] = '+';
		// fall through

	    case 'd':
		// digit has been specified
		if (digit)
		    {
		    short paramdigit;

		    // waste one itoa call to find out how many digits the
		    // param is
		    paramdigit = itoa(rgcmd + ocmd, param);
		    for (; paramdigit < digit; paramdigit++)
			rgcmd[ocmd++] = '0';
		    }
		ocmd += itoa(rgcmd + ocmd, param);
		break;

	    case 'C':
		param += '0';
		// fall through

	    case 'c':
		rgcmd[ocmd++] = param;
		break;

	    case 'l':
		rgcmd[ocmd++] = (BYTE) param;
		rgcmd[ocmd++] = (BYTE) (param >> 8);
		break;

	    case 'm':
		rgcmd[ocmd++] = (BYTE) (param >> 8);
		rgcmd[ocmd++] = (BYTE) param;
		break;

	    // will try to fold this into case 'd' in the future
//	    case 'Q':
//		if (param < 100)
//		    rgcmd[ocmd++] = '0';
//		if (param < 10)
//		    rgcmd[ocmd++] = '0';
//		ocmd += itoa(rgcmd, param);
//		break;

	    case 'q':
		rgcmd[ocmd++] = (((WORD)(param & 0x0f00)) >> 8) + '@';
		rgcmd[ocmd++] = (((WORD)(param & 0x00f0)) >> 4) + '@';
		rgcmd[ocmd++] = ((BYTE)(param & 0x000f)) + '@';
		break;

	    case CMD_MARKER:
		rgcmd[ocmd++] = CMD_MARKER;
		// did not use up a param, back up parameter pointer on the
		// stack.  1/3/91
		--lpparam;
		break;

	    default:
		break;
	    } // switch
	    } // if
	else
	    ocmd++;
	} // for
    WriteSpoolBuf(lpdv, (LPSTR) rgcmd, ocmd);
}

//------------------------------------------------------------------------------
// Function: itoa
//
// Action:  This function converts the given integer into an ASCII string.
//
// return:  The length of the string.
//-----------------------------------------------------------------------------

short FAR PASCAL itoa(buf, n)
LPSTR buf;
short n;
{
    short   fNeg;
    short   i, j;

    if (fNeg = (n < 0))
	n = -n;

    for (i = 0; n; i++)
	{
	buf[i] = n % 10 + '0';
	n /= 10;
	}

    // n was zero
    if (i == 0)
	buf[i++] = '0';

    if (fNeg)
	buf[i++] = '-';

    for (j = 0; j < i / 2; j++)
	{
	short tmp;

	tmp = buf[j];
	buf[j] = buf[i - j - 1];
	buf[i - j - 1] = tmp;
	}

    buf[i] = 0;

    return i;
}


//----------------------------------*MasterToDevice*----------------------------
// Action:  Convert from master unit to device unit
//
// 5/22/90 : redid multiplication and division algorithm
//	     remainder is still messed up
//------------------------------------------------------------------------------

short FAR PASCAL MasterToDevice(lpdv, cmd, lpdcmd)
LPDV	lpdv;
short	cmd;
register LPDEVICECMD  lpdcmd;
{
    OCD     ocd;
    LPCD    lpcd;
    //LPEXTCD lpextcd;
    short   divisor = 1;
    LPDH    lpdh;

    lpdcmd->rem = 0;
    lpdcmd->max = 0;

    ocd = lpdv->rgocdCmd[cmd];

    // no command exists for this function
    if (ocd != NOOCD)
	{
	// get pointer to the command descriptor
	//lpdh = (LPDH) LockResource(lpdv->hResTabs);
	lpdh = lpdv->lpdh;
	lpcd = (LPCD) ((LPSTR)lpdh + lpdh->loHeap + ocd);

	// numeric parameter, translate and check maximum value
	if (lpcd->fType & CMD_FTYPE_EXTENDED)
	    {
	    register LPEXTCD lpextcd;
	    //short param;

	    lpextcd = (LPEXTCD)(lpcd->rgchCmd + lpcd->wLength);

	    // extended command descriptor, check parameter
	    if (lpextcd->sUnit > 1)
		divisor = lpextcd->sUnit;

	    // CHANGE EXPECTED: consider new field "EXTCD.sPreAdd".
	    //
	    if (lpextcd->sUnitMult > 1)
		{
		LONG lRemQuo;

		lRemQuo = UMulDiv(lpdcmd->param, lpextcd->sUnitMult, divisor);
		lpdcmd->param = LOWORD(lRemQuo);
		lpdcmd->rem = HIWORD(lRemQuo) / lpextcd->sUnitMult;
		}
	    else
		{
		lpdcmd->rem = lpdcmd->param % divisor;
		lpdcmd->param /= divisor;
		}

	    lpdcmd->param += lpextcd->sUnitAdd;

     //     if (lpdcmd->param < lpextcd->sMin)
     // 	lpdcmd->param = lpextcd->sMin;

	    lpdcmd->max = lpextcd->sMax;
	    }

	//UnlockResource(lpdv->hResTabs);
	}
}


//------------------------------*SelectColor*-----------------------------------
// Action:  Selects color, 0 must be the last color to be selected.
//	    Assumes that color info contains parameters for selecting
//	    black cyan magenta yellow
//	    Keep track of the current color selection, to reduce the amount
//	    of data sent to the printer
//
// ASSUME: (lpdv->ColorInfo.fType & DC_CT_PLANE) &&
//	   (lpdv->ColorInfo.Raster.ColorPlane.fFormat == DC_CF_EXTRACT_BLACK)
//	    (i.e. all other bits are NOT set --- the default CMYK model).
//
// 5/24/90: side effect, cursor may be reset back to 0, after selecting
//     the color
//------------------------------------------------------------------------------

short FAR PASCAL SelectColor(lpdv, color)
LPDV lpdv;
short color;
{
    if (color != lpdv->ctl.sColor)
	{
	// check to see if to send CR or not.
	if (lpdv->fColorFormat & DC_CF_SEND_CR)
	    {
	    //WriteChannel(lpdv, CMD_CM_CR);
	    //XMoveto(lpdv, 0, XM_UPDATE | XM_GRAPHICS);
	    XMoveto(lpdv, 0, XM_PHYSICAL);
	    }
//	if (WriteChannel(lpdv, CMD_DC_GC_BASECMD,
//			 lpdv->rgocdCmd[CMD_DC_GC_FIRST + color]) == NOOCD)
	    WriteChannel(lpdv, CMD_DC_GC_FIRST + color);
	lpdv->ctl.sColor = color;
	}
}

//--------------------*SelectTextColor*---------------------------------------
// Action: select a text color. Adopted from SelectColor().
//
// Assume: all 8 text colors are available:
//	    Black, Red, Green, Yellow, Blue, Magenta, Cyan, White.
//-----------------------------------------------------------------------------

short FAR PASCAL SelectTextColor(lpdv, color)
LPDV lpdv;
short color;
{
    if (color != lpdv->ctl.sColor)
	{
	//WriteChannel(lpdv, CMD_CM_CR);
	//XMoveto(lpdv, 0, XM_UPDATE | XM_GRAPHICS);

	// If this color is not supported, use the default color: black.
	if (lpdv->rgocdCmd[CMD_DC_TC_FIRST + color] == NOOCD)
	    color = DC_TC_BLACK;

//	if (WriteChannel(lpdv, CMD_DC_TC_BASECMD,
//			 lpdv->rgocdCmd[CMD_DC_TC_FIRST + color]) == NOOCD)
	    WriteChannel(lpdv, CMD_DC_TC_FIRST + color);
	lpdv->ctl.sColor = color;
	}
}
