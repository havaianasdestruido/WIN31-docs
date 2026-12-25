#include "sol.h"
VSZASSERT



void FreeGm(GM *pgm)
    {
    int icol;
    COL *pcol;
    extern GM *pgmCur;

    if(pgm != NULL)
        {
        for(icol = pgm->icolMac-1; icol >= 0; icol--)
            if((pcol = pgm->rgpcol[icol]) != NULL)
                SendColMsg(pcol, msgcEnd, 0, 0);
        if(pgm == pgmCur)
            pgmCur = NULL;
        FreeUndo(&pgm->udr);
        FreeP(pgm);
        }
    }


BOOL FCreateDCBM(HDC hdc, HDC *phdc, HBITMAP *phbmOld, DY dyCol)
    {
    HDC hdcT;
    HBITMAP hbm;

    if((hdcT = CreateCompatibleDC(hdc)) == NULL)
        return fFalse;

    if((hbm = CreateCompatibleBitmap(hdc, dxCrd, dyCol)) == NULL)
        {
Error:
        DeleteDC(hdcT);
        return fFalse;
        }
    
     if((*phbmOld = SelectObject(hdcT, hbm)) == NULL)
            {
                /* Delete the bitmap */
                DeleteObject(hbm);
         goto Error; 
            }
     *phdc = hdcT;

     return fTrue;
     }


BOOL FSetDrag(BOOL fOutline)
{
    HDC hdc;
    HBITMAP hbm;
    DY dyCol;
    extern BOOL fOutlineDrag;
    extern MOVE move;
    extern GM *pgmCur;

    fOutlineDrag = fOutline;

    if(fOutline && move.fHdc)
    {
    Assert(move.hdcScreenSave);
    Assert(move.hdcCol);
    Assert(move.hbmScreenSaveOld);
    Assert(move.hbmColOld);
    Assert(move.hdcT);

    DeleteObject(SelectObject(move.hdcCol, move.hbmColOld));
    DeleteDC(move.hdcCol);

    DeleteObject(SelectObject(move.hdcScreenSave, move.hbmScreenSaveOld));
    DeleteDC(move.hdcScreenSave);

    DeleteObject(SelectObject(move.hdcT, move.hbmT));
    DeleteDC(move.hdcT);
    move.fHdc = fFalse;
    }

    if(!fOutline && !move.fHdc)
    {
    hdc = GetDC(hwndApp);
    if(hdc == NULL)
    {
OOM:
        ErrorIds(idsNoFullDrag);
        fOutlineDrag = fTrue;
        move.fHdc = fFalse;
        return fFalse;
    }

    move.hdcScreen = NULL;

    if(!FCreateDCBM(hdc, &move.hdcScreenSave, &move.hbmScreenSaveOld, pgmCur->dyDragMax))
        {
            ReleaseDC(hwndApp,hdc);
        goto OOM;
        }

    if(!FCreateDCBM(hdc, &move.hdcT, &move.hbmT, pgmCur->dyDragMax))
    {
OOM1:
            ReleaseDC(hwndApp,hdc);
        DeleteObject(SelectObject(move.hdcScreenSave, move.hbmScreenSaveOld));
        DeleteDC(move.hdcScreenSave);
        goto OOM;
    }

    if(!FCreateDCBM(hdc, &move.hdcCol, &move.hbmColOld, pgmCur->dyDragMax))
    {
        DeleteObject(SelectObject(move.hdcT, move.hbmT));
        DeleteDC(move.hdcT);
        goto OOM1;
    }

    move.fHdc = fTrue;
    ReleaseDC(hwndApp, hdc);
    }
return fTrue;
}




BOOL FInitGm()
{
    BOOL FInitKlondGm();

    return FInitKlondGm();
}


