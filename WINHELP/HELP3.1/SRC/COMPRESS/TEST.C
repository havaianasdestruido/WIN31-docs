/* test.c
 *
 *    Code to test text compression.
 */


#define H_FS
#define H_ASSERT
#define H_COMPRESS
#define H_MAKEPHR
#include <help.h>

#include <stdio.h>
#define pfileNull  ((FILE *) 0)
#include <process.h>
#include <string.h>

#define cchBuf            256
#define szFileSys         "test.hlp"
#define szPhrases         "test.key"
#define szInputDefault    "test.txt"
#define szCompressed      "output.txt"
#define szDecompressed    "tmp.txt"


/* Function prototypes: */
VOID PrintUsage( void );
VOID CDECL main( INT, char ** );


VOID PrintUsage()
{
    printf( "Usage:  test [file].\n" );
}



VOID CDECL main( cArg, rgszArg )
INT cArg;
char ** rgszArg;
{
    HFS  hfs;
    FS_PARAMS fsParams;
    HPHR hphr;
    FILE * pfileIn, * pfileOut;
    char szBuf1[cchBuf];
    char szBuf2[cchBuf];
    char * szInputFile;
    INT  cb;
    FM	 fmFS;
    FM	 fmPhrase;

    if (cArg > 2)
    {
        PrintUsage();
        return;
    }

    if (cArg == 1)
        szInputFile = szInputDefault;
    else
        szInputFile = rgszArg[1];

    if( !FMakePhr( szInputFile, szPhrases, -1 ) )
        exit( 1 );

    /* Create Phrase Table */
    fsParams.wFudge = 0;
    fsParams.cbBlock = 100;
    fmFS = FmNewSzDir(szFileSys, dirCurrent);
    hfs = HfsCreateFileSysFm( fmFS, &fsParams );
    Assert( hfs != hNil );
    fmPhrase = FmNewSzDir(szPhrases, dirCurrent);
    switch (RcCreatePhraseTableFm( fmPhrase, hfs, 0 ))
    {
    case rcSuccess:
        RcCloseHfs( hfs );
        break;
    
    case rcNoExists:
        printf( "Error: Phrase file %s does not exist.\n", szPhrases );
        return;
    
    case rcOutOfMemory:
        printf( "Error: Out of memory.\n" );
        return;
    
    default:
        printf( "Error: Fatal error.\n" );
        return;
    }
    DisposeFm(fmPhrase);

    /* Compress file */
    printf( "Compressing %s to %s.\n", szInputFile, szCompressed );

    hphr = HphrLoadTableFm( fmFS );
    AssertF( hphr != hNil );
    pfileIn = fopen( szInputFile, "rt" );
    AssertF( pfileIn != pfileNull );
    pfileOut = fopen( szCompressed, "wb" );
    AssertF( pfileOut != pfileNull );
    while (fgets( szBuf1, cchBuf, pfileIn ) != pNil)
    {
        cb = CbCompressQch( szBuf1, hphr );
        /* Count prefix each string */
        fwrite( &cb, sizeof( INT ), 1, pfileOut );
        fwrite( szBuf1, 1, cb, pfileOut );
    }
    fclose( pfileIn );
    fclose( pfileOut );
    DestroyHphr( hphr );

    /* Decompress file */
    printf( "Decompressing %s to %s.\n", szCompressed, szDecompressed );
    hphr = HphrLoadTableFm( fmFS );
    AssertF( hphr != hNil );
    pfileIn = fopen( szCompressed, "rb" );
    AssertF( pfileIn != pfileNull );
    pfileOut = fopen( szDecompressed, "wt" );
    AssertF( pfileOut != pfileNull );
    while (fread( &cb, sizeof( INT ), 1, pfileIn ) == 1)
    {
        if (fread( szBuf1, 1, cb, pfileIn ) != cb)
            AssertF( fFalse );
        cb = CbDecompressQch( szBuf1, (LONG) cb, szBuf2, hphr );
        fwrite( szBuf2, 1, cb, pfileOut );
    }
    fclose( pfileIn );
    fclose( pfileOut );
    DestroyHphr( hphr );

    /* Check for differences: */
    sprintf( szBuf1, "diff %s %s", szInputFile, szDecompressed );
    printf( "%s\n", szBuf1 );
    system( szBuf1 );
}
