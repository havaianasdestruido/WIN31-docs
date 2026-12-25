/**[f******************************************************************
 * fntutils.h - 
 *
 * Copyright (C) 1988 Aldus Corporation.  All rights reserved.
 * Company confidential.
 *
 **f]*****************************************************************/


HANDLE FAR PASCAL InitWinSF(LPSTR);
int FAR PASCAL NextWinSF(HANDLE, LPSTR, WORD);
int FAR PASCAL EndWinSF(HANDLE);
int FAR PASCAL NextWinCart(HANDLE, LPSTR, WORD);
int FAR PASCAL GetCartName(LPSTR,LPSTR, WORD);
WORD FAR PASCAL CountKeyNames(HANDLE);

