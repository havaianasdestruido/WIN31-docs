//---------------------------------------------------------------------------//
// Filename:	setup.c               
//									    
// These are the routines needed for setup and error checking.
//	   
// Created: 7/2/90 t-davema
// Compiler: Microsoft C5.1
//	
//---------------------------------------------------------------------------//

#include "cvt.h"


extern PHASH pheHashTab [];

char szError [ERROR_LINE];




//---------------------------------------------------------------------------//
// Setup: This function sets variables and anything else that needs to 
//		be done at startup time.
//		Return: TRUE - Everything Worked Fine.  FALSE - Error in setup.
//---------------------------------------------------------------------------//

BOOL Setup ()
{
	static	BINDATA		bdData;
	static	GLBLFLAG 	gfOpts;
	int		ipheT;

	vpgfOpts = &gfOpts;
	vpbdSrc = &bdData;
	vpbdDest = &bdData;
	vpbdDefault = &bdData;

	for (ipheT = 0; ipheT < HASH_TAB_SIZE; ipheT++)
		pheHashTab [ipheT] = NULL;

	memset (vpgfOpts, 0, sizeof (GLBLFLAG));

	MakeHashEntry ("MarkPosition", HF_COMMAND, 0, NULL, NULL, MarkPosition);
	MakeHashEntry ("WriteStruct", HF_COMMAND, 0, NULL, NULL, WriteStruct);
	MakeHashEntry ("SetValue", HF_COMMAND, 0, NULL, NULL, SetValue);
	MakeHashEntry ("ReplaceStruct", HF_COMMAND, 0, NULL, NULL, ReplaceStruct);
	MakeHashEntry ("AssignElement", HF_COMMAND, 0, NULL, NULL, AssignElement);
	MakeHashEntry ("SetSourceBuffer", HF_COMMAND, 0, NULL, NULL,
			SetSourceBuffer);
	MakeHashEntry ("SetDestBuffer", HF_COMMAND, 0, NULL, NULL, SetDestBuffer);
	MakeHashEntry ("AllocNewBinary", HF_COMMAND, 0, NULL, NULL,
			AllocNewBinary);
	MakeHashEntry ("LoadDataFile", HF_COMMAND, 0, NULL, NULL,
			LoadDataFile);
	MakeHashEntry ("WriteData", HF_COMMAND, 0, NULL, NULL, WriteData);
	MakeHashEntry ("FlushData", HF_COMMAND, 0, NULL, NULL, FlushData);
	MakeHashEntry ("WarnUser", HF_COMMAND, 0, NULL, NULL, WarnUser);

	MakeHashEntry ("char", 0, TF_CHAR, NULL, NULL, NULL);
	MakeHashEntry ("short", 0, TFF_IMPLY_INT | TFF_SHORT, NULL, NULL, NULL);
	MakeHashEntry ("int", 0, TF_INT, NULL, NULL,
			NULL);
	MakeHashEntry ("float", 0, TF_FLOAT, NULL, NULL, NULL);
	MakeHashEntry ("double", 0, TF_DOUBLE, NULL, NULL, NULL);
	MakeHashEntry ("struct", 0, TF_STRUCTURE, NULL, NULL, NULL);
	MakeHashEntry ("union", 0, TF_UNION, NULL, NULL, NULL);
	MakeHashEntry ("*", 0, TFF_POINTER, NULL, NULL,
			NULL);
	MakeHashEntry ("near", 0, TFF_SHORT, NULL, NULL, NULL);
	MakeHashEntry ("far", 0, TFF_LONG, NULL, NULL, NULL);
	MakeHashEntry ("huge", 0, TFF_LONG, NULL, NULL, NULL);
	MakeHashEntry ("unsigned", 0, TFF_IMPLY_INT | TFF_UNSIGNED, NULL, NULL,
			NULL);
	MakeHashEntry ("long", 0, TFF_IMPLY_INT | TFF_LONG, NULL, NULL, NULL);
	MakeHashEntry ("const", 0, TFF_IMPLY_INT, NULL, NULL, NULL);
	MakeHashEntry ("volatile", 0, TFF_IMPLY_INT, NULL, NULL, NULL);
	MakeHashEntry ("signed", 0, TFF_IMPLY_INT, NULL, NULL, NULL);
	MakeHashEntry ("void", 0, 0, NULL, NULL, NULL);
	MakeHashEntry ("enum", 0, TF_INT, NULL, NULL, NULL);

	return (TRUE);
}




extern int		_wLineNum;
extern char		_szFileName [];

//---------------------------------------------------------------------------//
// ErrorMsg: This function handles all standard errors.  It writes a message
//		to the screen and displays the current file and line number.
//---------------------------------------------------------------------------//

void ErrorMsg (sz, f)
char *sz;			// String to write.
BYTE f;				// FATAL or NON_FATAL.
{
	fprintf (stderr, "Error: %s\n", sz);
	fprintf (stderr, "line: (%d)   file: [%s]\n\n", _wLineNum+1, _szFileName);
	if (f == FATAL)
		{
		fprintf (stderr, "FATAL: Cannot Continue.\n");
		exit (1);
		}
}
