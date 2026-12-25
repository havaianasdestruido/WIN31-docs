#include "sol.h"
VSZASSERT


#ifdef WINVER_2
int FAR PASCAL _lclose(int);
int FAR PASCAL _lread(int, LPSTR, int);
int FAR PASCAL _llseek(int, long, int);

#endif




void *PAlloc(int cb)
    {
    char *p;

    p = (char *)LocalAlloc(LPTR, cb);
    Assert(p != NULL);
    return (void *)p;
    }


void FreeP(void *p)
    {
    LocalFree((HANDLE) p);
    }



void InvertRc(RC *prc)
    {
    Assert(xOrgCur == 0);
    Assert(yOrgCur == 0);
    AssertHdcCur();

    InvertRect(hdcCur, (LPRECT) prc);
    }


void DrawCard(CRD *pcrd)
    {
    int cdtDrawExt();
    extern LONG rgbTable;
    extern int modeFaceDown;
    extern BOOL fHalfCards;

    AssertHdcCur();
    cdtDrawExt(hdcCur, pcrd->pt.x-xOrgCur, pcrd->pt.y-yOrgCur, dxCrd, dyCrd, pcrd->fUp ? pcrd->cd : modeFaceDown, pcrd->fUp ? FACEUP : FACEDOWN, rgbTable);
    }


void DrawOutline(PT *ppt, int ccrd, DX dx, DY dy)    
    {
    Y y;
    PT pt;
    int rop2;
    if(!FGetHdc())
        return;

    pt = *ppt;

    rop2 = SetROP2(hdcCur, R2_NOT);
    MoveTo(hdcCur, pt.x, pt.y);
    LineTo(hdcCur, pt.x+dxCrd, pt.y);
    LineTo(hdcCur, pt.x+dxCrd, y = pt.y+dyCrd+(ccrd-1) * dy);
    LineTo(hdcCur, pt.x, y);
    LineTo(hdcCur, pt.x, pt.y);
    y = pt.y;
    while(--ccrd)
        {
        y += dy;
        MoveTo(hdcCur, pt.x, y);
        LineTo(hdcCur, pt.x+dxCrd, y);
        }
    SetROP2(hdcCur, rop2);
    ReleaseHdc();
    }

void DrawCardPt(CRD *pcrd, PT *ppt)
    {
    int cdtDrawExt();
    extern LONG rgbTable;
    extern int modeFaceDown;

    AssertHdcCur();
    cdtDrawExt(hdcCur, ppt->x-xOrgCur, ppt->y-yOrgCur, dxCrd, dyCrd, pcrd->fUp ? pcrd->cd : modeFaceDown, pcrd->fUp ? FACEUP : FACEDOWN, rgbTable);
    }

void DrawCardExt(PT *ppt, int cd, int mode)
    {
    void DrawBackground();
    extern LONG rgbTable;

    AssertHdcCur();

#ifdef WINVER_2
#ifdef OLD
    if(mode == INVISIBLEGHOST)
        DrawBackground(ppt->x, ppt->y, ppt->x+dxCrd, ppt->y+dyCrd);
#endif
#endif
    cdtDrawExt(hdcCur, ppt->x-xOrgCur, ppt->y-yOrgCur, dxCrd, dyCrd, cd, mode, rgbTable);
    }


void DrawBackground(X xLeft, Y yTop, X xRight, Y yBot)
    {
    HBRUSH hbr;
    HANDLE hpen;
    extern HBRUSH hbrTable;


#ifdef OLD  // WINVER_2
    DrawBgnd(xLeft, yTop, xRight, yBot);
    return;
#else
    AssertHdcCur();
    SetBrushOrg(hdcCur, xOrgCur, yOrgCur);
    UnrealizeObject(hbrTable);
    if((hbr = SelectObject(hdcCur, hbrTable)) != NULL)
        {
        Assert(xRight >= xLeft);
        Assert(yBot >= yTop);
        PatBlt(hdcCur, xLeft-xOrgCur, yTop-yOrgCur, xRight-xLeft, yBot-yTop, PATCOPY);
        SelectObject(hdcCur, hbr);
        }
#endif
    }


void EraseScreen(void)
    {
    HDC hdc;
    RC rc;
    extern HWND hwndApp;
    BOOL fGetDc;
    HDC HdcSet();

    if(!FGetHdc())
        return;
    GetClientRect(hwndApp, (LPRECT) &rc);
    DrawBackground(rc.xLeft, rc.yTop, rc.xRight, rc.yBot);
    ReleaseHdc();
    }





BOOL FPtInCrd(CRD *pcrd, PT pt)
    {

    return(pt.x >= pcrd->pt.x && pt.x < pcrd->pt.x+dxCrd &&
             pt.y >= pcrd->pt.y && pt.y < pcrd->pt.y+dyCrd);
    }




BOOL FRectIsect(RC *prc1, RC *prc2)
    {
    RC rcDummy;

    return(IntersectRect((LPRECT) &rcDummy, (LPRECT) prc1, (LPRECT) prc2));
    }


void CrdRcFromPt(PT *ppt, RC *prc)
    {
    prc->xRight = (prc->xLeft = ppt->x) + dxCrd;
    prc->yBot = (prc->yTop = ppt->y) + dyCrd;
    }


BOOL FCrdRectIsect(CRD *pcrd, RC *prc)
    {
    RC rcDummy;
    RC rcCrd;

    CrdRcFromPt(&pcrd->pt, &rcCrd);
    return(IntersectRect((LPRECT) &rcDummy, (LPRECT) &rcCrd, (LPRECT) prc));
    }

