/* symbol.c
 *
 *    Contains the symbol table, as well as the routines to look up
 * symbols in the table.
 */

#define H_ASSERT
#include "_rtf.h"

#include <search.h>
#include <ctype.h>
#include <string.h>

/* Symbol table.  Must be in alphabetic order. */
SYM rgsymTable[] = {
/* Symbol                 Token                 Argument type      Default value
 *  name       		  number                                              */
    "'",    		{ tokHexNum,     	artHexnum,  0 },
    "*",    		{ tokIgnoreDest,    	artNone,  0 },
    "-",    		{ tokOptHyphen,     	artNone,  0 },
    ":",    		{ tokIndexSubentry, 	artNone,  0 },
    "_",    		{ tokNBHyphen,      	artNone,  0 },
    "annotation", 	{ tokAnnotation, 	artIgnore, 0 },
    "ansi", 		{ tokAnsi,          	artNone,  0 },
    "atnid",  		{ tokAtnid,       	artString,  0 },
    "author", 		{ tokAuthor,      	artString,  0 },
    "b",    		{ tokB,             	artInt, 1 },
    "bin",  		{ tokBin,           	artInt, 0 },
    "bkmkend",  	{ tokBkmkend,   	artString,  0 },
    "bkmkstart",  	{ tokBkmkstart, 	artString,  0 },
    "blue", 		{ tokBlue,          	artInt, 0 },
    "box",  		{ tokBox,           	artNone,  0 },
    "brdrb",  		{ tokBrdrb,       	artNone,  0 },
    "brdrbar",		{ tokBrdrbar,     	artNone,  0 },
    "brdrdb", 		{ tokBrdrdb,      	artNone,  0 },
    "brdrdot",  	{ tokBrdrdot,   	artNone,  0 },
    "brdrhair", 	{ tokBrdrhair,  	artNone,  0 },
    "brdrl",  		{ tokBrdrl,       	artNone,  0 },
    "brdrr",  		{ tokBrdrr,       	artNone,  0 },
    "brdrs",  		{ tokBrdrs,       	artNone,  0 },
    "brdrsh", 		{ tokBrdrsh,      	artNone,  0 },
    "brdrt",  		{ tokBrdrt,       	artNone,  0 },
    "brdrth", 		{ tokBrdrth,      	artNone,  0 },
    "brsp",   		{ tokBrsp,        	artInt, 0 },
    "buptim", 		{ tokBuptim,      	artTime,  0 },
    "bxe",    		{ tokBxe,         	artNone,  0 },
    "caps",   		{ tokCaps,        	artInt, 1 },
    "cb",     		{ tokCb,          	artInt, 0 },
    "cell",   		{ tokCell,        	artNone,  0 },
    "cellx", 		{ tokCellx,		artInt,   0 },
    "cf",     		{ tokCf,          	artInt, 0 },
    "chatn",  		{ tokChatn,       	artNone,  0 },
    "chdate", 		{ tokChdate,      	artNone,  0 },
    "chftn",  		{ tokChftn,       	artNone,  0 },
    "chftnsep", 	{ tokChftnsep,  	artNone,  0 },
    "chftnsepc",  	{ tokChftnsepc, 	artNone,  0 },
    "chpgn",  		{ tokChpgn,       	artNone,  0 },
    "chtime", 		{ tokChtime,      	artNone,  0 },
    "clbrdrb",		{ tokClbrdrb,		artNone,  0 },
    "clbrdrl",		{ tokClbrdrl,		artNone,  0 },
    "clbrdrr",		{ tokClbrdrr,		artNone,  0 },
    "clbrdrt",		{ tokClbrdrt,		artNone,  0 },
    "clmgf", 		{ tokClmgf,		artNone,  0 },
    "clmrg",		{ tokClmrg,		artNone,  0 },
    "colortbl", 	{ tokColortbl,  	artColorTable,  0 },
    "cols",   		{ tokCols,        	artInt, 1 },
    "colsx",  		{ tokColsx,       	artInt, 720 },
    "column", 		{ tokColumn,      	artNone,  0 },
    "comment",  	{ tokComment,   	artString,  0 },
    "creatim",  	{ tokCreatim,   	artTime,  0 },
    "deff",   		{ tokDeff,        	artInt, 0 },
    "defformat",  	{ tokDefformat, 	artNone,  0 },
    "deftab", 		{ tokDeftab,      	artInt, 720 },
    "dn",     		{ tokDn,          	artInt, 6 },
    "doccomm",  	{ tokDoccomm,   	artString,  0 },
    "dy",     		{ tokDy,          	artInt, 0 },
    "edmins", 		{ tokEdmins,      	artInt, 0 },
    "enddoc", 		{ tokEnddoc,      	artNone,  0 },
    "endnhere", 	{ tokEndnhere,  	artNone,  0 },
    "endnotes", 	{ tokEndnotes,  	artNone,  0 },
    "expnd",  		{ tokExpnd,       	artInt, 0 },
    "f",  		{ tokF,               	artInt, 0 },
    "facingp",  	{ tokFacingp,   	artNone,  0 },
    "fdecor", 		{ tokFdecor,      	artString,  0 },
    "fi", 		{ tokFi,              	artInt, 0 },
    "field",  		{ tokField,       	artNone,  0 },
    "flddirty", 	{ tokFlddirty,  	artNone,  0 },
    "fldedit",  	{ tokFldedit,   	artNone,  0 },
    "fldinst",  	{ tokFldinst,   	artIgnore,  0 },
    "fldlock",  	{ tokFldlock,   	artNone,  0 },
    "fldpriv",  	{ tokFldpriv,   	artNone,  0 },
    "fldrslt",  	{ tokFldrslt,   	artNone,  0 },
    "fmodern",  	{ tokFmodern,   	artString,  0 },
    "fnil", 		{ tokFnil,          	artString,  0 },
    "fonttbl",  	{ tokFonttbl,   	artFontTable, 0 },
    "footer", 		{ tokFooter,      	artIgnore,  0 },
    "footerf",  	{ tokFooterf,   	artIgnore,  0 },
    "footerl",  	{ tokFooterl,   	artIgnore,  0 },
    "footerr",  	{ tokFooterr,   	artIgnore,  0 },
    "footery",  	{ tokFootery,   	artInt, 1080  },
    "footnote", 	{ tokFootnote,  	artNone,  0 },
    "fractwidth", 	{ tokFractwidth,  	artNone,  0 },
    "froman", 		{ tokFroman,      	artString,  0 },
    "fs", 		{ tokFs,              	artInt, 24  },
    "fscript",  	{ tokFscript,   	artString,  0 },
    "fswiss", 		{ tokFswiss,      	artString,  0 },
    "ftech",  		{ tokFtech,       	artString,  0 },
    "ftnbj",  		{ tokFtnbj,       	artNone,  0 },
    "ftncn",  		{ tokFtncn,       	artIgnore,  0 },
    "ftnrestart", 	{ tokFtnrestart,  	artNone,  0 },
    "ftnsep", 		{ tokFtnsep,      	artIgnore,  0 },
    "ftnsepc",  	{ tokFtnsepc,   	artIgnore,  0 },
    "ftnstart", 	{ tokFtnstart,  	artInt, 1 },
    "ftntj",  		{ tokFtntj,       	artNone,  0 },
    "green",  		{ tokGreen,       	artInt, 0 },
    "gutter", 		{ tokGutter,      	artInt, 0 },
    "header", 		{ tokHeader,      	artIgnore,  0 },
    "headerf",  	{ tokHeaderf,   	artIgnore,  0 },
    "headerl",  	{ tokHeaderl,   	artIgnore,  0 },
    "headerr",  	{ tokHeaderr,   	artIgnore,  0 },
    "headery",  	{ tokHeadery,   	artInt, 1080  },
    "hr", 		{ tokHr,              	artInt, 0 },
    "i",  		{ tokI,               	artInt, 1 },
    "id", 		{ tokId,              	artInt, 0 },
    "info", 		{ tokInfo,          	artIgnore,  0 },
    "intbl",  		{ tokIntbl,       	artNone,  0 },
    "ixe",  		{ tokIxe,           	artNone,  0 },
    "keep", 		{ tokKeep,          	artNone,  0 },
    "keepn",  		{ tokKeepn,       	artNone,  0 },
    "keywords", 	{ tokKeywords,  	artString,  0 },
    "landscape",  	{ tokLandscape, 	artNone,  0 },
    "li", 		{ tokLi,              	artInt, 0 },
    "line", 		{ tokLine,          	artNone,  0 },
    "linebetcol", 	{ tokLinebetcol,  	artNone,  0 },
    "linecont", 	{ tokLinecont,  	artNone,  0 },
    "linemod",  	{ tokLinemod,   	artInt, 1 },
    "lineppage",  	{ tokLineppage, 	artNone,  0 },
    "linerestart",  	{ tokLinerestart, 	artNone,  0 },
    "linestart",  	{ tokLinestart, 	artInt, 1 },
    "linestarts", 	{ tokLinestarts,  	artInt, 1 },
    "linex",  		{ tokLinex,       	artInt, 360 },
    "mac",  		{ tokMac,           	artNone,  0 },
    "macpict",  	{ tokMacpict,   	artNone,  0 },
    "makeback", 	{ tokMakeback,  	artNone,  0 },
    "margb",  		{ tokMargb,       	artInt, 1440  },
    "margl",  		{ tokMargl,       	artInt, 1800  },
    "margmirror", 	{ tokMargmirror,  	artNone,  0 },
    "margr",  		{ tokMargr,       	artInt, 1800  },
    "margt",  		{ tokMargt,       	artInt, 1440  },
    "min",  		{ tokMin,           	artInt, 0 },
    "mo", 		{ tokMo,              	artInt, 0 },
    "nextfile", 	{ tokNextfile,  	artString,  0 },
    "nofchars", 	{ tokNofchars,  	artInt, 0 },
    "nofpages", 	{ tokNofpages,  	artInt, 0 },
    "nofwords", 	{ tokNofwords,  	artInt, 0 },
    "noline", 		{ tokNoline,      	artNone,  0 },
    "operator", 	{ tokOperator,  	artString,  0 },
    "outl", 		{ tokOutl,          	artInt, 1 },
    "page", 		{ tokPage,          	artNone,  0 },
    "pagebb", 		{ tokPagebb,      	artNone,  0 },
    "paperh", 		{ tokPaperh,      	artInt, 15840 },
    "paperw", 		{ tokPaperw,      	artInt, 12240 },
    "par",  		{ tokPar,           	artNone,  0 },
    "pard", 		{ tokPard,          	artNone,  0 },
    "pc", 		{ tokPc,              	artNone,  0 },
    "pca",  		{ tokPca,           	artNone,  0 },
    "pgncont",  	{ tokPgncont,   	artNone,  0 },
    "pgndec", 		{ tokPgndec,      	artNone,  0 },
    "pgnlcltr", 	{ tokPgnlcltr,  	artNone,  0 },
    "pgnlcrm",  	{ tokPgnlcrm,   	artNone,  0 },
    "pgnrestart", 	{ tokPgnrestart,  	artNone,  0 },
    "pgnstart", 	{ tokPgnstart,  	artInt, 1 },
    "pgnstarts",  	{ tokPgnstarts, 	artInt, 1 },
    "pgnucltr", 	{ tokPgnucltr,  	artNone,  0 },
    "pgnucrm",  	{ tokPgnucrm,   	artNone,  0 },
    "pgnx", 		{ tokPgnx,          	artInt, 720 },
    "pgny", 		{ tokPgny,          	artInt, 720 },
    "piccropb", 	{ tokPiccropb,  	artInt, 0 },
    "piccropl", 	{ tokPiccropl,  	artInt, 0 },
    "piccropr", 	{ tokPiccropr,  	artInt, 0 },
    "piccropt", 	{ tokPiccropt,  	artInt, 0 },
    "pich", 		{ tokPich,          	artInt, 0 },
    "pichGoal", 	{ tokPichGoal,  	artInt, 0 },
    "pichgoal", 	{ tokPichGoal,  	artInt, 0 },
    "picscaled",  	{ tokPicscaled, 	artNone,  0 },
    "picscalex",  	{ tokPicscalex, 	artInt, 10  },
    "picscaley",  	{ tokPicscaley, 	artInt, 10  },
    "pict", 		{ tokPict,          	artPict,  0 },
    "picw", 		{ tokPicw,          	artInt, 0 },
    "picwGoal", 	{ tokPicwGoal,  	artInt, 0 },
    "picwgoal", 	{ tokPicwGoal,  	artInt, 0 },
    "plain",  		{ tokPlain,       	artNone,  0 },
    "printim",  	{ tokPrintim,   	artTime,  0 },
    "qc", 		{ tokQc,              	artNone,  0 },
    "qj", 		{ tokQj,              	artNone,  0 },
    "ql", 		{ tokQl,              	artNone,  0 },
    "qr", 		{ tokQr,              	artNone,  0 },
    "red",  		{ tokRed,           	artInt, 0 },
    "revbar", 		{ tokRevbar,      	artInt, 3 },
    "revised",  	{ tokRevised,   	artNone,  0 },
    "revisions",  	{ tokRevisions, 	artNone,  0 },
    "revprop",  	{ tokRevprop,   	artInt, 3 },
    "revtim", 		{ tokRevtim,      	artTime,  0 },
    "ri", 		{ tokRi,              	artInt, 0 },
    "row",  		{ tokRow,           	artNone,  0 },
    "rtf",  		{ tokRtf,           	artInt, 0 },
    "rxe",  		{ tokRxe,           	artString,  0 },
    "s",  		{ tokS,               	artInt, 0 },
    "sa", 		{ tokSa,              	artInt, 0 },
    "sb", 		{ tokSb,              	artInt, 0 },
    "sbasedon", 	{ tokSbasedon,  	artInt, 0 },
    "sbkcol", 		{ tokSbkcol,      	artNone,  0 },
    "sbkeven",  	{ tokSbkeven,   	artNone,  0 },
    "sbknone",  	{ tokSbknone,   	artNone,  0 },
    "sbkodd", 		{ tokSbkodd,      	artNone,  0 },
    "sbkpage",  	{ tokSbkpage,   	artNone,  0 },
    "sbys", 		{ tokSbys,          	artNone,  0 },
    "scaps",  		{ tokScaps,       	artInt, 1 },
    "sect", 		{ tokSect,          	artNone,  0 },
    "sectd",  		{ tokSectd,       	artNone,  0 },
    "shad", 		{ tokShad,          	artInt, 1 },
    "sl", 		{ tokSl,              	artInt, 0 },
    "snext",  		{ tokSnext,       	artInt, 0 },
    "strike", 		{ tokStrike,      	artInt, 1 },
    "stylesheet", 	{ tokStylesheet,  	artIgnore,  0 },
    "subject",  	{ tokSubject,   	artString,  0 },
    "tab",  		{ tokTab,           	artNone,  0 },
    "tb",   		{ tokTb,            	artNone,  0 },
    "tc",   		{ tokTc,            	artIgnore,  0 },
    "tcf",  		{ tokTcf,           	artInt, 67  },
    "tcl",  		{ tokTcl,           	artInt, 1 },
    "template", 	{ tokTemplate,  	artString,  0 },
    "title",  		{ tokTitle,       	artString,  0 },
    "titlepg",  	{ tokTitlepg,   	artNone,  0 },
    "tldot",  		{ tokTldot,       	artNone,  0 },
    "tlhyph", 		{ tokTlhyph,      	artNone,  0 },
    "tlth", 		{ tokTlth,          	artNone,  0 },
    "tlul", 		{ tokTlul,          	artNone,  0 },
    "tqc",  		{ tokTqc,           	artNone,  0 },
    "tqdec",  		{ tokTqdec,       	artNone,  0 },
    "tqr",  		{ tokTqr,           	artNone,  0 },
    "trgaph", 		{ tokTrgaph,      	artInt, 0 },
    "trleft",		{ tokTrleft,		artInt, 0 },
    "trowd",  		{ tokTrowd,       	artNone,  0 },
    "trqc", 		{ tokTrqc,          	artNone,  0 },
    "trql", 		{ tokTrql,          	artNone,  0 },
    "trqr", 		{ tokTrqr,          	artNone,  0 },
    "trrh",  		{ tokTrrh,		artInt,   0 },
    "tx", 		{ tokTx,              	artInt, 0 },
    "txe",  		{ tokTxe,           	artString,  0 },
    "ul", 		{ tokUl,              	artInt, 1 },
    "uld",  		{ tokUld,           	artInt, 1 },
    "uldb", 		{ tokUldb,          	artInt, 1 },
    "ulnone", 		{ tokUlnone,      	artNone,  0 },
    "ulw",  		{ tokUlw,           	artInt, 1 },
    "up", 		{ tokUp,              	artInt, 6 },
    "v",  		{ tokV,               	artInt, 1 },
    "vern", 		{ tokVern,          	artInt, 0 },
    "version",  	{ tokVersion,   	artInt, 0 },
    "vertal", 		{ tokVertal,      	artNone,  0 },
    "vertalc",  	{ tokVertalc,   	artNone,  0 },
    "vertalj",  	{ tokVertalj,   	artNone,  0 },
    "vertalt",  	{ tokVertalt,   	artNone,  0 },
    "wbitmap",  	{ tokWbitmap,   	artInt, 0 },
    "wbmbitspixel", 	{ tokWbmbitspixel,  	artInt, 1 },
    "wbmplanes",  	{ tokWbmplanes, 	artInt, 1 },
    "wbmwidthbytes",  	{ tokWbmwidthbytes, 	artInt, 0 },
    "widowctrl",  	{ tokWidowctrl, 	artNone,  0 },
    "wmetafile",  	{ tokWmetafile, 	artInt, 1 },
    "xe",   		{ tokXe,            	artNone,  0 },
    "yr", 		{ tokYr,              	artInt, 0 },
    "|",  		{ tokFormChr,         	artNone,  0 },
    "~",  		{ tokNBSpace,         	artNone,  0 }
    };

