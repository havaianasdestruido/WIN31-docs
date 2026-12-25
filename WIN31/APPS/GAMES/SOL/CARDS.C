#include "sol.h"
#ifndef DLL
VSZASSERT
#else
#endif


#define COOLCARD



#ifdef COOLCARD
void SaveCorners(HDC hdc, long far *rgRGB, int x, int y, int dx, int dy);
void RestoreCorners(HDC hdc, long far *rgRGB, int x, int y, int dx, int dy);
#endif

void MyDeleteHbm(HBITMAP hbm);



typedef struct
    {
    int id;
    DX  dx;
    DY     dy;
    } SPR;

#define isprMax 4

typedef struct
    {
    int cdBase;
    DX dxspr;
    DY dyspr;
    int isprMac;
    SPR rgspr[isprMax];
    } ANI;
    
#define ianiMax 4
static ANI rgani[ianiMax] = 
    { IDFACEDOWN12, 32, 22, 4, 
        {IDASLIME1, 32, 32,
         IDASLIME2, 32, 32,
         IDASLIME1, 32, 32,
         IDFACEDOWN12, 32, 32
        },
      IDFACEDOWN10, 36, 12, 2,
          {IDAKASTL1, 42, 12,
         IDFACEDOWN10, 42, 12,
         0, 0, 0,
         0, 0, 0
        },
      IDFACEDOWN11, 14, 12, 4,
          {
        IDAFLIPE1, 47, 1,
        IDAFLIPE2, 47, 1,
        IDAFLIPE1, 47, 1,
        IDFACEDOWN11, 47, 1
        },
      IDFACEDOWN3, 24, 7, 4,
          {
        IDABROBOT1, 24, 40,
        IDABROBOT2, 24, 40,
        IDABROBOT1, 24, 40,
        IDFACEDOWN3, 24, 40
        }
    // remember to inc ianiMax
    };




static int        cLoaded = 0;
static HBITMAP    hbmCard[52] =
    {NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
     NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
     NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
     NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL};
static HBITMAP hbmGhost = NULL;
static HBITMAP    hbmBack = NULL;
static HBITMAP hbmDeckX = NULL;
static HBITMAP hbmDeckO = NULL;
static int idback = NULL;
static int        dxCard, dyCard;
static int        cInits = 0;


#ifdef DLL
HANDLE            hinstApp;
#else
extern HANDLE  hinstApp;
#endif

BOOL FAR PASCAL cdtInit(int FAR *pdxCard, int FAR *pdyCard)
/*
 * Parameters:
 *    pdxCard, pdyCard
 *            Far pointers to ints where card size will be placed
 *
 * Returns:
 *    True when successful, False when it can't find one of the standard
 *    bitmaps.
 */
    {
   BITMAP        bmCard;
    HDC hdc;

#ifdef DLL
    if (cInits++ != 0)
        {
        *pdxCard = dxCard;
        *pdyCard = dyCard;
        return fTrue;
        }
#endif
   hbmGhost = LoadBitmap( hinstApp, MAKEINTRESOURCE(IDGHOST));
    hbmDeckX = LoadBitmap( hinstApp, MAKEINTRESOURCE(IDX));
    hbmDeckO = LoadBitmap( hinstApp, MAKEINTRESOURCE(IDO));
    if(hbmGhost == NULL || hbmDeckX == NULL || hbmDeckO == NULL)
        goto Fail;
    GetObject( hbmGhost, sizeof( BITMAP), (LPSTR)&bmCard);
    dxCard = *pdxCard = bmCard.bmWidth;
    dyCard = *pdyCard = bmCard.bmHeight;
    return fTrue;
Fail:
    MyDeleteHbm(hbmGhost);
    MyDeleteHbm(hbmDeckX);
    MyDeleteHbm(hbmDeckO);
    return fFalse;
    }




BOOL FAR PASCAL cdtDrawExt(HDC hdc, int x, int y, int dx, int dy, 
                                    int cd, int mode, DWORD rgbBgnd)
