/* Extended text metrics, defined in DDK but not given 
 * in any known include file:
 */
typedef struct
	{
	short etmSize;
	short etmPointSize;
	short etmOrientation;
	short etmMasterHeight;
	short etmMinScale;
	short etmMaxScale;
	short etmMasterUnits;
	short etmCapHeight;
	short etmXHeight;
	short etmLowerCaseAscent;
	short etmUpperCaseDescent;
	short etmSlant;
	short etmSuperScript;
	short etmSubScript;
	short etmSuperScrpitSize;
	short etmSubScriptSize;
	short etmUnderlineOffset;
	short etmUnderlineWidth;
	short etmDoubleUpperUnderlineOffset;
	short etmDoubleLowerUnderlineOffset;
	short etmDoubleUpperUnderlineWidth;
	short etmDoubleLowerUnderlineWidth;
	short etmStrikeOutOffset;
	short etmStrikeOutWidth;
	WORD  etmKernPairs;
	WORD  etmKernTracks;
	} EXTTEXTMETRIC;
