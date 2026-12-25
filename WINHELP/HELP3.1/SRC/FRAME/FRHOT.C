#include "frstuff.h"

void RegisterHotspots(qde, ifcm, fFirst)
QDE qde;
IFCM ifcm;
INT fFirst;
{
  INT imhi, imhiNew, ifr;
  QFR qfr;
  QFCM qfcm;


  if (fFirst)
    imhiNew = iFooNil;
  else
    imhiNew = IFooLastMRD(((QMRD)&qde->mrdHot));
  qfcm = (QFCM)QFooInMRD(((QMRD)&qde->mrdFCM), sizeof(FCM), ifcm);
  qfcm->imhiFirst = qfcm->imhiLast = iFooNil;
  AccessMRD(((QMRD)&qde->mrdHot));
  qfr = QLockGh(qfcm->hfr);
  for (ifr = 0; ifr < qfcm->cfr; ifr++, qfr++)
    {
    if (qfr->rgf.fHot)
      {
      QMRD qmrd;

      imhi = IFooFirstMRD(((QMRD)&qde->mrdHot));

      while ( 1 )
        {
        if ( imhi == iFooNil ) break;
        
        if ( ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi))->lHotID == qfr->lHotID )
          break;

        qmrd = ((QMRD)&qde->mrdHot);
        imhi = IFooNextMRD(qmrd, sizeof(MHI), imhi);
        }

      if (imhi == iFooNil)
        {
        imhiNew = IFooInsertFooMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhiNew);
        ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhiNew))->ifcm = ifcm;
        ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhiNew))->lHotID = qfr->lHotID;
        ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhiNew))->ifrFirst = ifr;
        ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhiNew))->ifrLast = ifr;
        if (qfcm->imhiFirst == iFooNil)
          qfcm->imhiFirst = imhiNew;
        qfcm->imhiLast = imhiNew;
        }
      else
        ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi))->ifrLast = ifr;
      }
    }
  UnlockGh(qfcm->hfr);
  DeAccessMRD(((QMRD)&qde->mrdHot));
}


void ReleaseHotspots(qde, ifcm)
QDE qde;
IFCM ifcm;
{
  QFCM qfcm;
  INT imhi, imhiNext;

  qfcm = (QFCM)QFooInMRD(((QMRD)&qde->mrdFCM), sizeof(FCM), ifcm);
  if (qfcm->imhiFirst != iFooNil)
    {
    AccessMRD(((QMRD)&qde->mrdHot));
    if (qde->imhiSelected != iFooNil
      && ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI),
      qde->imhiSelected))->ifcm == ifcm)
        qde->imhiSelected = iFooNil;
    for (imhi = qfcm->imhiFirst; imhi != iFooNil; imhi = imhiNext)
      {
      imhiNext = IFooNextMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi);
      DeleteFooMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi);
      if (imhi == qfcm->imhiLast)
        break;
      }
    DeAccessMRD(((QMRD)&qde->mrdHot));
    }
}

/* Returns TRUE if a hotspot is left hilited, FALSE otherwise.  */
/* FALSE implies either there are no hotspots or we moved onto the
 * magic EOL hotspot (invisible).
 */
BOOL FHiliteNextHotspot(qde, fNext)
QDE qde;
INT fNext;
{
  INT imhiNew;

  Assert(qde->wLayoutMagic == wLayMagicValue);
  if (qde->rct.top >= qde->rct.bottom)
    return fFalse;
  AccessMRD(((QMRD)&qde->mrdFCM));
  AccessMRD(((QMRD)&qde->mrdHot));
  imhiNew = qde->imhiSelected;
  if (fNext)
    {
    imhiNew = IFooNextMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhiNew);
    if (imhiNew == qde->imhiSelected)
      imhiNew = iFooNil;
    else
    while (imhiNew != iFooNil && imhiNew != qde->imhiSelected
     && !FHotspotVisible(qde, imhiNew))
      {
      imhiNew = IFooNextMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhiNew);
      }
    }
  else
    {
    imhiNew = IFooPrevMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhiNew);
    if (imhiNew == qde->imhiSelected)
      imhiNew = iFooNil;
    else
    while (imhiNew != iFooNil && imhiNew != qde->imhiSelected
     && !FHotspotVisible(qde, imhiNew))
      {
      imhiNew = IFooPrevMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhiNew);
      }
    }
  if (!FHotspotVisible(qde, imhiNew))
    imhiNew = iFooNil;
  
  DeAccessMRD(((QMRD)&qde->mrdHot));
  FSelectHotspot(qde, imhiNew);
  DeAccessMRD(((QMRD)&qde->mrdFCM));
  return imhiNew != iFooNil;
}