/*
 * Parameters:
 *    hdc      HDC to window to draw cards on
 *    x, y    Where you'd like them
 * dx,dy card extents
 *    cd        Card to be drawn
 *    mode    Way you want it drawn
 *
 * Returns:
 *    True if card successfully drawn, False otherwise
 */
    {
   HBITMAP        hbmSav;
   HDC            hdcMemory;
    HBITMAP        HbmFromCd();
    DWORD            dwRop;
    HBRUSH        hbr;
    PT             pt;
    BOOL FLoadBack();
#ifdef COOLCARD
    long rgRGB[12];
#endif

    Assert(hdc != NULL);
        switch (mode)
            {
        default:
            Assert(fFalse);
            break;
        case FACEUP:
            hbmSav = HbmFromCd(cd);
            dwRop = SRCCOPY;
            break;
        case FACEDOWN:
            if(!FLoadBack(cd))
                return fFalse;
            hbmSav = hbmBack;
            dwRop = SRCCOPY;
            break;
        case REMOVE:
        case GHOST:
            hbr = CreateSolidBrush( rgbBgnd);
            if(hbr == NULL)
                return fFalse;
            *(long *)&pt = GetDCOrg(hdc);
            SetBrushOrg( hdc, pt.x, pt.y);
            UnrealizeObject( hbr);
            if((hbr = SelectObject( hdc, hbr)) != NULL)
                {
                PatBlt(hdc, x, y, dx, dy, PATCOPY);
                hbr = SelectObject( hdc, hbr);
                }
            DeleteObject( hbr);
            if(mode == REMOVE)
                return fTrue;
            Assert(mode == GHOST);
             // default: fall thru

        case INVISIBLEGHOST:
            hbmSav = hbmGhost;
            dwRop = SRCAND;
            break;

        case DECKX:
            hbmSav = hbmDeckX;
            dwRop = SRCCOPY;
            break;
        case DECKO:
            hbmSav = hbmDeckO;
            dwRop = SRCCOPY;
            break;
            
        case HILITE:
            hbmSav = HbmFromCd( cd);
            dwRop = NOTSRCCOPY;
            break;
            }
    if (hbmSav == NULL)
        return fFalse;
    else
        {
        hdcMemory = CreateCompatibleDC( hdc);
        if(hdcMemory == NULL)
            return fFalse;

        if((hbmSav = SelectObject( hdcMemory, hbmSav)) != NULL)
            {
#ifdef COOLCARD
            SaveCorners(hdc, rgRGB, x, y, dx, dy);
#endif
            if(dx != dxCard || dy != dyCard)
                StretchBlt(hdc, x, y, dx, dy, hdcMemory, 0, 0, dxCard, dyCard, dwRop);
            else
                BitBlt( hdc, x, y, dxCard, dyCard, hdcMemory, 0, 0, dwRop);

            SelectObject( hdcMemory, hbmSav);
            /* draw the border for the red cards */
            if(mode == FACEUP)
                {
                int icd;

                icd = RaFromCd(cd) % 13 + SuFromCd(cd) * 13+1;
                if((icd >= IDADIAMONDS && icd <= IDTDIAMONDS) || 
                    (icd >= IDAHEARTS && icd <= IDTHEARTS))
                    {
                    PatBlt(hdc, x+2, y, dx-4, 1, BLACKNESS);  // top
                    PatBlt(hdc, x+dx-1, y+2, 1, dy-4, BLACKNESS); // right
                    PatBlt(hdc, x+2, y+dy-1, dx-4, 1, BLACKNESS); // bottom
                    PatBlt(hdc, x, y+2, 1, dy-4, BLACKNESS); // left
                    SetPixel(hdc, x+1, y+1, 0L); // top left
                    SetPixel(hdc, x+dx-2, y+1, 0L); // top right
                    SetPixel(hdc, x+dx-2, y+dy-2, 0L); // bot right
                    SetPixel(hdc, x+1, y+dy-2, 0L);    // bot left
#ifdef OLD
                    PatBlt(hdc, x+2, y, dx-4-1, 1, BLACKNESS);  // top
                    PatBlt(hdc, x+dx-1, y+2, 1, dy-4-1, BLACKNESS); // right
                    PatBlt(hdc, x+2, y+dy-1, dx-4-1, 1, BLACKNESS); // bottom
                    PatBlt(hdc, x, y+2, 1, dy-4-1, BLACKNESS); // left
                    SetPixel(hdc, x+1, y+1, 0L); // top left
                    SetPixel(hdc, x+dx-2, y+1, 0L); // top right
                    SetPixel(hdc, x+dx-2, y+dy-2, 0L); // bot right
                    SetPixel(hdc, x+1, y+dy-2, 0L);    // bot left
#endif
#ifdef OLD
                    hpen = SelectObject(hdc, GetStockObject(BLACK_PEN));
                    MoveTo(hdc, x+2, y);
                    LineTo(hdc, x+dx-3, y);
                    LineTo(hdc, x+dx-1, y+2);
                    LineTo(hdc, x+dx-1, y+dy-3);
                    LineTo(hdc, x+dx-3, y+dy-1);
                    LineTo(hdc, x+2, y+dy-1);
                    LineTo(hdc, x, y+dy-3);
                    LineTo(hdc, x, y+2);
                    LineTo(hdc, x+2, y);
                    SelectObject(hdc, hpen);
#endif
#ifdef OLD
                    hbmSav = SelectObject(hdcMemory, hbmFrame);
                    if(dx != dxCard || dy != dyCard)
                        StretchBlt(hdc, x, y, dx, dy, hdcMemory, 0, 0, dxCard, dyCard, SRCAND);
                    else
                        BitBlt( hdc, x, y, dxCard, dyCard, hdcMemory, 0, 0, SRCAND);
                    SelectObject(hdcMemory, hbmSav);
#endif
                    }                
                }
#ifdef COOLCARD
            RestoreCorners(hdc, rgRGB, x, y, dx, dy);
#endif
            }
        DeleteDC( hdcMemory);
        return fTrue;
        }
    }








