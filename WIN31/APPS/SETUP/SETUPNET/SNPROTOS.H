
/* From SNWBCFG.C  */
extern WORD FAR PASCAL fnWinballParmDlg(LPSTR, LPSTR, LPSTR, HWND, HANDLE);
extern WORD FAR PASCAL fnWinballWriteParms(LPSTR, LPSTR, LPSTR, LPSTR);

/* From SNUTIL.C   */
extern WORD FAR cdecl fnGetProfileAndTok(	LPSTR, LPSTR, LPSTR, WORD,
											LPSTR FAR *, WORD, LPSTR);
extern WORD FAR cdecl fnDosCopy(			LPSTR, LPSTR);
extern WORD FAR cdecl fnGetSectionAndTok(	LPSTR, LPSTR, WORD, LPSTR FAR *,
											WORD, LPSTR);
extern VOID FAR cdecl fnErrorMsg(			HWND, WORD);

/* From SNMODIFY.C */
extern WORD FAR cdecl fnWinballFileMods(	WORD, LPSTR, LPSTR);

/* From SNCOPY.C   */
extern WORD FAR cdecl fnWinballFileCopy(	WORD, WORD, LPSTR, LPSTR);

/* From SNINIED.C  */
extern WORD FAR cdecl fnStart386Edit(LPSTR);
extern WORD FAR cdecl fnEnd386Edit(LPSTR);
extern WORD FAR cdecl fnRemove386Edit(LPSTR);
extern WORD FAR cdecl fnAdd386Edit(LPSTR);
