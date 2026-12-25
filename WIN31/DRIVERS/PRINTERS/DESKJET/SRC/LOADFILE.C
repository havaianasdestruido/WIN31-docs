/*
 *      File:   loadfile.c
 *
 * $Revision:   1.2  $
 *
 *     $Date:   13 Sep 1989 12:36:52  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/loadfile.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/loadfile.c_v  $
 * 
 *    Rev 1.2   13 Sep 1989 12:36:52   steved
 * 
 * 	Added debug info.  Corrected erroneous message "did *not* successfully
 * 	read struct", which was printed when the file had been successfully read.
 * 
 *    Rev 1.1   11 Aug 1989 17:35:06   steved
 * 
 * 	Added lpSummary->lPCMOffset to seek.
 * 
 *    Rev 1.0   18 Feb 1989 18:13:34   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

#ifdef DEBUG
	#undef LOCAL_DEBUG
#endif

#ifdef LOCAL_DEBUG
	#define DBGloadfile(msg) DBMSG(msg)
#else
	#define DBGloadfile(msg) /*null*/
#endif

/*	loadStructFromFile
 */
static BOOL loadStructFromFile(LPFONTSUMMARYHDR, LPFONTSUMMARY, LPSTR, WORD);
static BOOL loadStructFromFile(lpFontSummary, lpSummary, lpDest, kind)
	LPFONTSUMMARYHDR lpFontSummary;
	LPFONTSUMMARY    lpSummary;
	LPSTR            lpDest;
	WORD             kind;
	{
	BOOL success = FALSE;
	int  sizeofStruct = 0L;
	long seek = 0L;
	char buf[128];
	int  hFile;
	int  sz;

	DBGloadfile(("loadStructFromFile(%lp,%lp,%lp,%d)\n",
		lpFontSummary, lpSummary, lpDest, (WORD)kind));

	/*	Open .pfm file.
	 */
	if (MakeFontSumFNm(lpFontSummary,lpSummary,buf,sizeof(buf),TRUE) &&
		((hFile = _lopenp(buf,OF_READ)) > 0))
		{
		DBGloadfile(("file opened = %ls\n", (LPSTR)buf));

		/*	Initially pick up location and size of width table.
		 */
		seek = sizeof(PFMHEADER) - 2;
		sizeofStruct = (lpSummary->dfLastChar -lpSummary->dfFirstChar +2) *2;

		if (kind != FNTLD_WIDTHS)
			{
			/*	Move file pointer to after width table in file
			 *	(for fixed pitch fonts the table does not exist).
			 */
			if (lpSummary->dfPitchAndFamily & 0x1)
				seek += sizeofStruct;
			sizeofStruct = 0L;				/* reset to zero */
			_llseek(hFile, seek+lpSummary->lPCMOffset, 0);

			/*	Read pfmExtension.
			 */
			if (_lread(hFile, buf, sizeof(PFMEXTENSION)) ==
					sizeof(PFMEXTENSION))
				{
				/*	Locate extended text metrics structure.
				 */
				long tseek = ((LPPFMEXTENSION)buf)->dfExtMetricsOffset;

				/*	Pick up the location of the struct.
				 */
				switch (kind)
					{
					case FNTLD_EXTMETRICS:
						seek = tseek;
						sizeofStruct = sizeof(EXTTEXTMETRIC);
						break;
					case FNTLD_PAIRKERN:
						seek = ((LPPFMEXTENSION)buf)->dfPairKernTable;
						break;
					case FNTLD_TRACKKERN:
						seek = ((LPPFMEXTENSION)buf)->dfTrackKernTable;
						break;
					default:
						seek = 0L;
						sizeofStruct = 0L;
						break;
					}

				/*	Pick up the size of the struct.
				 */
				if ((kind != FNTLD_EXTMETRICS) && seek && tseek)
					{
					_llseek(hFile, tseek+lpSummary->lPCMOffset, 0);
					if (_lread(hFile, buf, sizeof(EXTTEXTMETRIC)) ==
							sizeof(EXTTEXTMETRIC))
						{
						switch(kind)
							{
							case FNTLD_PAIRKERN:
								sizeofStruct = sizeof(KERNPAIR) *
									((LPEXTTEXTMETRIC)buf)->emKernPairs;
								break;
							case FNTLD_TRACKKERN:
								sizeofStruct = sizeof(KERNTRACK) *
									((LPEXTTEXTMETRIC)buf)->emKernTracks;
								break;
							default:
								seek = 0L;
								sizeofStruct = 0L;
								break;
							}
						}
					else
						{
						DBGloadfile(("loadStructFromFile(): read extTextMetric *failed*\n"));
						seek = 0L;
						sizeofStruct = 0L;
						}
					}
				}
			else
				{
				DBGloadfile(("loadStructFromFile(): read pfmExtenstion *failed*\n"));
				seek = 0L;
				sizeofStruct = 0L;
				}
			}

		if ((seek > 0L) && (sizeofStruct > 0L))
			{
			_llseek(hFile, seek+lpSummary->lPCMOffset, 0);

			/*	Copy struct from .pfm file.
			 */
			if ((sz = _lread(hFile, lpDest, sizeofStruct)) != sizeofStruct)
				{
				DBGloadfile(("loadStructFromFile(): size read != size specified\n"));
				DBGloadfile(("  size read = %d, size specified = %d\n",
					sz, sizeofStruct));
				sizeofStruct = 0;
				}
			else
				{
				DBGloadfile(("loadStructFromFile(): size read = size specified\n"));
				DBGloadfile(("  size read = %d, size specified = %d\n",
					sz, sizeofStruct));
				}
			}
		else
			{
			DBGloadfile(("loadStructFromFile(): did *not* successfully read struct\n"));
			}

		/*	Close file.
		 */
		_lclose (hFile);
		}
	#ifdef DEBUG
	else
		{
		DBGloadfile(("loadStructFromFile(): could *not* open .pfm file\n"));
		}
	#endif

	return (kind == FNTLD_PAIRKERN ?
		(sizeofStruct / sizeof(KERNPAIR)) : sizeofStruct);
	}


