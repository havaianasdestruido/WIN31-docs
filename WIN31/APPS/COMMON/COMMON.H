/* include file for common routines */

int PASCAL far DlgOpen(HANDLE, HWND, int, int, int, int, int,
                char *, int, char *, POFSTRUCT, int *);

BOOL PASCAL far DlgCheckFileName(char *);
void PASCAL far DlgCheckOkEnable(HWND, int, unsigned);
int PASCAL far GetPrinterDC(VOID);
VOID PASCAL far DlgInitSaveAs(HWND, int, int, int, POFSTRUCT);
char * PASCAL far PFileInPath(char *);
