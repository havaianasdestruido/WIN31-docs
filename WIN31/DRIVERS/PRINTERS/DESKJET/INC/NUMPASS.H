/*
 *      File:   numpass.h
 *
 *
 * $Revision:   1.0  $
 *
 *     $Date:   26 Sep 1989  9:30:48  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/numpass.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/numpass.h_v  $
 * 
 *    Rev 1.0   26 Sep 1989  9:30:48   steved
 * Initial revision.
 *
 */

#define swab(x) ((((x) << 8) & 0xFF00) | (((x) >> 8) & 0xFF))

typedef char SINT;
	
typedef struct {
	WORD font_desc_size;
	BYTE header_format;
	BYTE font_type;
	WORD reserved_word_4;
	WORD baseline;
	WORD cell_width;
	WORD cell_height;
	BYTE orientation;
	BYTE proportional;
	WORD symbol_set;
	WORD pitch;
	WORD height;
	WORD xHeight;
	BYTE width_type;
	BYTE style;
	SINT stroke_weight;
	BYTE typeface;
	BYTE zero5[4];
	SINT underline_pos;
	BYTE underline_height;
	WORD line_spacing;
	BYTE zero6[14];
	char facename[16];
	WORD horiz_res;
	WORD vertical_res;
	SINT top_underline_pos;
	BYTE top_underline_height;
	SINT bottom_underline_pos;
	BYTE bottom_underline_height;
	WORD block_size;
	WORD font_data_size;
	BYTE unidirection_flag;
	BYTE compressed_flag;
	BYTE hold_time_factor;
	BYTE no_half_pitch;
	BYTE no_double_pitch;
	BYTE no_half_height;
	BYTE no_bold;
	BYTE no_draft;
	BYTE bold_method;
	BYTE reserved_byte_85;
	WORD pass_2_baseline;
	WORD pass_3_baseline;
	WORD pass_4_baseline;
	char copyright[60];			/* may be longer than 60 char */
	} DESKJETFONTDES;

typedef DESKJETFONTDES far *LPFD;

