#include <string.h>
#include <direct.h>
#include "support.h"

// Buffer length constants...
#define BUFFLEN      255

// return code constants...
#define LOOKUPFAILED -1

// DB sorting constants...
#define DISK 0
#define NAME 1

// Function Prototypes...
void ParseArgs(int, char *[]);
void VerifyArgs(void);
void StripDisksSection(char*);
int  ReadDatabase(void);
void CreateInfFile(FILE*, FILE*, int);
FILE * OpenOutputFile(char*);
FILE * OpenInputFile(char*);
void FillInFileSizes(void);
void SumFileSizesAndExamineDB();
int  BytesToClusters(long);
void ShowHeader(char);
void UpdateFileSizes(void);
void WriteNewDB(char *);
void BuildRecord(char *, int, char *);
void CreateBatchFile(void);
void SortDataBase(int);

int  fnSortDBbyDiskNumber(struct dbRecord*, struct dbRecord*);
int  fnSortDBbyName(struct dbRecord*, struct dbRecord*);

#ifdef DEBUG
void ShowDatabase(int);
#endif