BOOL FAR PASCAL cdtDraw(HDC hdc, int x, int y, int cd, int mode, DWORD rgbBgnd)
/*
 * Parameters:
 *    hdc        HDC to window to draw cards on
 *    x, y    Where you'd like them
 *    cd        Card to be drawn
 *    mode    Way you want it drawn
 *
 * Returns:
 *    True if card successfully drawn, False otherwise
 */
    {

    return cdtDrawExt(hdc, x, y, dxCard, dyCard, cd, mode, rgbBgnd);
    }


#ifdef COOLCARD

void SaveCorners(HDC hdc, long far *rgRGB, int x, int y, int dx, int dy)
    {
    if(dx != dxCard || dy != dyCard)
        return;
    
    // Upper Left
    rgRGB[0] = GetPixel(hdc, x, y);
    rgRGB[1] = GetPixel(hdc, x+1, y);
    rgRGB[2] = GetPixel(hdc, x, y+1);

    // Upper Right
    x += dx -1;
    rgRGB[3] = GetPixel(hdc, x, y);
    rgRGB[4] = GetPixel(hdc, x-1, y);
    rgRGB[5] = GetPixel(hdc, x, y+1);

    // Lower Right
    y += dy-1;
    rgRGB[6] = GetPixel(hdc, x, y);
    rgRGB[7] = GetPixel(hdc, x, y-1);
    rgRGB[8] = GetPixel(hdc, x-1, y);

    // Lower Left
    x -= dx-1;
    rgRGB[9] = GetPixel(hdc, x, y);
    rgRGB[10] = GetPixel(hdc, x+1, y);
    rgRGB[11] = GetPixel(hdc, x, y-1);

    }






BOOL FAR PASCAL cdtAnimate(HDC hdc, int cd, int x, int y, int ispr)
    {
    int iani;
    ANI *pani;
    SPR *pspr;
    HBITMAP hbm;
    HDC hdcMem;
    X xSrc;
    Y ySrc;

    if(ispr < 0)        
        return fFalse;
    Assert(hdc != NULL);
    for(iani = 0; iani < ianiMax; iani++)
        {
        if(cd == rgani[iani].cdBase)
            {
            pani = &rgani[iani];
            if(ispr < pani->isprMac)
                {
                pspr = &pani->rgspr[ispr];
                Assert(pspr->id != 0);
                if(pspr->id == cd)
                    {
                    xSrc = pspr->dx;
                    ySrc = pspr->dy;
                    }
                else
                    xSrc = ySrc = 0;

                hbm = LoadBitmap(hinstApp, MAKEINTRESOURCE(pspr->id));
                if(hbm == NULL)
                    return fFalse;

                hdcMem = CreateCompatibleDC(hdc);
                if(hdcMem == NULL)
                    {
                    DeleteObject(hbm);
                    return fFalse;
                    }

                if((hbm = SelectObject(hdcMem, hbm)) != NULL)
                    {
                    BitBlt(hdc, x+pspr->dx, y+pspr->dy, pani->dxspr, pani->dyspr, 
                        hdcMem, xSrc, ySrc, SRCCOPY);
                    DeleteObject(SelectObject(hdcMem, hbm));
                    }
                DeleteDC(hdcMem);
                return fTrue;
                }
            }
        }
    return fFalse;
    }



