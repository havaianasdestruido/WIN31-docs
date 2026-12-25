// This header file contains typedef's and defines for handling text

#define FNTCHG_NORMAL		0
#define FNTCHG_BOLD		1
#define FNTCHG_ITALICS		2
#define FNTCHG_HILIGHT		3
#define FNTCHG_SMALLCAPS	4
#define FNTCHG_BOLD_SMALLCAPS	5
#define FNTCHG_HYPERLINK	4
#define FNTCHG_END_FONT_CHANGES (UINT) -1

#define PARA_LIST		1
#define PARA_BLIST		2
#define PARA_TABLE		3
#define PARA_DISPLAY		4
#define PARA_CENTERED		5
#define PARA_NORMAL		6
#define PARA_DROP_CAP		7
#define PARA_PROC_LIST		8
#define PARA_NLIST		9

#define BLIST_INDENT		14

#define BOTTOM_FRAME_TO_TEXT_SPACING	 5

typedef struct {
	UINT offPara;		// character offset in the paragraph
	UINT lineDatabase;	// line number in the database
	UINT colDatabase;	// column number in the database
} HYPERLINK;

typedef struct {
	UINT uType;		// type of font change
	UINT offPara;		// offset into the paragraph
	UINT cch;		// number of characters to change
} FONTCHANGE;

typedef struct {		// text paragraph
	RECT rc;		// destination rectangle
	FLAG fParaType; 	// type of paragraph
	BYTE bPointSize;	// point size of the font
	PSTR pszFaceName;	// font facename
	UINT uLeftIndent;	// left indent from rect.left
	UINT uRightIndent;	// right indent from rect.right
	HYPERLINK *pHLink;	// pointer to array of HYPERLINK structures
	FONTCHANGE *pFntChange; // pointer to array of FONTCHANGE structures
	char szText[1];
} PARA;
typedef PARA *PPARA;

extern PPARA *pparaMaster;
extern PPARA *pparaError;

extern PSTR txtHelv, txtTmsRmn;

extern BOOL fWordDidnotFit, fAdjustRightMargin;

void  _pascal	RedrawParagraphs(PPARA * ppara, PPAINTSTRUCT ppaint);
PPARA * _pascal RetrieveTopic(UINT wTopicNumber, PRECT prectDest);
HFONT _pascal CreateLogFont(HDC hdc, PSTR pszFace, int nPtSize,
    BOOL fBold, BOOL fItalics);
void _pascal	DrawParagraph(PPARA ppara, HDC hdc);