BOOL DefGmInit(GM *pgm, BOOL fResetScore)
    {
    extern int ccrdDeal; 

    pgm->fDealt = fFalse;
    if(fResetScore)
        pgm->sco = 0;
    pgm->iqsecScore = 0;
    pgm->irep = 0;
    pgm->icolHilight = pgm->icolSel = icolNil;
    pgm->icolKbd = 0;
    pgm->icrdKbd = 0;
    pgm->fInput = fFalse;
    pgm->fWon = fFalse;
    pgm->ccrdDeal = ccrdDeal;
    return fTrue;
    }



BOOL DefGmMouseDown(GM *pgm, PT *ppt, int icolFirst)
    {
    int icol;
    extern PT ptNil;
    extern BOOL fOutlineDrag;

    /* sel already in effect */
    if(FSelOfGm(pgm))
        return fFalse;
    if(!pgm->fDealt)
        return fFalse;
    pgm->fInput = fTrue;
    pgm->fButtonDown = fTrue;
    for(icol = icolFirst; icol < pgm->icolMac; icol++)
        {
        if(SendColMsg(pgm->rgpcol[icol], msgcHit, (int) ppt, 0) != icrdNil)
            {
            pgm->icolSel = icol;
            pgm->ptMousePrev = ptNil;

            // KLUDGE:  in col render, we redraw the column after a selection 
            // is made.  if the mouse isn't moved, no image of the selected
            // card shows up. 
            if(!fOutlineDrag)
                {
                //SendGmMsg(pgm, msggMouseMove, (int) ppt, 0);
                pgm->ptMousePrev = *ppt;
                }
            return fTrue;
            }
        }
    return fFalse;
    }

BOOL DefGmMouseUp(GM *pgm, PT *pptBogus, BOOL fNoMove)
    {
    COL *pcolSel, *pcolHilight;
    BOOL fResult = fFalse;
    extern PT ptNil;

    pgm->fButtonDown = fFalse;
    if(FSelOfGm(pgm))
        {
        pcolSel = pgm->rgpcol[pgm->icolSel];
        if(FHilightOfGm(pgm))
            {
            pcolHilight = pgm->rgpcol[pgm->icolHilight];
            SendGmMsg(pgm, msggSaveUndo, pgm->icolHilight, pgm->icolSel);
            SendColMsg(pcolHilight, msgcDragInvert, 0, 0);
            if(fNoMove)
                {
                SendColMsg(pcolSel, msgcMouseUp, (int) &pgm->ptMousePrev, fTrue);
                fResult = fTrue;
                goto Return;
                }
            SendColMsg(pcolSel, msgcMouseUp, (int) &pgm->ptMousePrev, fFalse);
            fResult = SendColMsg(pcolHilight, msgcMove, (int) pcolSel, icrdToEnd) &&
                SendGmMsg(pgm, msggScore, (int) pcolHilight, (int) pcolSel);
            pgm->icolHilight = icolNil;
            if(SendGmMsg(pgm, msggIsWinner, 0, 0))
                SendGmMsg(pgm, msggWinner, 0, 0);
            }
        else
            SendColMsg(pcolSel, msgcMouseUp, (int) &pgm->ptMousePrev, fTrue);

Return:
        SendColMsg(pcolSel, msgcEndSel, fFalse, 0);
        }
    pgm->icolSel = icolNil;
    return fResult;
    }



BOOL DefGmMouseDblClk(GM *pgm, PT * ppt)
{
    int icol;


    for(icol = 0; icol < pgm->icolMac; icol++)
        if(SendColMsg(pgm->rgpcol[icol], msgcDblClk, (int) ppt, icol))
            return fTrue;
    return fFalse;
}



