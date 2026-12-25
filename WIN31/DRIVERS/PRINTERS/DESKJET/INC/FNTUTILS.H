/**[f******************************************************************
 * fntutils.h - 
 *
 * Copyright (C) 1988,1989 Aldus Corporation.  All rights reserved.
 * Copyright (C) 1989 Aldus Corporation.
 * Company confidential.
 *
 **f]*****************************************************************/


HANDLE FAR PASCAL InitWinSF(LPSTR);
int FAR PASCAL NextWinSF(HANDLE, LPSTR, WORD);
int FAR PASCAL EndWinSF(HANDLE);
int FAR PASCAL NextWinCart(HANDLE, LPSTR, WORD);
int FAR PASCAL GetCartName(LPSTR,LPSTR, WORD);
WORD FAR PASCAL CountKeyNames(HANDLE);

