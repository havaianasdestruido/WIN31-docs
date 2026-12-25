/* makephr.c:
 *
 *     Main processing code that parcels out the work to all the other 
 * units.
 */


#define H_ASSERT
#define H_LLFILE
#define H_STR
#define H_RC
#include "_makephr.h"


/* Global "Verbose" flag -- undocumented feature to give extra information
 *   when called with the "/V" flag.  */
BOOL fVerbose = fFalse;


RC PASCAL RcMakePhr( szInputFile, szOutputFile, cMaxNKeyPh )
char * szInputFile;
char * szOutputFile;
int cMaxNKeyPh;
  {
  FM   fmT1, fmT2, fmT3, fmT4;
  LH   lhT1, lhT2, lhT3, lhT4;
  SZ   szT1, szT2, szT3, szT4;
  int  cbT1, cbT2, cbT3, cbT4;

  RC   rc;

  AssertF( szInputFile != szNull );
  AssertF( szOutputFile != szNull );

  lhT1 = lhT2 = lhT3 = lhT4 = lhNil;
  szT1 = szT2 = szT3 = szT4 = szNull;

  /* Generate groovy temp file names */

  fmT1 = FmNewTemp();
  fmT2 = FmNewTemp();
  fmT3 = FmNewTemp();
  fmT4 = FmNewTemp();

  if (fmT4 == fmNil)
    {
    rc = rcOutOfMemory;
    goto clean_up;
    }

  lhT1 = LhAlloc(0, cbT1 = CbPartsFm(fmT1, partAll));
  lhT2 = LhAlloc(0, cbT2 = CbPartsFm(fmT2, partAll));
  lhT3 = LhAlloc(0, cbT3 = CbPartsFm(fmT3, partAll));
  lhT4 = LhAlloc(0, cbT4 = CbPartsFm(fmT4, partAll));

  if (lhT4 == lhNil)
    {
    rc = rcOutOfMemory;
    goto clean_up;
    }

  szT1 = (SZ) PLockLh(lhT1);
  szT2 = (SZ) PLockLh(lhT2);
  szT3 = (SZ) PLockLh(lhT3);
  szT4 = (SZ) PLockLh(lhT4);

  (void)SzPartsFm(fmT1, szT1, cbT1, partAll);
  (void)SzPartsFm(fmT2, szT2, cbT2, partAll);
  (void)SzPartsFm(fmT3, szT3, cbT3, partAll);
  (void)SzPartsFm(fmT4, szT4, cbT4, partAll);

  /* First, slice input into words and phrases.  Store list of
   *   words and phrases into temporary file. */

  /* First attempt with original input name */
  if (!FSlice(szInputFile, szT1))
    {
    rc = rcNoExists;   /* for the help compiler, this should assert */
    goto clean_up;
    }

  rc = RcSortFm(fmT1, fmT2, KT_SZ);

  remove (szT1);

  if ( rc != rcSuccess )
    {
    goto clean_up;
    }

  /* Now, select the best phrases to use for phrase suppression.  Store
   * list in another temporary file. */
  GenerateKeyPhrases(szT2, szNull, szT3, cMaxNKeyPh);

  remove (szT2);

  if ( !FShowProgress( 302 ) )
    {
    rc = rcUserQuit;
    remove (szT3);
    goto clean_up;
    }

  /* Sort output phrases */
  rc = RcSortFm(fmT3, fmT4, KT_SZ);

  remove (szT3);

  if ( rc != rcSuccess )
    {
    goto clean_up;
    }

  /* Remove duplicate output phrases */
  rc = RcRemoveDuplicates( szT4, szOutputFile );

  remove (szT4);

clean_up:
  if (fmT1 != fmNil)
    DisposeFm(fmT1);
  if (fmT2 != fmNil)
    DisposeFm(fmT2);
  if (fmT3 != fmNil)
    DisposeFm(fmT3);
  if (fmT4 != fmNil)
    DisposeFm(fmT4);

  if (szT1 != szNull)
    UnlockLh(lhT1);
  if (lhT1 != lhNil)
    FreeLh(lhT1);

  if (szT2 != szNull)
    UnlockLh(lhT2);
  if (lhT2 != lhNil)
    FreeLh(lhT2);

  if (szT3 != szNull)
    UnlockLh(lhT3);
  if (lhT3 != lhNil)
    FreeLh(lhT3);

  if (szT4 != szNull)
    UnlockLh(lhT4);
  if (lhT4 != lhNil)
    FreeLh(lhT4);

  return rc;

  }
