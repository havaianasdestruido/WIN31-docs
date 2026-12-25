/*----------------------------------------------------------------------------+
 | frwin.c                                                                    |
 |                                                                            |
 | 1990/02/14  kevynct                                                        |
 |                                                                            |
 | These are the procedures which layout and display embedded window objects. |
 | An embedded window is defined by a rectangle size, a module name, a class  |
 | name, and data.                                                            |
 |                                                                            |
 | The module and class names are descriptions of where to get the code which |
 | handles the maintainance of the window.  Exactly how these are implemented |
 | is platform-specific.                                                      |
 +----------------------------------------------------------------------------*/
#include "frstuff.h"

#if 0
#define dxDefault  200
#define dyDefault  200
#endif

void LayoutWindow(qde, qfcm, qbObj, qolr)
QDE qde;
QFCM qfcm;
QB qbObj;
QOLR qolr;
{
  INT ifr;
  PT  ptSize;
  QFR qfr;
  QMWIN qmwin;
  MOBJ mobj;
#if 0
  INT dx;
  INT dy;
#endif
  QCH qszModuleName;
  QCH qszClassName;
  QCH qszData;

#if 0
  if (qfcm->fExport)
    {
    qolr->ifrMax = qolr->ifrFirst;
    qolr->objrgMax = qolr->objrgFirst;
    return;
    }
#endif

  ifr = qolr->ifrFirst;
  ////////////////////
  /// !!!!!!!! structures in HC and objects.h should be the same!!!!!!! //
  // REVIEW: error checking!!

  qmwin = (QMWIN)(qbObj + CbUnpackMOBJ((QMOBJ)&mobj, qbObj));

  qfr = (QFR) QFooInMR((QMR)&qde->mrFr, sizeof(FR), ifr);
  qfr->bType = bFrTypeWindow;
  qfr->rgf.fHot = fFalse;
  qfr->rgf.fWithLine = fTrue;    // REVIEW:  should this be true?
  qfr->xPos = qfr->yPos = 0;

#if 0
  // Currently, if the window size is given as 0,0
  // we switch it to be the default size.

  dx = qmwin->dx;
  dy = qmwin->dy;
  if (!dx && !dy)
    {
    dx = dxDefault;
    dy = dyDefault;
    }
#endif

  {
  ///////////////////////////////////////////////////////////////////////
  // This section will have to change soon. Currently, I have to parse a
  // string of the form {a*,b*,c*}.  This should really be {a*\0b*\0c*\0}
  // A Most Gross Hack indeed: replace commas with nulls.

  LONG lcb = lstrlen(qmwin->szData);
  GH   gh;
  QCH  qch;

  gh = GhAlloc(0, lcb + 1);
  qch = (QCH) QLockGh(gh);
  QvCopy(qch, qmwin->szData, lcb + 1);
  qszModuleName = qszClassName = qch;

  while (*qszClassName != ',' && *qszClassName != '\0')
    ++qszClassName;
  if (*qszClassName != '\0')
    *qszClassName++ = '\0';
  while (*qszClassName == ' ')
    ++qszClassName;
  qszData = qszClassName;
  while (*qszData != ',' && *qszData != '\0')
    ++qszData;
  if (*qszData != '\0')
    *qszData++ = '\0';
  while (*qszData == ' ')
    ++qszData;

  qfr->u.frw.hiw = HiwCreate(qde, qszModuleName, qszClassName, qszData);

  UnlockGh(gh);
  FreeGh(gh);
  //////////////////////////////////////////////////////////////////////
  }

  ptSize = PtSizeHiw( qde, qfr->u.frw.hiw );
  qfr->yAscent = ptSize.y;
  qfr->dxSize = ptSize.x;
  qfr->dySize = ptSize.y;
  qfr->lHotID = ++(qde->lHotID);
  qfr->libHotBinding = libHotNil;
  /* The entire window gets one region */
  if (qolr->objrgFront != objrgNil)
    {
    qfr->objrgFront = qolr->objrgFront;
    qolr->objrgFront = objrgNil;
    }
  else
    qfr->objrgFront = qolr->objrgFirst;

  qfr->objrgFirst = qolr->objrgFirst;
  qfr->objrgLast = qolr->objrgFirst;
  qolr->objrgMax = qolr->objrgFirst + 1;
  AppendMR((QMR)&qde->mrFr, sizeof(FR));
  ifr++;
  qolr->ifrMax = ifr;
}

void DrawWindowFrame(qde, qfr, pt)
QDE qde;
QFR qfr;
PT pt;
{
  pt.x += qfr->xPos;
  pt.y += qfr->yPos;
  DisplayHiwPt( qde, qfr->u.frw.hiw, pt);
}

void DiscardWindowFrame(qde, qfr)
QDE qde;
QFR qfr;
{
  Assert(qfr->bType == bFrTypeWindow);
  DestroyHiw(qde, &(qfr->u.frw.hiw));
}

/***************************************************************************
 *
 -  Name:         GhGetWindowData
 -
 *  Purpose:      Retrieves some data from the embedded window, suitable
 *                for copying to the clipboard.
 *
 *  Arguments:    qde   The target display environment
 *                qfr   The window frame.
 *
 *  Returns:      A global handle to the ascii string, or NULL.  Caller
 *                is responsible for releasing memory.
 *
 *  Globals Used: none.
 *
 *  +++
 *
 *  Notes:        Currently, only ascii text is supported to clipboard.
 *                This function will have to do more later, I suppose.
 *
 ***************************************************************************/
GH GhGetWindowData( QDE qde, QFR qfr )
  {
  return GhGetHiwData( qde, qfr->u.frw.hiw );
  }
