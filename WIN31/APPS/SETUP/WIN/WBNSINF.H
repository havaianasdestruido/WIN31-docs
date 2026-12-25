extern LPSTR	lpConfigBuff;
extern LPSTR	lpAutoBuff;
extern BOOL		gbSysMod;
extern BOOL		gbAutoMod;


typedef struct {
   LPSTR FAR *	lplpConfigBuff;
   LPSTR FAR *	lplpAutoBuff;
   LPSTR FAR *	lplpCurrentBuff;
   BOOL FAR *	lpgbSysMod;
   BOOL FAR *	lpgbAutoMod;
   HWND			hWnd;
   LPSTR		lpszSource;
   LPSTR		lpszDest;
   //Other to be added as necessary
} NETSETUPINFO,FAR *FPNETSETUPINFO;