void RestoreCorners(HDC hdc, long far *rgRGB, int x, int y, int dx, int dy)
    {
    if(dx != dxCard || dy != dyCard)
        return;

    // Upper Left
    SetPixel(hdc, x, y, rgRGB[0]);
    SetPixel(hdc, x+1, y, rgRGB[1]);
    SetPixel(hdc, x, y+1, rgRGB[2]);

    // Upper Right
    x += dx-1;
    SetPixel(hdc, x, y, rgRGB[3]);
    SetPixel(hdc, x-1, y, rgRGB[4]);
    SetPixel(hdc, x, y+1, rgRGB[5]);

    // Lower Right
    y += dy-1;
    SetPixel(hdc, x, y, rgRGB[6]);
    SetPixel(hdc, x, y-1, rgRGB[7]);
    SetPixel(hdc, x-1, y, rgRGB[8]);

    // Lower Left
    x -= dx-1;
    SetPixel(hdc, x, y, rgRGB[9]);
    SetPixel(hdc, x+1, y, rgRGB[10]);
    SetPixel(hdc, x, y-1, rgRGB[11]);
    }
#endif




/* loads global bitmap hbmBack */
BOOL FLoadBack(int idbackNew)
    {
    extern HBITMAP hbmBack;
    extern int idback;
    char szPath[64];
    int fh;
    char *pch;

    Assert(FInRange(idbackNew, IDFACEDOWNFIRST, IDFACEDOWNLAST));

    if(idback != idbackNew)
        {
        MyDeleteHbm(hbmBack);
        if((hbmBack = LoadBitmap(hinstApp, MAKEINTRESOURCE(idbackNew))) != NULL)
            idback = idbackNew;
        else
            idback = NULL;
        }
    return idback != NULL;
    }



static HBITMAP HbmFromCd(int cd)
    {
    static int    iNext = 0;
    int            icd;

    if (hbmCard[cd] == NULL)
        {
        if (cLoaded >= CLOADMAX)
            {
            for (; hbmCard[iNext] == NULL;
                iNext = (iNext == 51) ? 0 : iNext + 1);
            DeleteObject( hbmCard[iNext]);
            hbmCard[iNext] = NULL;
            cLoaded--;
            }

        icd = RaFromCd(cd) % 13 + SuFromCd(cd) * 13;
        while ((hbmCard[cd]=LoadBitmap(hinstApp,MAKEINTRESOURCE(icd+1)))==NULL)
            {
            if (cLoaded == 0)
                return NULL;
            else
                {
                for (; hbmCard[iNext] == NULL;
                    iNext = (iNext == 51) ? 0 : iNext + 1);
                DeleteObject( hbmCard[iNext]);
                hbmCard[iNext] = NULL;
                cLoaded--;
                }
            }
        cLoaded++;
        }
    return hbmCard[cd];
    }


void MyDeleteHbm(HBITMAP hbm)    
    {
    if(hbm != NULL)
        DeleteObject(hbm);
    }

void FAR PASCAL cdtTerm()
/*
 * Free up space if it's time to do so.
 *
 * Parameters:
 *    none
 *
 * Returns:
 *    nothing
 */
    {
    int    i;
#ifdef DLL
    if (--cInits > 0) return;
#endif
   for (i = 0; i < 52; i++)
        MyDeleteHbm(hbmCard[i]);
    MyDeleteHbm(hbmGhost);
    MyDeleteHbm(hbmBack);
    MyDeleteHbm(hbmDeckX);
    MyDeleteHbm(hbmDeckO);
    }
