typedef struct tagLSM {
  IFCM ifcm;
  INT  ifrFirst;
  INT  ifrLast;
  RCT  rctFirst;
  RCT  rctLast;
  SMP  smp;
} LSM, FAR *QLSM;

void RegisterSearchHits(QDE, IFCM, QCH);
void ReleaseSearchHits(QDE, IFCM);
void DrawMatchesIfcm(QDE, IFCM, PT, QRCT, INT, INT, BOOL);
BOOL FSearchMatchVisible(QDE, QSMP);
BOOL FFindMatchRect(QDE, INT, OBJRG, QRCT);