#define csymMax   ((sizeof rgsymTable) / sizeof (SYM))




int cdecl CmpSym(char * sz, PSYM psym)
/*   Compares the string sz with psym->sz.  Used for bsearch.
 */
{
    return (strcmp(sz, psym->sz));
}



LEX LexFromCommandSz(char * sz)
/*   Looks up the given string in the symbol table, and returns
 * that symbol's corresponding lexeme, with default data and everything.
 * If symbol was not found, returns with lex.tok = tokUnknown.
 */
{
    char szKey[50];
    int ich;
    PSYM psym;
    LEX lex;

    ich = 0;

    /* Copy first letter whether it is alphabetic or not: */
    szKey[ich++] = *sz++;   

    while (isalpha(*sz))
        szKey[ich++] = *sz++;
    szKey[ich] = chNil;
    
    psym = (PSYM) bsearch(szKey, rgsymTable, csymMax, sizeof(SYM), CmpSym);

    if (psym != psymNull)
        return psym->lex;
    
    lex.tok = tokUnknown;
    lex.art = artNone;
    return lex;
}


#ifdef DEBUG
VOID VerifySymbolTable(void)
  {
  int isym;

  for ( isym = 0; isym < csymMax - 1; ++isym )
    AssertF( strcmp( rgsymTable[isym].sz, rgsymTable[isym + 1].sz ) < 0 );
  }
#endif /* DEBUG */