BOOL DefGmMouseMove(GM *pgm, PT *ppt)
{
    COL *pcol;
    int icol;
    extern PT ptNil;

    if(FSelOfGm(pgm))
        {
        Assert(pgm->icolSel < pgm->icolMac);
        /* draw new outline */
        pcol = pgm->rgpcol[pgm->icolSel];
        SendColMsg(pcol, msgcDrawOutline, (int) ppt, (int) &pgm->ptMousePrev);
        pgm->ptMousePrev = *ppt;
        for(icol = 0; icol < pgm->icolMac; icol++)
            if(SendColMsg(pgm->rgpcol[icol], msgcValidMovePt, (int)pgm->rgpcol[pgm->icolSel], (int) ppt) != icrdNil)
                {
                 if(icol != pgm->icolHilight)
                     {
                    if(FHilightOfGm(pgm))
                        SendColMsg(pgm->rgpcol[pgm->icolHilight], msgcDragInvert, 0, 0);
                     pgm->icolHilight = icol;
                     return SendColMsg(pgm->rgpcol[icol], msgcDragInvert, 0, 0);
                     }
                 else
                     return fTrue;
                }
        /* nothing to hilight */
        if(FHilightOfGm(pgm))
            {
            SendColMsg(pgm->rgpcol[pgm->icolHilight], msgcDragInvert, 0, 0);
            pgm->icolHilight = icolNil;
            return fTrue;
            }
        }
    return fFalse;
}


BOOL DefGmPaint(GM *pgm, PAINTSTRUCT *ppaint)
{
    int icol;
    HDC hdc;

    hdc = HdcSet(ppaint->hdc, 0, 0);

    if(!pgm->fDealt)
        goto Return;
    for(icol = 0; icol < pgm->icolMac; icol++)
        SendColMsg(pgm->rgpcol[icol], msgcPaint, (int) ppaint, 0);
Return:
    HdcSet(hdc, 0, 0);
    return fTrue;
}


BOOL DefGmUndo(GM *pgm)
{
    UDR *pudr;

    Assert(!FSelOfGm(pgm));
    pudr = &pgm->udr;
    if(!pudr->fAvail)
        return fFalse;
    Assert(pudr->icol1 != icolNil);
    Assert(pudr->icol2 != icolNil);

    Assert(pudr->icol1 < pgm->icolMax);
    Assert(pudr->icol2 < pgm->icolMax);

    pgm->sco = pudr->sco;
    pgm->irep = pudr->irep;
    SendGmMsg(pgm, msggChangeScore, 0, 0);

    SendColMsg(pgm->rgpcol[pudr->icol1], msgcCopy, (int) pudr->rgpcol[0], fTrue);
    SendColMsg(pgm->rgpcol[pudr->icol2], msgcCopy, (int) pudr->rgpcol[1], fTrue);
    /* end any selectons if we had 'em */
    SendColMsg(pgm->rgpcol[pudr->icol1], msgcEndSel, 0, 0);
    SendColMsg(pgm->rgpcol[pudr->icol2], msgcEndSel, 0, 0);
    SendGmMsg(pgm, msggKillUndo, 0, 0);
    return fTrue;
}



/* in future: may want to alloc columns */
BOOL DefGmSaveUndo(GM *pgm, int icol1, int icol2)
{
    extern BOOL fDecrementirep;

    Assert(icol1 != icolNil);
    Assert(icol2 != icolNil);
    Assert(icol1 < pgm->icolMac);
    Assert(icol2 < pgm->icolMac);
    Assert(icol1 != icol2);

    /* should use msgcCopy, but undo colcls's may not be set correctly */
    bltb(pgm->rgpcol[icol1], pgm->udr.rgpcol[0], sizeof(COL)+(pgm->rgpcol[icol1]->icrdMac-1)*sizeof(CRD));
    bltb(pgm->rgpcol[icol2], pgm->udr.rgpcol[1], sizeof(COL)+(pgm->rgpcol[icol2]->icrdMac-1)*sizeof(CRD));
    pgm->udr.icol1 = icol1;
    pgm->udr.icol2 = icol2;
    pgm->udr.fAvail = fTrue;
    pgm->udr.sco = pgm->sco;
    pgm->udr.irep = pgm->irep;
    if (fDecrementirep)                 // win31 bug#1656... if we undo after
    {                                   // flipping the deck back over, we
        pgm->udr.irep--;                // need to decrement the number of
        fDecrementirep=FALSE;           // times we've been through the deck.
    }
    return fTrue;
}



