/*
** main.h - Constants and globals used in LZA file compression program.
**
** Author:  DavidDi
*/


// Constants
/////////////

#define EXIT_SUCCESS       0           // main() return codes
#define EXIT_FAILURE       1

#define FAIL               (-1)

#define chHELP_SWITCH      '?'         // help switch character
#define chRENAME_SWITCH    'R'         // rename switch character

#define nNUM_PROMPT_ARGS   (1 + 2)     // number of command line arguments
                                       // required when user must be prompted
                                       // to supply them (program name,
                                       // source file, and destination)

#define DEFAULT_ALG        ALG_FIRST   // compression algorithm to use if
                                       // none is specified

#define nMAX_ARG_LENGTH    260         // maximum acceptable argument length


// Globals
///////////
extern char ARG_PTR *pszInFileName,    // input file name
                    *pszOutFileName,   // output file name
                    *pszTargetName;    // target path name

