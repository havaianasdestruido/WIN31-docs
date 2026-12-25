/*
** args.h - Globals and prototypes for args.c.
**
** Author:  DavidDi
*/


// Constants
/////////////

// CheckArguments() return values:

#define nORIGINAL_ARGS_OK        0     // original command line acceptable
#define nASKED_FOR_DEST_ONLY     1     // no destination specified
#define nASKED_FOR_SRC_AND_DEST  2     // no source or destination specified

#define chPSP_CMD_LINE_END       (0x0d)   // PSP command line terminator

// aborted ReadString() return value:
#define	nRS_ABORT               (-1)


// Globals
///////////

extern BOOL bDoRename,        // flag for performing compressed file renaming
            bDisplayHelp,     // flag for displaying help information
            bTargetIsDir;     // flag telling whether or not files are being
                              // compressed to a directory

extern int nNumFileSpecs,     // number of non-switch command-line arguments
           iLastSourceArg;    // index of last source argument that shoud be
                              // used

#ifdef COMPRESS
extern BYTE byteAlgorithm;    // compression / expansion algorithm to use
#endif


// Prototypes
//////////////

extern BOOL ParseArguments(int argc, char ARG_PTR *argv[], int *piTarget);
extern int CheckArguments(char szSource[], int nSourceLength, char szDest[],
                          int nDestLength);
extern int GetNextFileArg(char ARG_PTR *argv[]);