/*-------------------------------------------------------------------------
| RctLastHotpostHit(qde)                                                  |
|                                                                         |
| Purpose:  Returns the smallest hotspot which encloses the last hotspot  |
|           that the user hit.  It relies on cached data which will become|
|           stale after scrolling or jumping- it should only ever be      |
|           called immediately after a glossary button is pushed.         |
-------------------------------------------------------------------------*/
RCT RctLastHotspotHit(qde)
QDE qde;
{
  RCT rctReturn;
  MHI mhi;
  QFCM qfcm;
  INT ifr, dx, dy;
  QFR qfr;

  Assert(qde->wLayoutMagic == wLayMagicValue);
  rctReturn.top = rctReturn.left = 0x7fff;
  rctReturn.right = rctReturn.bottom = 0;
  /* REVIEW: (kevynct)
   * qde->imhiHit may be iFooNil if we are displaying a hit in
   * another file.
   */
  if (qde->rct.top >= qde->rct.bottom || qde->imhiHit == iFooNil)
    {
    rctReturn.top = rctReturn.left = 0;
    return(rctReturn);
    }
  AccessMRD(((QMRD)&qde->mrdFCM));
  qde->wStyleDraw = wStyleNil;

  Assert(qde->imhiHit != iFooNil);
  AccessMRD(((QMRD)&qde->mrdHot));
  mhi = *((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), qde->imhiHit));
  qfcm = (QFCM)QFooInMRD(((QMRD)&qde->mrdFCM), sizeof(FCM), mhi.ifcm);
  dx = qde->rct.left + qfcm->xPos - qde->xScrolled;
  dy = qde->rct.top + qfcm->yPos;
  qfr = (QFR)QLockGh(qfcm->hfr) + mhi.ifrFirst;
  for (ifr = mhi.ifrFirst; ifr <= mhi.ifrLast; ifr++, qfr++)
    {
    if (qfr->rgf.fHot && qfr->lHotID == mhi.lHotID)
      {
      rctReturn.top = MIN(dy + qfr->yPos, rctReturn.top);
      rctReturn.left = MIN(dx + qfr->xPos, rctReturn.left);
      rctReturn.bottom = MAX(dy + qfr->yPos + qfr->dySize, rctReturn.bottom);
      rctReturn.right = MAX(dx + qfr->xPos + qfr->dxSize, rctReturn.right);
      }
    }
  UnlockGh(qfcm->hfr);
  DeAccessMRD(((QMRD)&qde->mrdHot));
  DeAccessMRD(((QMRD)&qde->mrdFCM));
  return(rctReturn);
}

#ifdef DEADROUTINE
/* This routine not currently used. */
INT ImhiFromLHotID(qde, lHotID)
QDE qde;
ULONG lHotID;
{
  INT imhi;

  AccessMRD(((QMRD)&qde->mrdHot));
  for (imhi = IFooFirstMRD(((QMRD)&qde->mrdHot));
    imhi != iFooNil && ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot),
    sizeof(MHI), imhi))->lHotID != lHotID;
    imhi = IFooNextMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi))
      ;
  DeAccessMRD(((QMRD)&qde->mrdHot));
  return(imhi);
}
#endif  /* DEAD ROUTINE */

BOOL FHiliteVisibleHotspots(qde, fHiliteOn)
QDE  qde;
BOOL fHiliteOn;
  {
  INT imhi;

  if (fHiliteOn == qde->fHiliteHotspots)
    return fFalse;
  else
    qde->fHiliteHotspots = fHiliteOn;

  /* Releasing CTRL-TAB will also turn off a previously hilited hotspot. */
  if (!fHiliteOn)
    qde->imhiSelected = iFooNil;

  AccessMRD(((QMRD)&qde->mrdFCM));

  /* We do the un-hilighting in reverse order, in case some draw operations
   * are not commutative.
   */
  if (fHiliteOn)
    imhi = IFooFirstMRD(((QMRD)&qde->mrdHot));
  else
    imhi = IFooLastMRD(((QMRD)&qde->mrdHot));
  while (imhi != iFooNil)
    {
    if (FHotspotVisible(qde, imhi))
      {
      /* When turning off, DrawHotspot will only invert the
       * rect, not redraw it.
       */
      if (!fHiliteOn || imhi != qde->imhiSelected)
        DrawHotspot(qde, imhi);
      }
    if (fHiliteOn)
      imhi = IFooNextMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi);
    else
      imhi = IFooPrevMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi);
    }
  DeAccessMRD(((QMRD)&qde->mrdFCM));
  return fTrue;
  }

