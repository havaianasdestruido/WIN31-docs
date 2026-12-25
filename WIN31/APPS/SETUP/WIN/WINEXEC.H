/*----------------------------------------------------------------------------*\
|   WinExec(lpzFile, wShow, lpzCmdLine) 				       |
|									       |
|   Description:                                                               |
|	Exec a windows app.						       |
|									       |
|   Arguments:								       |
|	lpzFile 	far pointer to exe file name			       |
|	wShow		specifies how the window is initially displayed        |
|	lpzCmdLine	far pointer to null-terminated command line	       |
|                                                                              |
|   Returns:                                                                   |
|	hModule if successful, NULL otherwise.				       |
|									       |
\*----------------------------------------------------------------------------*/
HANDLE FAR PASCAL WinExec (LPSTR, WORD, LPSTR);
