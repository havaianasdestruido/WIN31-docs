/* FONT DEFINITIONS
    Written by Ed Mills, 1984
    Edited by McGregor, 1/10/85
*/

/* Define the number of rows to add when we grow the physical font table and
   physical font instance table. */
#define PFT_GROW_SIZE	2
#define PFI_GROW_SIZE	5
#define RT_GROW_SIZE	1

/* The number of physical font instances in the instance table. */
extern WORD	Num_PF_Instances;

/* The number of physical font entries in physical font table. */
extern WORD	Num_Phys_Fonts;

/* The number of Resources loaded in the resource table. */
extern WORD	Num_Resources;

extern WORD	Size_PF_Inst_Tab;	/* size of instance table */
extern WORD	Size_PFont_Tab;		/* size of font table */
extern WORD	Size_Res_Tab;		/* size of resource table */

extern LOCALHANDLE	PF_Inst_Tab;	/* Handle to the instance table. */
extern GLOBALHANDLE	PFont_Table;	/* Handle to the font table. */
extern LOCALHANDLE	Res_Table;	/* Handle to the resource table. */

/* The begining of a font file. */
typedef     struct  {
    short	Version;
    DWORD	Size;
    char	Copyright[60];
} Font_Header_Type;

/* PFont_Tab_Type */
/* For an exact description of the fields in this structure see 'Font
   Files' in section 6.4 of the Windows Adaptation Guide. */
typedef     struct  {
    HANDLE	    ResHandle;	     /* resource module handle */
    WORD	    ResIndex;	     /* resource file index word */
    GLOBALHANDLE    PF_Handle;	     /* font as formatted for STRBLT */
    GLOBALHANDLE    PID_Handle;	     /* handle to creator's Process ID */
    WORD	    AboveLineCopy;	/* ack */
    WORD	    DC_Use_Count;    /* num of DC's with this font selected*/
    short	    Use_Count;	     /* PFI's using this font */
    ATOM	    DN_Index;	     /* device name atom */
    ATOM	    FN_Index;	     /* face name atom */
    short	    Type;	     /* font type (i.e. raster, vector) */
    short	    Points;	     /* point size */
    short	    VertRes;	     /* vertical digitization */
    short	    HorizRes;	     /* horizontal digitization */
    short	    Ascent;	     /* baseline offset from top */
    short	    InternalLeading; /* Internal leading included in font */
    short	    ExternalLeading; /* Prefered extra space between lines */
    Byte	    Italic;	     /* flag for italic */
    Byte	    Underline;	     /* flag for underlining */
    Byte	    StrikeOut;	     /* flag for strikeout */
    short	    Weight;	     /* weight of font */
    Byte	    CharSet;	     /* character set */
    short	    PixWidth;	     /* font bitmap width */
    short	    PixHeight;	     /* font bitmap height */
    Byte	    PitchAndFamily;  /* fixed or variable pitch and family */
    short	    AvgWidth;	     /* average character width */
    short	    MaxWidth;	     /* maximum character width */
    Byte	    FirstChar;	     /* first valid character */
    Byte	    LastChar;	     /* last valid character */
    Byte	    DefaultChar;     /* displayed for invalid chars */
    Byte	    BreakChar;	     /* defines wordbreaks */
    Byte	    Bufferoonie;     /* word align this puppy */
#ifdef DBCS_VERT
    Byte	    Vertical;	     /* vertical font flag */
#endif
}PFont_Tab_Type;


/* PF_Inst_Type */
typedef     struct  {
    DWORD	    PDeviceObjCount;/* PDevice object count. */
    short	    WndExtX;
    short	    WndExtY;
    short	    VprtExtX;
    short	    VprtExtY;
    DWORD	    LogFontObjCount;/* LogFont object count. */
    GLOBALHANDLE    ProcID_Handle;  /* creator's Process ID */
    GLOBALHANDLE    PFont_Handle;   /* physical font */
    LOCALHANDLE     FTrans_Handle;  /* font xform */
    WORD	    PFont_Index;    /* index in PFont_Table */
}PF_Inst_Type;


#define DEVICE_FONT	     (((WORD)0xFFFF) / sizeof(PFont_Tab_Type))	      /* Realized by the device. */
#define MAX_PFT_INDEX	     (DEVICE_FONT-2)
#define BAD_PFT_INDEX	     (DEVICE_FONT-1)			     /* Map_Font failed. */


/* Res_Tab_Type */
typedef     struct  {
    HANDLE	    ResHandle;	    /* resource module handle */
    short	    Use_Count;	    /* PFT's using this resource */
    short	    Add_Count;	    /* How many times it's been added. */
    WORD	    First;	    /* PFT index of first and last */
    WORD	    Last;	    /* entry for fonts from this resource. */
}Res_Tab_Type;


/* font file header (Adaptation Guide section 6.4) */
typedef struct {
    WORD	dfVersion;		/* not in FONTINFO */
    DWORD	dfSize; 		/* not in FONTINFO */
    BYTE	dfCopyright[60];	/* not in FONTINFO */
    WORD	dfType;
    WORD	dfPoints;
    WORD	dfVertRes;
    WORD	dfHorizRes;
    WORD	dfAscent;
    WORD	dfInternalLeading;
    WORD	dfExternalLeading;
    BYTE	dfItalic;
    BYTE	dfUnderline;
    BYTE	dfStrikeOut;
    WORD	dfWeight;
    BYTE	dfCharSet;
    WORD	dfPixWidth;
    WORD	dfPixHeight;
    BYTE	dfPitchAndFamily;
    WORD	dfAvgWidth;
    WORD	dfMaxWidth;
    BYTE	dfFirstChar;
    BYTE	dfLastChar;
    BYTE	dfDefaultCHar;
    BYTE	dfBreakChar;
    WORD	dfWidthBytes;
    DWORD	dfDevice;	    /* See Adaptation Guide 6.3.10 and 6.4 */
    DWORD	dfFace; 	    /* See Adaptation Guide 6.3.10 and 6.4 */
    DWORD	dfBitsPointer;	    /* See Adaptation Guide 6.3.10 and 6.4 */
}FFH;

typedef FFH	   *PFFH;
typedef FFH    FAR *LPFFH;

typedef struct {
     FFH    fhHeader;
     DWORD  dfBitsOffset;
     BYTE   dfMaps[DF_MAPSIZE];
}FFHEADER;

typedef FFHEADER	*PFFHEADER;
typedef FFHEADER    FAR *LPFFHEADER;

#define FONT_FIXED sizeof(FFH)

#ifdef DBCS_VERT
// this symbol as the first character in facename indicates a vertical font
#define VERT_SYMBOL '@'
#endif
