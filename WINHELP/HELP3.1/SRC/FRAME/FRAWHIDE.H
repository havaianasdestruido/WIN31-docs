
typedef struct tagSMP
  {
  PA  pa;
  COBJRG cobjrg;
  } SMP, FAR *QSMP;

#define OBJRGFromSMP(qsmp, qfcm) (OBJRGFromPA((qsmp)->pa, (qfcm)->cobjrgP))
#define COBJRGFromSMP(qsmp)  ((qsmp)->cobjrg)

RC RcInitMatchInFCM(QDE, QFCM, QSMP);
RC RcNextMatchInFCM(QDE, QFCM, QSMP);
void FiniMatchInFCM(QDE, QFCM);
RC RcSetMatchList(QDE, HWND);
RC RcResetMatchManager(QDE);
