//---------------------------------------------------------------------------//
//
// Local subroutines defined in this segment are:
//
//  in action.c
//  ------------
	void BinTextAction (FILE *, char *, PHASH, PHASH, int, int);
	BOOL TextBinAction (FILE *, FILE *, char *, PHASH, int, char *, BYTE);
	void OutputOCD ();
	void OutputNullList ();
	void OutputCountList ();

//  in command.c
//  ------------
	BOOL MarkPosition (FILE *, char *, char *, char *);
	BOOL WriteStruct (FILE *, char *, char *, char *);
	BOOL ReplaceStruct (FILE *, char *, char *, char *);
	BOOL AssignElement (FILE *, char *, char *, char *);
	BOOL SetValue (FILE *, char *, char *, char *);
	BOOL LoadDataFile (FILE *, char *, char *, char *);
	BOOL AllocNewBinary (FILE *, char *, char *, char *);
	BOOL SetDestBuffer (FILE *, char *, char *, char *);
	BOOL SetSourceBuffer (FILE *, char *, char *, char *);
	BOOL WriteData (FILE *, char *, char *, char *);
	BOOL FlushData (FILE *, char *, char *, char *);
	BOOL WarnUser (FILE *, char *, char *, char *);
	BYTE AESetup (PSTRUCT_CT, char *, int *);
	int AEGetOffset (PSTRUCT_CT, int);
	BYTE AEIncCount (PSTRUCT_CT, int);
	void CopyValue (void *, void *, BYTE, BYTE);

//  in cvt.c
//  --------

	BOOL BinToText (char *, char *, char *);
	void ExecuteNest (FILE *, FILE *, BYTE);
	void ExecuteCommand (FILE *, PHASH);

//  in control.c
//  ------------
	BOOL ReadControlFile (char *);
	void CheckArgs (FILE *, char *);
	void CheckVariable (FILE *, char *);
	void CheckDefine (FILE *, char *);
	void CheckFlags (FILE *, char *);
	void CheckAction (FILE *, char *);
	void CheckTypeDef (FILE *, char *);
	void CheckStruct (FILE *, char *);
	void CheckInclude (FILE *, char *);
	PHASH CheckControl (FILE *);

//  in hash.c
//  ------------
	PHASH MakeHashEntry (char *, BYTE, BYTE, char *, char *, void *);
	PHASH AllocateHash ();
	void SetHashValues (PHASH, char *, BYTE, BYTE, char *, char *, void *);
	PHASH GetHashEntry (char *);
	int CalcHash (char *);
	char *szReAlloc (void *, char *);
	char *szzReAlloc (void *, char *);
	void *MemoryManager (int);

//  in parse.c
//  ------------
	void ParseCommand (int, char **);
	void ParseEnvironment (char **);
	void ParseOption (char *);
	void Usage (char *);
	BOOL ReadIncludeFile (char *);
	void ParseDefine (FILE *);
	void ParseTypeDef (FILE *, BYTE);
	char *ParseStUn (FILE *, char *, BYTE, BYTE);
	char *ParseElement (FILE *, char *, char *, int, char *, char *);
	BOOL ValidEntry (char *);
	BYTE GetStUnName (char *, char *, char *);
	char *BackToComma (char *);
	char *FindName (char *);

//  in read.c
//  ------------
	void *ReadBinaryFile (char *);
	int FGrepString (FILE *, char *, char *, char *, char *);
	BOOL ReadTWord (FILE *, char *, int);
	char *ReadUnit (FILE *, char *, int, char *, char *, long *);
	BOOL PastComment (FILE *, int);
	void FPastBrace (FILE *, char, char);
	int ReadValue (void *, char *, BYTE);
	char *my_fgets (char *, int, FILE *);
	int my_fgetc (FILE *);
	int my_fputc (int, FILE *);
	FILE *my_fopen (char *, char *);

//  in setup.c
//  ------------
		BOOL Setup ();
		void ErrorMsg (char *, BYTE);

//  in support.c
//  ------------
	int SupportArray (PARRAY_CT, char *, PHASH *, BYTE);
	int SupportBitFields (PHASH);
	int GetElemOffset (char *, PHASH *, int, BYTE);
	char *GetDependVal (unsigned long, PHASH, BYTE);
	long GetValue (char *, int);
	int StSize (PHASH);
	int UnSize (PHASH);
	int	ElemSize (PHASH);
	int TypeSize (BYTE);
	PHASH TrueType (PHASH);
	BYTE GetTypeFlag (char *);
	int AlignOffset (int);
	char *PastBrace (char *, char, char, int *);
	char *NextArg (char *);
	void SzzCat (char *, char *);
	void SzzCpy (char *, char *);
	void SzzFromSz (char *);
	void SzFromSzzCpy (char *, char *);
	void SzFromSzzCat (char *, char *);
	int SzzLen (char *);
	int SzzArgs (char *);

//  in textbin.c
//  ------------
	BOOL TextToBin (char *, char *, char *);
	BOOL ReadSomeControl (char *);
	BOOL ReadText (FILE *, FILE *, char *, PACT_INFO);
	BOOL GetToNewLine ();

//  in write.c
//  ------------
	int WriteSt (FILE *, PHASH, int, PACT_INFO, BYTE);
	int	WriteUn (FILE *, PHASH, int, PACT_INFO, BYTE);
	int	WriteElem (FILE *, PHASH, int, int, PACT_INFO, BYTE);
	int	WriteLine (FILE *, char *, BYTE, int, PHASH, int, int, PACT_INFO,
			BYTE);
	int WriteOffset (FILE *);
	char *WriteValue (void *, BYTE);
	int MaxStLine (PHASH);
//	
//---------------------------------------------------------------------------//
