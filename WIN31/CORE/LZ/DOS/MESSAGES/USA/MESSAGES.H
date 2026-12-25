/*
** messages.h - Messages displayed by LZA file compression / expansion
**              programs.
**
** These messages follow printf() formatting conventions.  This module is
** included twice - once for COMPRESS (COMPRESS defined) and once for EXPAND
** (COMPRESS not defined).
*/


// Constants
/////////////

/***************************** COMMON MESSAGES *****************************/

#define pszINSUFF_MEM         "Insufficient memory for buffers.\n"
#define pszNOT_A_DIR          "Destination is not a directory: %s.\n"
#define pszBAD_SWITCH         "Unrecognized switch -%c.\n"
#define pszNO_OPEN_INPUT      "Can't open input file: %s.\n"
#define pszNO_READ_INPUT      "Can't read from input file: %s.\n"
#define pszNO_OPEN_OUTPUT     "Can't open output file: %s.\n"
#define pszOUT_OF_SPACE       "Out of disk space writing output file: %s.\n"
#define pszNEWLINE            "\n"

#ifdef COMPRESS

/**************************** COMPRESS MESSAGES ****************************/

#define pszBANNER_TEXT \
"Microsoft (R) File Compression Utility  Version 2.00\n" \
"Copyright (C) Microsoft Corp. 1990-1992.  All rights reserved.\n\n"

#define pszINSTRUCTIONS \
"Compresses one or more files.\n" \
"\n" \
"COMPRESS [-r] Source Destination\n" \
"COMPRESS -r Source [Destination]\n" \
"\n" \
"  -r          Automatically rename compressed files.\n" \
"  Source      Source file specification. Source may be multiple file\n" \
"              specifications. Wildcards may be used.\n" \
"  Destination Destination file / path specification. Destination may be a\n" \
"              directory. If Source is multiple files and -r is not specified,\n" \
"              Destination must be a directory. Wildcards may not be used.\n"

#define pszGEN_FAILURE        "Compressing %s to %s failed.\n"
#define pszCOLLISION          "Cannot compress a file onto itself: %s.\n"
#define pszCOMPRESSING        "Compressing %s to %s.\n"

#define pszSOURCE_PROMPT1     "Enter the location and name of the source file to compress.\n" \
                              "(Example: C:\\WINDOWS\\HIMEM.SYS)\n\n"
#define pszSOURCE_PROMPT2     "Source file: "
#define pszDEST_PROMPT1       "Enter the location and/or name for the compressed file.\n" \
                              "(Example: A:\\HIMEM.SY_)\n\n"
#define pszDEST_PROMPT2       "Compressed file: "
#define pszDIR_DEST_PROMPT1   "Enter the location for the compressed files.\n" \
                              "(Example: A:\\)\n\n"
#define pszDIR_DEST_PROMPT2   "Destination: "

#define pszFILE_REPORT        "%s: %ld bytes compressed to %ld bytes, %d%% savings.\n"
#define pszEMPTY_FILE_REPORT  "%s: %ld bytes compressed to %ld bytes.\n"
#define pszTOTAL_REPORT       "\nTotal savings: %d files, %ld bytes compressed to %ld bytes, %d%% savings.\n"

#else // EXPAND

/***************************** EXPAND Messages *****************************/

#define pszBANNER_TEXT \
"Microsoft (R) File Expansion Utility  Version 2.00\n" \
"Copyright (C) Microsoft Corp 1990-1992.  All rights reserved.\n\n"

#define pszINSTRUCTIONS \
"Expands one or more compressed files.\n" \
"\n" \
"EXPAND [-r] Source Destination\n" \
"EXPAND -r Source [Destination]\n" \
"\n" \
"  -r          Automatically rename expanded files. Only valid for files\n" \
"              compressed with -r switch.\n" \
"  Source      Source file specification. Source may be multiple file\n" \
"              specifications. Wildcards may be used.\n" \
"  Destination Destination file / path specification. Destination may be a\n" \
"              directory. If Source is multiple files and -r is not specified,\n" \
"              Destination must be a directory. Wildcards may not be used.\n"

#define pszGEN_FAILURE        "Expanding %s to %s failed.\n"
#define pszCOLLISION          "Cannot expand a file onto itself: %s.\n"
#define pszEXPANDING          "Expanding %s to %s.\n"
#define pszCOPYING            "Copying %s to %s.\n"

#define pszSOURCE_PROMPT1     "Enter the location and name of the compressed file to expand.\n" \
                              "(Example: A:\\HIMEM.SY_)\n\n"
#define pszSOURCE_PROMPT2     "Compressed file: "
#define pszDEST_PROMPT1       "Enter the location and/or name for the expanded file.\n" \
                              "(Example: C:\\WINDOWS\\HIMEM.SYS)\n\n"
#define pszDEST_PROMPT2       "Expanded file: "
#define pszDIR_DEST_PROMPT1   "Enter the location for the expanded files.\n" \
                              "(Example: C:\\WINDOWS)\n\n"
#define pszDIR_DEST_PROMPT2   "Destination: "

#define pszFILE_REPORT        "%s: %ld bytes expanded to %ld bytes, %d%% increase.\n"
#define pszCOPY_REPORT        "%s: %ld bytes copied.\n"
#define pszEMPTY_FILE_REPORT  "%s: %ld bytes expanded to %ld bytes.\n"
#define pszTOTAL_REPORT       "\nTotal increase: %d files, %ld bytes expanded to %ld bytes, %d%% increase.\n"

#define pszFORMAT_ERROR       "Error in compressed input file format: %s.\n"
#define pszUNKNOWN_ALG        "Unrecognized compression scheme: %s.\n"

#endif