void NewKbdColAbs(GM *pgm, int icol)
    {
    Assert(icol >= 0);
    Assert(icol < pgm->icolMac);

    if(!SendColMsg(pgm->rgpcol[icol], msgcValidKbdColSel, FSelOfGm(pgm), 0))
        /* beep? */
        return; 

    pgm->icolKbd = icol;
    pgm->icrdKbd = SendColMsg(pgm->rgpcol[pgm->icolKbd], msgcNumCards, fFalse, 0)-1;
    if(pgm->icrdKbd < 0)
        pgm->icrdKbd = 0;
    }


void NewKbdCol(GM *pgm, int dcol, BOOL fNextGroup)
    {
    int icolNew;

    icolNew = pgm->icolKbd;
    if(icolNew == icolNil)
        icolNew = 0;
    if(dcol != 0)
        {
        do
            {
            icolNew += dcol;
            if(icolNew < 0)
                icolNew = pgm->icolMac-1;
            else if(icolNew >= pgm->icolMac)
                icolNew = 0;
    
            /* only one col class and looped through all col's */
            if(icolNew == pgm->icolKbd)
                break;
            }
        while (!SendColMsg(pgm->rgpcol[icolNew], msgcValidKbdColSel, FSelOfGm(pgm), 0) ||
                (fNextGroup &&
                    pgm->rgpcol[icolNew]->pcolcls->tcls ==
                       pgm->rgpcol[pgm->icolKbd]->pcolcls->tcls));

        }
    
    NewKbdColAbs(pgm, icolNew);
    }




void NewKbdCrd(GM *pgm, int dcrd)
    {
    int icrdUpMac, icrdMac;
    int icrdKbdNew;

    icrdUpMac = SendColMsg(pgm->rgpcol[pgm->icolKbd], msgcNumCards, fTrue, 0);
    icrdMac = SendColMsg(pgm->rgpcol[pgm->icolKbd], msgcNumCards, fFalse, 0);

    if(icrdMac == 0)
        icrdKbdNew = 0;
    else
        {
        if(icrdUpMac == 0)
            icrdKbdNew = icrdMac-1;
        else
            icrdKbdNew = PegRange(pgm->icrdKbd+dcrd, icrdMac-icrdUpMac, icrdMac-1);
        }
    if(SendColMsg(pgm->rgpcol[pgm->icolKbd], msgcValidKbdCrdSel, icrdKbdNew, 0))
        pgm->icrdKbd = icrdKbdNew;
    }





