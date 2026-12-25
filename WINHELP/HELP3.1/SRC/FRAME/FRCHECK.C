#ifdef DOS
#define COMPRESS
#endif

#define H_DE
#define H_ASSERT
#define H_OBJECTS
#define H_FRCONV
#define H_FRCHECK
#include <help.h>


INT FVerifyQMOPG(qmopg)
QMOPG qmopg;
{
/*----------------------------------------------------------------------------*\
* Reference to quiet the compiler
\*----------------------------------------------------------------------------*/
  qmopg;

#ifdef MAGIC
  Assert(qmopg->bMagic == bMagicMOPG);
#endif
  Assert(qmopg->libText >= 0);
  Assert(!qmopg->fStyle);
  Assert(!qmopg->fMoreFlags);
  Assert(qmopg->wJustify >= 0 && qmopg->wJustify <= wJustifyMost);
  Assert(qmopg->ySpaceOver >= 0);
  Assert(qmopg->ySpaceUnder >= 0);
  Assert(qmopg->yLineSpacing >= -10000 && qmopg->yLineSpacing < 10000);
  Assert(qmopg->xRightIndent >= 0);
  Assert(qmopg->xFirstIndent >= -10000 && qmopg->xFirstIndent < 10000);
  Assert(qmopg->xTabSpacing >= 0 && qmopg->xTabSpacing < 10000);
  Assert(qmopg->cTabs >= 0 && qmopg->cTabs <= cxTabsMax);
  return(fTrue);
}

INT FVerifyQMSBS(qde, qmsbs)
QDE qde;
QMSBS qmsbs;
{
  QMCOL qmcol;
  INT imcol;
  QI qwChild;
  QB qbObjChild;
  MOBJ mobj;
  MOPG mopg;
#ifdef MAGIC
  Assert(qmsbs->bMagic == bMagicMSBS);
#endif
  Assert(qmsbs->bcCol < cColumnMax);

  qmcol = (QMCOL) ((QB)qmsbs + sizeof(MSBS));
  for (imcol = 0; imcol < (INT) qmsbs->bcCol; imcol++, qmcol++)
    {
    Assert(qmcol->xWidthColumn > 0 && qmcol->xWidthColumn < 10000);
    Assert(qmcol->xWidthSpace < 10000);
    }

  qwChild = (QI)qmcol;
  while (*qwChild != iColumnNil)
    {
    Assert(*qwChild >= 0 && *qwChild < (INT) qmsbs->bcCol);
    qbObjChild = (QB) (++qwChild);
    qbObjChild += CbUnpackMOBJ((QMOBJ)&mobj, qbObjChild);
#ifdef MAGIC
    Assert(mobj.bMagic == bMagicMOBJ);
#endif
    if (mobj.bType == bTypeParaGroup)
      {
      CbUnpackMOPG(qde, (QMOPG)&mopg, qbObjChild);
      Assert(FVerifyQMOPG((QMOPG)&mopg));
      }
    qwChild = (QI) ((QB)qbObjChild + mobj.lcbSize);
    }
  return(fTrue);
}