// BUG: only considers upper left and lower right corners
// this is ok for my purposes now, but beware...
BOOL FRectAllVisible(HDC hdc, RC *prc)
    {
    return PtVisible(hdc, prc->xLeft, prc->yTop) && PtVisible(hdc, prc->xRight, prc->yBot);
    }


void OffsetPt(PT *ppt, DEL *pdel, PT *pptDest)
    {
    pptDest->x = ppt->x + pdel->dx;
    pptDest->y = ppt->y + pdel->dy;
    }


void SwapCards(CRD *pcrd1, CRD *pcrd2)
    {
    CRD crdT;

    crdT = *pcrd1;
    *pcrd1 = *pcrd2;
    *pcrd2 = crdT;
    }





char *PszCopy(char *pszFrom, char *rgchTo)
    {
    while (*rgchTo++ = *pszFrom++)
        ;
    return(rgchTo-1);
    }


int CchSzLen(char *sz)
    {
    int cch;

    for (cch = 0; *sz++; cch++)
        ;
    return(cch);
    }


int CchLpszLen(char far *lpsz)
    {
    int cch;

    for (cch = 0; *lpsz++; cch++)
        ;
    return(cch);
    }


int CchDecodeInt(char *rgch, int w)
    {
    int fNeg;
    char *pch, *pchT;
    char rgchT[5];

    if (fNeg = w<0)
        w = -w;
        
    pchT = rgchT;
    do
        {
        *pchT++ = (char)('0' + (char) (w % 10));
        w /= 10;
        }
    while (w);
    pch = rgch;
    if (fNeg)
        *pch++ = '-';
    do
        *pch++ = *--pchT;
    while (pchT > rgchT);
    *pch = '\000';
    return((int)(pch - rgch));
    }

void Error(char *sz)
    {
    extern HWND hwndApp;
    extern char szAppName[];


    MessageBox(hwndApp, (LPSTR)sz, (LPSTR)szAppName, MB_OK|MB_ICONEXCLAMATION);
    }

// returns fTrue if yes is clicked 
BOOL FYesNoAlert(ids)
    {
    char sz[128];
    int id;
    extern char szAppName[];

    CchString(sz, ids);
    id = MessageBox(hwndApp, sz, szAppName, MB_YESNO|MB_ICONEXCLAMATION);
    return id == IDYES || id == IDOK;
    }


void ErrorIds(int ids)
    {
    char sz[128];

    CchString(sz, ids);
    Error(sz);
    }

int WMin(int w1, int w2)
    {
    return(w1 < w2 ? w1 : w2);
    }        


int WMax(int w1, int w2)
    {
    return(w1 > w2 ? w1 : w2);
    }



int WParseLpch(char far **plpch)
    {
    BOOL fNeg;
    char far *lpch;
    int w;

    for (lpch = *plpch; *lpch == ' '; )
        lpch++;
    if (fNeg = (*lpch == '-'))
        {
        lpch++;
        fNeg = fTrue;
        }
    /* not a number */
    if (!FInRange(*lpch, '0', '9'))
        return(0x8000);
    w = 0;
    do
        {
        w = w*10 + *lpch++ - '0';
        }
    while (FInRange(*lpch, '0', '9'));
    *plpch = lpch;
    return(fNeg ? -w : w);
    }


BOOL FInRange(int w, int wFirst, int wLast)
    {
    Assert(wFirst <= wLast);
    return(w >= wFirst && w <= wLast);
    }


int PegRange(int w, int wFirst, int wLast)
    {
    Assert(wFirst <= wLast);
    if(w < wFirst)
        return wFirst;
    else if(w > wLast)
        return wLast;
    else
        return w;
    }


void OOM()
    {
    extern char szOOM[];
    Error(szOOM);
    }

void NYI()
    {
    Error("Not Yet Implemented");
    }

int CchString(char *sz, int ids)
    {
    extern HANDLE hinstApp;

    return LoadString(hinstApp, ids, (char far *)sz, 255);
    }



BOOL FWriteIniString(int idsTopic, int idsItem, char *szValue)
    {
    char szItem[OBJSTRINGSMAX];
    char szTopic[OBJSTRINGSMAX];

    CchString(szTopic, idsTopic);
    CchString(szItem, idsItem);
    return WritePrivateProfileString(szTopic, szItem, szValue, (LPSTR)"SOL.INI");
    }

BOOL FWriteIniInt(int idsTopic, int idsItem, int w)
    {
    char sz[OBJSTRINGSMAX];

    CchDecodeInt(sz, w);
    return FWriteIniString(idsTopic, idsItem, sz);
    }


BOOL FGetIniString(int idsTopic, int idsItem, char *sz, char *szDefault, int cchMax)
    {
    char szItem[OBJSTRINGSMAX];
    char szTopic[OBJSTRINGSMAX];
    extern char szAppName[];

    CchString(szTopic, idsTopic);
    CchString(szItem, idsItem);
    
    GetPrivateProfileString(szTopic, szItem, szDefault, sz, cchMax, (LPSTR)"SOL.INI");
    return fTrue;
    }


int GetIniInt(int idsTopic, int idsItem, int wDefault)
    {
    char szItem[OBJSTRINGSMAX];
    char szTopic[OBJSTRINGSMAX];
    extern char szAppIniKey[];

    CchString(szTopic, idsTopic);
    CchString(szItem, idsItem);

    return GetPrivateProfileInt(szTopic, szItem, wDefault, (LPSTR)"SOL.INI");
    }