INT FSelectHotspot(qde, imhi)
QDE qde;
INT imhi;
{
  INT imhiT;

  INT ifr;
  QFR qfr;
  QFCM qfcm;

  if (imhi != iFooNil)
    {
    AccessMRD(((QMRD)&qde->mrdHot));
    AccessMRD(((QMRD)&qde->mrdFCM));
    qfcm = (QFCM)QFooInMRD(((QMRD)&qde->mrdFCM), sizeof(FCM),
      ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi))->ifcm);
    ifr = ((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi))->ifrFirst;
    qfr = (QFR)QLockGh(qfcm->hfr) + ifr;
    UnlockGh(qfcm->hfr);
    DeAccessMRD(((QMRD)&qde->mrdFCM));
    DeAccessMRD(((QMRD)&qde->mrdHot));
    }
  imhiT = qde->imhiSelected;
  qde->imhiSelected = imhi;
  DrawHotspot(qde, imhiT);
  DrawHotspot(qde, qde->imhiSelected);
  return(fTrue);
}


void HitHotspot(qde, imhi)
QDE qde;
INT imhi;
{
  MHI mhi;

  if (imhi == iFooNil)
    return;
  AccessMRD(((QMRD)&qde->mrdHot));
  mhi = *((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi));
  ClickFrame(qde, mhi.ifcm, mhi.ifrFirst);
  DeAccessMRD(((QMRD)&qde->mrdHot));
}


void VerifyHotspot(qde)
#ifdef SCROLL_TUNE
#pragma alloc_text(SCROLLER_TEXT, VerifyHotspot)
#endif
QDE qde;
{
  if (qde->imhiSelected == iFooNil)
    return;
  if (!FHotspotVisible(qde, qde->imhiSelected))
    qde->imhiSelected = iFooNil;
}


void DrawHotspot(qde, imhi)
QDE qde;
INT imhi;
{
  MHI mhi;
  INT ifr;
  QFR qfr;
  QFCM qfcm;
  PT pt;

  if (imhi == iFooNil)
    return;
  pt.x = qde->rct.left - qde->xScrolled;
  pt.y = qde->rct.top;
  AccessMRD(((QMRD)&qde->mrdHot));
  mhi = *((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi));
  qfcm = (QFCM)QFooInMRD(((QMRD)&qde->mrdFCM), sizeof(FCM), mhi.ifcm);
  qfr = (QFR)QLockGh(qfcm->hfr) + mhi.ifrFirst;
  for (ifr = mhi.ifrFirst; ifr <= mhi.ifrLast; ifr++, qfr++)
    {
    if (qfr->rgf.fHot && qfr->lHotID == mhi.lHotID)
      {
      DrawIfcm(qde, mhi.ifcm, pt, qNil, ifr, ifr + 1, fTrue);
      }
    }
  UnlockGh(qfcm->hfr);
  DeAccessMRD(((QMRD)&qde->mrdHot));
}


INT FHotspotVisible(qde, imhi)
QDE qde;
INT imhi;
{
  MHI mhi;
  QFCM qfcm;
  INT ifr, y, x;
  QFR qfr;
  INT fReturn = fFalse;

  if (imhi == iFooNil)
    return(fFalse);
  AccessMRD(((QMRD)&qde->mrdHot));
  mhi = *((QMHI)QFooInMRD(((QMRD)&qde->mrdHot), sizeof(MHI), imhi));
  qfcm = (QFCM)QFooInMRD(((QMRD)&qde->mrdFCM), sizeof(FCM), mhi.ifcm);
  x = qde->rct.left - qde->xScrolled + qfcm->xPos;
  y = qde->rct.top + qfcm->yPos;
  qfr = (QFR)QLockGh(qfcm->hfr) + mhi.ifrFirst;
  for (ifr = mhi.ifrFirst; ifr <= mhi.ifrLast; ifr++, qfr++)
    {
    if (qfr->rgf.fHot && qfr->lHotID == mhi.lHotID)
      {
      if (y + qfr->yPos + qfr->dySize > 0 && y + qfr->yPos < qde->rct.bottom
        && x + qfr->xPos + qfr->dxSize > 0 && x + qfr->xPos < qde->rct.right)
        fReturn = fTrue;
      }
    }
  UnlockGh(qfcm->hfr);
  DeAccessMRD(((QMRD)&qde->mrdHot));
  return(fReturn);
}