BOOL DefGmKeyHit(GM *pgm, int vk)
    {
    PT pt, ptCurs;
    COLCLS *pcolcls;
    extern PT ptNil;
    extern HWND hwndApp;

    /* cancel any mouse selections */

    switch(vk)
        {
    case VK_SPACE:
    case VK_RETURN:
        if(!FSelOfGm(pgm))
            {
            /* begin a selection */
            NewKbdCrd(pgm, 0);  // !!!
            SendColMsg(pgm->rgpcol[pgm->icolKbd], msgcGetPtInCrd, pgm->icrdKbd, (int) &pt);
            if(!SendGmMsg(pgm, msggMouseDown, (int) &pt, 0))
                return fFalse;
            NewKbdCol(pgm, 0, fFalse);
            goto Display;
            }
        else
            {
            /* possibly make a move */
            SendGmMsg(pgm, msggMouseUp, NULL, fFalse);
            NewKbdCol(pgm, 0, fFalse);
            return fTrue;
            }

    case VK_ESCAPE:
        SendGmMsg(pgm, msggMouseUp, NULL, fTrue);
        return fTrue;

    case VK_LEFT:
        /* Should these be VK_CONTROL??? */
        NewKbdCol(pgm, -1, GetKeyState(VK_SHIFT) < 0);
        goto Display;

    case VK_RIGHT:
        NewKbdCol(pgm, 1, GetKeyState(VK_SHIFT) < 0);
        goto Display;

    case VK_UP:
        NewKbdCrd(pgm, -1);
        goto Display;

    case VK_DOWN:
        NewKbdCrd(pgm, 1);
        goto Display;

    case VK_HOME:
        NewKbdColAbs(pgm, 0);
        goto Display;

    case VK_END:
        NewKbdColAbs(pgm, pgm->icolMac-1);
        goto Display;

    case VK_TAB:
        NewKbdCol(pgm, GetKeyState(VK_SHIFT) < 0 ? -1 : 1, fTrue);
Display:
        SendColMsg(pgm->rgpcol[pgm->icolKbd], msgcGetPtInCrd, pgm->icrdKbd, (int) &pt); 
        ptCurs = pt;
        ClientToScreen(hwndApp, (LPPOINT) &ptCurs);
        if(FSelOfGm(pgm))
            {
            if(SendColMsg(pgm->rgpcol[pgm->icolKbd], msgcNumCards, fFalse, 0) > 0)
                {
                pcolcls = pgm->rgpcol[pgm->icolKbd]->pcolcls;
                ptCurs.y += pcolcls->dyUp;
                /* dxUp ? */
                }
            }

        /* SetCursorPos will cause WM_MOUSEMOVE to be sent */
        SetCursorPos(ptCurs.x, ptCurs.y);
        return fTrue;
        }
    }



BOOL DefGmChangeScore(GM *pgm, int cs, int sco)
    {
    void StatUpdate();
    extern SMD smd;
    
    if(smd == smdNone)
        return fTrue;
    switch(cs)
        {
    default:
        return fTrue;
    case csAbs:
        pgm->sco = sco;
        break;
    case csDel:
        pgm->sco += sco;
        break;
    case csDelPos:
        pgm->sco = WMax(pgm->sco+sco, 0);
        break;
        }
    StatUpdate();

    return fTrue;
    }


BOOL DefGmWinner(GM *pgm)
    {
    pgm->fWon = fFalse;
    if(FYesNoAlert(idsDealAgain))
        PostMessage(hwndApp, WM_COMMAND, idsInitiate, 0L);
    return fTrue;
    }


int DefGmProc(GM *pgm, int msgg, int wp1, int wp2)
    {

    switch(msgg)
        {
    case msggInit:
        return DefGmInit(pgm, wp1);
    case msggEnd:
        FreeGm(pgm);
        break;

    case msggKeyHit:
        return DefGmKeyHit(pgm, wp1);
        
    case msggMouseDown: /* wp1 == ppt, wp2 = icolFirst (normally 0) */
        return DefGmMouseDown(pgm, (PT *)wp1, wp2);

    case msggMouseUp:
        return DefGmMouseUp(pgm, (PT *)wp1, wp2);

    case msggMouseMove:
        return DefGmMouseMove(pgm, (PT *)wp1);

    case msggMouseDblClk:
        return DefGmMouseDblClk(pgm, (PT *)wp1);

    case msggPaint:
        return DefGmPaint(pgm, (PAINTSTRUCT *)wp1);

    case msggDeal:
        Assert(fFalse);

    case msggUndo:
        return DefGmUndo(pgm);

    case msggSaveUndo:
        
        return DefGmSaveUndo(pgm, wp1, wp2);

    case msggKillUndo:
        /* in future may want to free columns */
        pgm->udr.fAvail = fFalse;
        break;
    case msggIsWinner:
        return fFalse;
    case msggWinner:
        return DefGmWinner(pgm);
    case msggTimer:
        return fFalse;
    case msggScore:
        return fTrue;
    case msggChangeScore:
        return DefGmChangeScore(pgm, wp1, wp2);

        }

    return fFalse;
    }
            

