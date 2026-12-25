/*****************************************************************

	header file for generic driver

	combination of Bauer and Entwood files - 07/25/98 Hoolko

*****************************************************************/


/* from gen.h - must match */

#define NAME_LEN        32
#define MAX_FONT_NUM   200
#define MAX_FAMILY      40

/***************************/

#define WINDOW_TEXT_LENGTH 50


/* starting points in string table */

#define FIRST_WIDTH     0x1000
#define FIRST_HEIGHT    0x1100
#define FIRST_FAMILY    0x1200
#define FIRST_PRINTER   0x1300
#define PAPER_SOURCES   0x2300
#define GRAPHIC_RESS    0x2400
#define TEXT_MODES      0x2500
#define NATIONALITY     0x0300

#define VERSION         0x2000
#define NUM_CARTS       0x2012
#define MODULENAME      0x2018
#define APPNAME         0x2021
#define DLG_TEMP        0x2022
#define FONTLIB_ID      0x2023
#define FONT_PROC1      0x2024
#define TEXT_MODE_STR   0x2025
#define OPTION_STR      0x2026
#define INFO1_STR       0x2027
#define INFO2_STR       0x2028
#define OPTIONBOX_STR   0x2029
#define RF_DEFAULT      0x202a


/* labels for win.ini */

#define ORIENTNAME  "Orient"
#define SIZENAME    "Size"
#define RESNAME     "Res"
#define MODENAME    "Mode"
#define FEEDNAME    "Feed"
#define STACKNAME   "Stack"
#define WIDTHNAME   "Width"
#define HEIGHTNAME  "Height"
#define FAMILYNAME  "Family"
#define PRINTERNAME "Printer"
#define OPTIONNAME  "Option"
#define RFNAME      "RasterFonts"
#define GRAPHNAME   "Graphics"
#define DLOADNAME   "Dload"


/* dilog box control items */

#define TEXT_MODE           14
#define TEXT_MODE_LABEL     15
#define PORTRAIT            22
#define LANDSCAPE           23
#define COPIES              24
#define ABOUT               25
#define PAPER_WIDTH         26
#define PAPER_HEIGHT        27
#define DOWNLOAD            28
#define FONT_FAMILY         32
#define FONTS_LABEL         33
#define PRINTER             34
#define PRINTER_LABEL       35
#define ID_FONTS            36
#define GRAPH_RES           101
#define GRAPH_RES_LABEL     102
#define PAPER_SOURCE        201
#define PAPER_SOURCE_LABEL  202
#define OPTION              211
#define OPTION_LABEL        212
#define INFO1               213
#define INFO2               214
#define OPTIONBOX           215
#define OPTIONBOX_LABEL     216
#define GVERSION            217
#define ORIENTATION_LABEL   218
#define PAPER_WIDTH_LABEL   219
#define PAPER_HEIGHT_LABEL  220
#define COPIES_LABEL        221
#define STATUS              222
#define IDPORTLAND          223
#define RASTER_FONTS        224
#define MINI_OPTION         225


/* resource types */

#define MYFONT      257
#define MYFONT1     258
#define MYFONT2     259
#define MYFONT3     260
#define MYFONT4     261
#define MYFONT5     262
#define MYFONT6     263
#define MYFONT7     264
#define MYFONT8     265
#define MYFONT9     266
#define MYFONT10    267
#define MYFONT11    268
#define MYFONT12    269
#define MYFONT13    270
#define MYFONT14    271
#define MYFONT15    272
#define MYFONT16    273

#define MYOPTFONT1  301
#define MYOPTFONT2  302
#define MYOPTFONT3  303
#define MYOPTFONT4  304
#define MYOPTFONT5  305
#define MYOPTFONT6  306
#define MYOPTFONT7  307
#define MYOPTFONT8  308
#define MYOPTFONT9  309
#define MYOPTFONT10 310
#define MYOPTFONT11 311
#define MYOPTFONT12 312
#define MYOPTFONT13 313
#define MYOPTFONT14 314
#define MYOPTFONT15 315
#define MYOPTFONT16 316

#define MYCOUNTRY  2050

#define PRINTER0   2060
#define PRINTER1   2061
#define PRINTER2   2062
#define PRINTER3   2063
#define PRINTER4   2064
#define PRINTER5   2065
#define PRINTER6   2066
#define PRINTER7   2067
#define PRINTER8   2068
#define PRINTER9   2069
#define PRINTER10  2070
#define PRINTER11  2071
#define PRINTER12  2072
#define PRINTER13  2073
#define PRINTER14  2074
#define PRINTER15  2075





