typedef struct
  {
  HFC hfcCurrent;
  HANDLE hchCurrent;
  } TE, FAR * QTE;

HTE HteNew(QDE);
QCH QchNextHte(QDE, HTE);
void DestroyHte(QDE, HTE);
