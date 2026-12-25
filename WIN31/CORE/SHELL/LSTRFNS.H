#define OFFSET(x) ((PSTR)(LOWORD((DWORD)(x))))

LPSTR FAR PASCAL StrChr(LPSTR lpStart, WORD wMatch);
LPSTR FAR PASCAL StrRChr(LPSTR lpStart, LPSTR lpEnd, WORD wMatch);
LPSTR FAR PASCAL StrChrI(LPSTR lpStart, WORD wMatch);
LPSTR FAR PASCAL StrRChrI(LPSTR lpStart, LPSTR lpEnd, WORD wMatch);
short FAR PASCAL StrCmpN(LPSTR lpStr1, LPSTR lpStr2, short nChar);
short FAR PASCAL StrCmpNI(LPSTR lpStr1, LPSTR lpStr2, short nChar);
short FAR PASCAL StrCpyN(LPSTR lpDest, LPSTR lpSource, short nBufSize);
short FAR PASCAL StrNCmp(LPSTR lpStr1, LPSTR lpStr2, short nChar);
short FAR PASCAL StrNCmpI(LPSTR lpStr1, LPSTR lpStr2, short nChar);
short FAR PASCAL StrNCpy(LPSTR lpDest, LPSTR lpSource, short nChar);
LPSTR FAR PASCAL StrStr(LPSTR lpFirst, LPSTR lpSrch);
LPSTR FAR PASCAL StrRStr(LPSTR lpSource, LPSTR lpLast, LPSTR lpSrch);
LPSTR FAR PASCAL StrStrI(LPSTR lpFirst, LPSTR lpSrch);
LPSTR FAR PASCAL StrRStrI(LPSTR lpSource, LPSTR lpLast, LPSTR lpSrch);
short FAR PASCAL StrCSpn(LPSTR lpStr, LPSTR lpSet);
short FAR PASCAL StrCSpnI(LPSTR lpStr, LPSTR lpSet);

