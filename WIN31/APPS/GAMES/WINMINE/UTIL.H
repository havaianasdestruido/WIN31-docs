/**********/
/* util.h */
/**********/

void InitConst(void);
void LoadSz(int, char *);
void ReportErr(int);
int  Rnd(int);

int  GetDlgInt(HWND, int, int, int);

void DoHelp(WORD, LONG);
void DoAbout(void);

void CheckEm(int, BOOL);
void SetMenuBar(int);
