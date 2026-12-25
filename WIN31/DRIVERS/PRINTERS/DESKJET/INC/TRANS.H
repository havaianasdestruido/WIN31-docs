/*
 * $Revision:   1.2  $
 *
 *     $Date:   08 Sep 1989 15:15:26  $
 *
 *   $Author:   robinm  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/trans.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/trans.h_v  $
 * 
 *    Rev 1.2   08 Sep 1989 15:15:26   robinm
 * 
 * 	Put all paper format information in paperfmt.h
 * 
 *    Rev 1.1   24 Jul 1989 11:03:54   robinm
 * 
 * 	Added conditional compile for windows 3.0
 * 
 *    Rev 1.0   18 Feb 1989 15:33:40   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

#undef LASERJET
/* translation table using standard characters */
unsigned char USASCII_Trans[] = {
                    HP_DF_CH, NULL,     /*  80  */
                    HP_DF_CH, NULL,     /*  81  */
                    HP_DF_CH, NULL,     /*  82  */
                    HP_DF_CH, NULL,     /*  83  */
                    HP_DF_CH, NULL,     /*  84  */
                    HP_DF_CH, NULL,     /*  85  */
                    HP_DF_CH, NULL,     /*  86  */
                    HP_DF_CH, NULL,     /*  87  */
                    HP_DF_CH, NULL,     /*  88  */
                    HP_DF_CH, NULL,     /*  89  */
                    HP_DF_CH, NULL,     /*  8a  */
                    HP_DF_CH, NULL,     /*  8b  */
                    HP_DF_CH, NULL,     /*  8c  */
                    HP_DF_CH, NULL,     /*  8d  */
                    HP_DF_CH, NULL,     /*  8e  */
                    HP_DF_CH, NULL,     /*  8f  */
                    HP_DF_CH, NULL,     /*  90  */
                    0x60, NULL,         /*  91  */
                    0x27, NULL,         /*  92  */
                    HP_DF_CH, NULL,     /*  93  */
                    HP_DF_CH, NULL,     /*  94  */
                    HP_DF_CH, NULL,     /*  95  */
                    HP_DF_CH, NULL,     /*  96  */
				    HP_DF_CH, NULL,     /*  97  */
                    HP_DF_CH, NULL,     /*  98  */
                    HP_DF_CH, NULL,     /*  99  */
                    HP_DF_CH, NULL,     /*  9a  */
                    HP_DF_CH, NULL,     /*  9b  */
                    HP_DF_CH, NULL,     /*  9c  */
                    HP_DF_CH, NULL,     /*  9d  */
                    HP_DF_CH, NULL,     /*  9e  */
                    HP_DF_CH, NULL,     /*  9f  */
                    0xa0, NULL,         /*  a0  */
                    HP_DF_CH, NULL,     /*  a1  */
                    'c' , '|' ,         /*  a2  */
                    HP_DF_CH, NULL,     /*  a3  */
                    HP_DF_CH, NULL,     /*  a4  */
                    '=' , 'Y' ,         /*  a5  */
                    '|' , NULL,         /*  a6  */
                    HP_DF_CH, NULL,     /*  a7  */
                    '"' , NULL,         /*  a8  */
                    HP_DF_CH, NULL,     /*  a9  */
                    '_' , 'a' ,         /*  aa  */
                    HP_DF_CH, NULL,     /*  ab  */
                    HP_DF_CH, NULL,     /*  ac  */
                    '-' , NULL,         /*  ad  */
                    HP_DF_CH, NULL,     /*  ae  */
                    HP_DF_CH, NULL,     /*  af  */
                    HP_DF_CH, NULL,     /*  b0  */
                    '_' , '+' ,         /*  b1  */
                    HP_DF_CH, NULL,     /*  b2  */
                    HP_DF_CH, NULL,     /*  b3  */
                    HP_DF_CH, NULL,     /*  b4  */
                    'u' , NULL,         /*  b5  */
                    HP_DF_CH, NULL,     /*  b6  */
                    '*' , NULL,         /*  b7  */
                    HP_DF_CH, NULL,     /*  b8  */
                    HP_DF_CH, NULL,     /*  b9  */
                    '_' , 'o' ,         /*  ba  */
                    HP_DF_CH, NULL,     /*  bb  */
                    HP_DF_CH, NULL,     /*  bc  */
                    HP_DF_CH, NULL,     /*  bd  */
                    HP_DF_CH, NULL,     /*  be  */
                    HP_DF_CH, NULL,     /*  bf  */
                    'A' , NULL,         /*  c0  */
                    'A' , NULL,         /*  c1  */
                    'A' , NULL,         /*  c2  */
                    'A' , NULL,         /*  c3  */
                    'A' , NULL,         /*  c4  */
                    'A' , NULL,         /*  c5  */
                    'A' , NULL,         /*  c6  */
                    'C' , ',' ,         /*  c7  */
                    'E' , NULL,         /*  c8  */
                    'E' , NULL,         /*  c9  */
                    'E' , NULL,         /*  ca  */
                    'E' , NULL,         /*  cb  */
                    'I' , NULL,         /*  cc  */
                    'I' , NULL,         /*  cd  */
                    'I' , NULL,         /*  ce  */
                    'I' , NULL,         /*  cf  */
                    'D' , '-' ,         /*  d0  */
                    'N' , NULL,         /*  d1  */
                    'O' , NULL,         /*  d2  */
                    'O' , NULL,         /*  d3  */
                    'O' , NULL,         /*  d4  */
                    'O' , NULL,         /*  d5  */
                    'O' , NULL,         /*  d6  */
                    HP_DF_CH, NULL,     /*  d7  */
                    'O' , '/' ,         /*  d8  */
                    'U' , NULL,         /*  d9  */
                    'U' , NULL,         /*  da  */
                    'U' , NULL,         /*  db  */
                    'U' , NULL,         /*  dc  */
                    'Y' , NULL,         /*  dd  */
                    'p' , 'b' ,         /*  de  */
                    HP_DF_CH, NULL,     /*  df  */
                    'a' , '`' ,         /*  e0  */
                    'a' , '\'',         /*  e1  */
                    'a' , '^' ,         /*  e2  */
                    'a' , NULL,         /*  e3 - cannot overstrike ~ */
                    'a' , '"' ,         /*  e4  */
                    'a' , NULL,         /*  e5  */
                    'a' , NULL,         /*  e6  */
                    'c' , ',' ,         /*  e7  */
                    'e' , '`' ,         /*  e8  */
                    'e' , '\'',         /*  e9  */
                    'e' , '^' ,         /*  ea  */
                    'e' , '"' ,         /*  eb  */
                    '`' , 'i' ,         /*  ec  */
                    '\'', 'i' ,         /*  ed  */
                    '^' , 'i' ,         /*  ee  */
                    '"' , 'i' ,         /*  ef  */
                    'd' , '-' ,         /*  f0  */
                    'n' , NULL,         /*  f1  */
                    'o' , '`' ,         /*  f2  */
                    'o' , '\'',         /*  f3  */
                    'o' , '^' ,         /*  f4  */
                    'o' , NULL,         /*  f5  */
                    'o' , '"' ,         /*  f6  */
                    HP_DF_CH, NULL,     /*  f7  */
                    'o' , '/' ,         /*  f8  */
                    'u' , '`' ,         /*  f9  */
                    'u' , '\'',         /*  fa  */
                    'u' , '^' ,         /*  fb  */
                    'u' , '"' ,         /*  fc  */
                    'y' , '\'',         /*  fd  */
                    'p' , 'b' ,         /*  fe  */
                    'y' , '"'   };       /*  ff  */

/* translation table from Voodoo Eight character set */

unsigned char Voodoo8_Trans[] = {
                    0xff, NULL,     /*  00  */
                    0xff, NULL,     /*  01  */
                    0xff, NULL,     /*  02  */
                    0xff, NULL,     /*  03  */
                    0xff, NULL,     /*  04  */
                    0xff, NULL,     /*  05  */
                    0xff, NULL,     /*  06  */
                    0xff, NULL,     /*  07  */
                    0xff, NULL,     /*  08  */
                    0xff, NULL,     /*  09  */
                    0xff, NULL,     /*  0a  */
                    0xff, NULL,     /*  0b  */
                    0xff, NULL,     /*  0c  */
                    0xff, NULL,     /*  0d  */
                    0xff, NULL,     /*  0e  */
                    0xff, NULL,     /*  0f  */
                    0xff, NULL,     /*  10  */
                    0xff, NULL,         /*  11  */
                    0xff, NULL,         /*  12  */
                    0xff, NULL,     /*  13  */
                    0xff, NULL,     /*  14  */
                    0xff, NULL,     /*  15  */
                    0xff, NULL,     /*  16  */
				        0xff, NULL,     /*  17  */
                    0xff, NULL,     /*  18  */
                    0xff, NULL,     /*  19  */
                    0xff, NULL,     /*  1a  */
                    0xff, NULL,     /*  1b  */
                    0xff, NULL,     /*  1c  */
                    0xff, NULL,     /*  1d  */
                    0xff, NULL,     /*  1e  */
                    0xff, NULL,     /*  1f  */
                    0x00, NULL,         /*  20  */
                    0x01, NULL,         /*  21  */
                    0x02, NULL,         /*  22  */
                    0x03, NULL,         /*  23  */
                    0x04, NULL,         /*  24  */
                    0x05, NULL,         /*  25  */
                    0x06, NULL,         /*  26  */
                    0x07, NULL,         /*  27  */
                    0x08, NULL,         /*  28  */
                    0x09, NULL,		    /*  29  */
                    0x0a, NULL,         /*  2a  */
                    0x0b, NULL,         /*  2b  */
                    0x0c, NULL,  	    /*  2c  */
                    0x0d, NULL,         /*  2d  */
                    0x0e, NULL,			 /*  2e  */
                    0x0f, NULL,         /*  2f  */
                    0x10, NULL,         /*  30  */
                    0x11, NULL,         /*  31  */
                    0x12, NULL,         /*  32  */
                    0x13, NULL,         /*  33  */
                    0x14, NULL,         /*  34  */
                    0x15, NULL,         /*  35  */
                    0x16, NULL,         /*  36  */
                    0x17, NULL,         /*  37  */
                    0x18, NULL,         /*  38  */
                    0x19, NULL,   	    /*  39  */
                    0x1a, NULL,         /*  3a  */
                    0x1b, NULL,         /*  3b  */
                    0x1c, NULL,         /*  3c  */
                    0x1d, NULL,         /*  3d  */
                    0x1e, NULL,         /*  3e  */
                    0x1f, NULL,         /*  3f  */
                    0x20, NULL,         /*  40  */
                    0x21, NULL,         /*  41  */
                    0x22, NULL,         /*  42  */
                    0x23, NULL,         /*  43  */
                    0x24, NULL,         /*  44  */
                    0x25, NULL,         /*  45  */
                    0x26, NULL,         /*  46  */
                    0x27, NULL,         /*  47  */
                    0x28, NULL,         /*  48  */
                    0x29, NULL,         /*  49  */
                    0x2a, NULL,         /*  4a  */
                    0x2b, NULL,         /*  4b  */
                    0x2c, NULL,         /*  4c  */
                    0x2d, NULL,         /*  4d  */
                    0x2e, NULL,         /*  4e  */
                    0x2f, NULL,         /*  4f  */
                    0x30, NULL,         /*  50  */
                    0x31, NULL,         /*  51  */
                    0x32, NULL,         /*  52  */
                    0x33, NULL,         /*  53  */
                    0x34, NULL,         /*  54  */
                    0x35, NULL,         /*  55  */
                    0x36, NULL,         /*  56  */
                    0x37, NULL,         /*  57  */
                    0x38, NULL,         /*  58  */
                    0x39, NULL,         /*  59  */
                    0x3a, NULL,         /*  5a  */
                    0x3b, NULL,         /*  5b  */
                    0x3c, NULL,         /*  5c  */
                    0x3d, NULL,         /*  5d  */
                    0x3e, NULL,         /*  5e  */
                    0x3f, NULL,         /*  5f  */
                    0x40, NULL,         /*  60  */
                    0x41, NULL,         /*  61  */
                    0x42, NULL,         /*  62  */
                    0x43, NULL,         /*  63  */
                    0x44, NULL,         /*  64  */
                    0x45, NULL,         /*  65  */
                    0x46, NULL,         /*  66  */
                    0x47, NULL,         /*  67  */
                    0x48, NULL,         /*  68  */
                    0x49, NULL,         /*  69  */
                    0x4a, NULL,         /*  6a  */
                    0x4b, NULL,         /*  6b  */
                    0x4c, NULL,         /*  6c  */
                    0x4d, NULL,         /*  6d  */
                    0x4e, NULL,         /*  6e  */
                    0x4f, NULL,         /*  6f  */
                    0x50, NULL,         /*  70  */
                    0x51, NULL,         /*  71  */
                    0x52, NULL,         /*  72  */
                    0x53, NULL,         /*  73  */
                    0x54, NULL,         /*  74  */
                    0x55, NULL,         /*  75  */
                    0x56, NULL,         /*  76  */
                    0x57, NULL,         /*  77  */
                    0x58, NULL,         /*  78  */
                    0x59, NULL,         /*  79  */
                    0x5a, NULL,         /*  7a  */
                    0x5b, NULL,         /*  7b  */
                    0x5c, NULL,         /*  7c  */
                    0x5d, NULL,         /*  7d  */
                    0x5e, NULL,         /*  7e  */
                    0x5f, NULL,         /*  7f  */
                    0xff, NULL,     /*  80  */
                    0xff, NULL,     /*  81  */
                    0xff, NULL,     /*  82  */
                    0xff, NULL,     /*  83  */
                    0xff, NULL,     /*  84  */
                    0xff, NULL,     /*  85  */
                    0xff, NULL,     /*  86  */
                    0xff, NULL,     /*  87  */
                    0xff, NULL,     /*  88  */
                    0xff, NULL,     /*  89  */
                    0xff, NULL,     /*  8a  */
                    0xff, NULL,     /*  8b  */
                    0xff, NULL,     /*  8c  */
                    0xff, NULL,     /*  8d  */
                    0xff, NULL,     /*  8e  */
                    0xff, NULL,     /*  8f  */
                    0xff, NULL,     /*  90  */
                    0x40, NULL,     /*  91  */
                    0x07, NULL,     /*  92  */
                    0xff, NULL,     /*  93  */
                    0xff, NULL,     /*  94  */
                    0xff, NULL,     /*  95  */
                    0xff, NULL,     /*  96  */
				        0xff, NULL,     /*  97  */
                    0xff, NULL,     /*  98  */
                    0xff, NULL,     /*  99  */
                    0xff, NULL,     /*  9a  */
                    0xff, NULL,     /*  9b  */
                    0xff, NULL,     /*  9c  */
                    0xff, NULL,     /*  9d  */
                    0xff, NULL,     /*  9e  */
                    0xff, NULL,     /*  9f  */
                    0x00, NULL,         /*  a0  */
                    0x68, NULL,         /*  a1  */
                    0x6f, NULL,         /*  a2  */
                    0x6b, NULL,         /*  a3  */
                    0x6a, NULL,         /*  a4  */
                    0x6c, NULL,         /*  a5  */
                    0xaa, NULL,         /*  a6  */
                    0x6d, NULL,         /*  a7  */
                    0x63, NULL,         /*  a8  */
                    0xf9, NULL,		    /*  a9  */
                    0x83, NULL,         /*  aa  */
                    0x85, NULL,         /*  ab  */
                    0xad, NULL,  	    /*  ac  */
                    0x0d, NULL,         /*  ad  */
                    0xfa, NULL,			 /*  ae  */
                    0x66, NULL,         /*  af  */
                    0x67, NULL,         /*  b0  */
                    0x88, NULL,         /*  b1  */
                    0xf2, NULL,         /*  b2  */
                    0xf7, NULL,         /*  b3  */
                    0x60, NULL,         /*  b4  */
                    0x7d, NULL,         /*  b5  */
                    0x7e, NULL,         /*  b6  */
                    0x7c, NULL,         /*  b7  */
                    0x89, NULL,         /*  b8  */
                    0xfb, NULL,   	    /*  b9  */
                    0x84, NULL,         /*  ba  */
                    0x87, NULL,         /*  bb  */
                    0x81, NULL,         /*  bc  */
                    0x82, NULL,         /*  bd  */
                    0x7f, NULL,         /*  be  */
                    0x69, NULL,         /*  bf  */
                    0x21, 0x61,         /*  c0  */
                    0x21, 0x60,         /*  c1  */
                    0x21, 0x62,         /*  c2  */
                    0x21, 0x64,         /*  c3  */
                    0x21, 0x63,         /*  c4  */
                    0x21, 0x67,         /*  c5  */
                    0x71, NULL,         /*  c6  */
                    0x23, 0x89,         /*  c7  */
                    0x25, 0x61,         /*  c8  */
                    0x25, 0x60,         /*  c9  */
                    0x25, 0x62,         /*  ca  */
                    0x25, 0x63,         /*  cb  */
                    0x29, 0x61,         /*  cc  */
                    0x29, 0x60,         /*  cd  */
                    0x29, 0x62,         /*  ce  */
                    0x29, 0x63,         /*  cf  */
                    0x76, NULL,         /*  d0  */
                    0x2e, 0x64,         /*  d1  */
                    0x2f, 0x61,         /*  d2  */
                    0x2f, 0x60,         /*  d3  */
                    0x2f, 0x62,         /*  d4  */
                    0x2f, 0x64,         /*  d5  */
                    0x2f, 0x63,         /*  d6  */
                    0x65, NULL,         /*  d7  */
                    0x70, NULL,         /*  d8  */
                    0x35, 0x61,         /*  d9  */
                    0x35, 0x60,         /*  da  */
                    0x35, 0x62,         /*  db  */
                    0x35, 0x63,         /*  dc  */
                    0x39, 0x60,         /*  dd  */
                    0x7A, NULL,         /*  de  */
                    0x75, NULL,         /*  df  */
                    0x41, 0x8b,         /*  e0  */
                    0x41, 0x8a,         /*  e1  */
                    0x41, 0x8c,         /*  e2  */
                    0x41, 0x8e,         /*  e3  */
                    0x41, 0x8d,         /*  e4  */
                    0x72, NULL,         /*  e5  */
                    0x74, NULL,         /*  e6  */
                    0x43, 0x89,         /*  e7  */
                    0x45, 0x8b,         /*  e8  */
                    0x45, 0x8a,         /*  e9  */
                    0x45, 0x8c,         /*  ea  */
                    0x45, 0x8d,         /*  eb  */
                    0x8f, 0x8b,         /*  ec  */
                    0x8f, 0x8a,         /*  ed  */
                    0x8f, 0x8c,         /*  ee  */
                    0x8f, 0x8d,         /*  ef  */
                    0x77, NULL,         /*  f0  */
                    0x4e, 0x8e,         /*  f1  */
                    0x4f, 0x8b,         /*  f2  */
                    0x4f, 0x8a,         /*  f3  */
                    0x4f, 0x8c,         /*  f4  */
                    0x4f, 0x8e,         /*  f5  */
                    0x4f, 0x8d,         /*  f6  */
                    0xed, NULL,         /*  f7  */
                    0x73, NULL,         /*  f8  */
                    0x55, 0x8b,         /*  f9  */
                    0x55, 0x8a,         /*  fa  */
                    0x55, 0x8c,         /*  fb  */
                    0x55, 0x8d,         /*  fc  */
                    0x59, 0x8a,         /*  fd  */
                    0x7b, NULL,         /*  fe  */
                    0x59, 0x8d  };      /*  ff  */

/* translation table from Extended Roman character set */

unsigned char Roman8_Trans[] = {
                    HP_DF_CH, NULL,     /*  80  */
                    HP_DF_CH, NULL,     /*  81  */
                    HP_DF_CH, NULL,     /*  82  */
                    HP_DF_CH, NULL,     /*  83  */
                    HP_DF_CH, NULL,     /*  84  */
                    HP_DF_CH, NULL,     /*  85  */
                    HP_DF_CH, NULL,     /*  86  */
                    HP_DF_CH, NULL,     /*  87  */
                    HP_DF_CH, NULL,     /*  88  */
                    HP_DF_CH, NULL,     /*  89  */
                    HP_DF_CH, NULL,     /*  8a  */
                    HP_DF_CH, NULL,     /*  8b  */
                    HP_DF_CH, NULL,     /*  8c  */
                    HP_DF_CH, NULL,     /*  8d  */
                    HP_DF_CH, NULL,     /*  8e  */
                    HP_DF_CH, NULL,     /*  8f  */
                    HP_DF_CH, NULL,     /*  90  */
                    0x60, NULL,         /*  91  */
                    0x27, NULL,         /*  92  */
                    HP_DF_CH, NULL,     /*  93  */
                    HP_DF_CH, NULL,     /*  94  */
                    HP_DF_CH, NULL,     /*  95  */
                    HP_DF_CH, NULL,     /*  96  */
				    HP_DF_CH, NULL,     /*  97  */
                    HP_DF_CH, NULL,     /*  98  */
                    HP_DF_CH, NULL,     /*  99  */
                    HP_DF_CH, NULL,     /*  9a  */
                    HP_DF_CH, NULL,     /*  9b  */
                    HP_DF_CH, NULL,     /*  9c  */
                    HP_DF_CH, NULL,     /*  9d  */
                    HP_DF_CH, NULL,     /*  9e  */
                    HP_DF_CH, NULL,     /*  9f  */
                    0xa0, NULL,         /*  a0  */
                    0xb8, NULL,         /*  a1  */
                    0xbf, NULL,         /*  a2  */
                    0xbb, NULL,         /*  a3  */
                    0xba, NULL,         /*  a4  */
                    0xbc, NULL,         /*  a5  */
                    '|' , NULL,         /*  a6  */
                    0xbd, NULL,         /*  a7  */
                    0xab, NULL,         /*  a8  */
                    HP_DF_CH , NULL,    /*  a9  */
                    0xf9, NULL,         /*  aa  */
                    0xfb, NULL,         /*  ab  */
                    HP_DF_CH, NULL,     /*  ac  */
                    '-' , NULL,         /*  ad  */
                    HP_DF_CH, NULL,     /*  ae  */
                    0xb0, NULL,         /*  af  */
                    0xb3, NULL,         /*  b0  */
                    0xfe, NULL,         /*  b1  */
                    HP_DF_CH, NULL,     /*  b2  */
                    HP_DF_CH, NULL,     /*  b3  */
                    0xa8, NULL,         /*  b4  */
                    'u' , NULL,         /*  b5  */
                    HP_DF_CH, NULL,     /*  b6  */
                    0xfc, NULL,         /*  b7  */
                    HP_DF_CH, NULL,     /*  b8  */
                    HP_DF_CH, NULL,     /*  b9  */
                    0xfa, NULL,         /*  ba  */
                    0xfd, NULL,         /*  bb  */
                    0xf7, NULL,         /*  bc  */
                    0xf8, NULL,         /*  bd  */
                    HP_DF_CH, NULL,     /*  be  */
                    0xb9, NULL,         /*  bf  */
                    0xa1, NULL,         /*  c0  */
                    0xe0, NULL,         /*  c1  */
                    0xa2, NULL,         /*  c2  */
                    0xe1, NULL,         /*  c3  */
                    0xd8, NULL,         /*  c4  */
                    0xd0, NULL,         /*  c5  */
                    0xd3, NULL,         /*  c6  */
                    0xb4, NULL,         /*  c7  */
                    0xa3, NULL,         /*  c8  */
                    0xdc, NULL,         /*  c9  */
                    0xa4, NULL,         /*  ca  */
                    0xa5, NULL,         /*  cb  */
                    0xe6, NULL,         /*  cc  */
                    0xe5, NULL,         /*  cd  */
                    0xa6, NULL,         /*  ce  */
                    0xa7, NULL,         /*  cf  */
                    0xe3, NULL,         /*  d0  */
                    0xb6, NULL,         /*  d1  */
                    0xe8, NULL,         /*  d2  */
                    0xe7, NULL,         /*  d3  */
                    0xdf, NULL,         /*  d4  */
                    0xe9, NULL,         /*  d5  */
                    0xda, NULL,         /*  d6  */
                    HP_DF_CH, NULL,     /*  d7  */
                    0xd2, NULL,         /*  d8  */
                    0xad, NULL,         /*  d9  */
                    0xed, NULL,         /*  da  */
                    0xae, NULL,         /*  db  */
                    0xdb, NULL,         /*  dc  */
                    'Y' , 0xa8,         /*  dd  */
                    0xf0, NULL,         /*  de  */
                    0xde, NULL,         /*  df  */
                    0xc8, NULL,         /*  e0  */
                    0xc4, NULL,         /*  e1  */
                    0xc0, NULL,         /*  e2  */
                    0xe2, NULL,         /*  e3  */
                    0xcc, NULL,         /*  e4  */
                    0xd4, NULL,         /*  e5  */
                    0xd7, NULL,         /*  e6  */
                    0xb5, NULL,         /*  e7  */
                    0xc9, NULL,         /*  e8  */
                    0xc5, NULL,         /*  e9  */
                    0xc1, NULL,         /*  ea  */
                    0xcd, NULL,         /*  eb  */
                    0xd9, NULL,         /*  ec  */
                    0xd5, NULL,         /*  ed  */
                    0xd1, NULL,         /*  ee  */
                    0xdd, NULL,         /*  ef  */
                    0xe4, NULL,         /*  f0  */
                    0xb7, NULL,         /*  f1  */
                    0xca, NULL,         /*  f2  */
                    0xc6, NULL,         /*  f3  */
                    0xc2, NULL,         /*  f4  */
                    0xea, NULL,         /*  f5  */
                    0xce, NULL,         /*  f6  */
                    HP_DF_CH, NULL,     /*  f7  */
                    0xd6, NULL,         /*  f8  */
                    0xcb, NULL,         /*  f9  */
                    0xc7, NULL,         /*  fa  */
                    0xc3, NULL,         /*  fb  */
                    0xcf, NULL,         /*  fc  */
                    'y',  0xa8,         /*  fd  */
                    0xf1, NULL,         /*  fe  */
                    0xef, NULL  };       /*  ff  */

/* generic 7-bit translation table */
unsigned char GENERIC7_Trans[] = {
                    HP_DF_CH, NULL,     /*  80  */
                    HP_DF_CH, NULL,     /*  81  */
                    HP_DF_CH, NULL,     /*  82  */
                    HP_DF_CH, NULL,     /*  83  */
                    HP_DF_CH, NULL,     /*  84  */
                    HP_DF_CH, NULL,     /*  85  */
                    HP_DF_CH, NULL,     /*  86  */
                    HP_DF_CH, NULL,     /*  87  */
                    HP_DF_CH, NULL,     /*  88  */
                    HP_DF_CH, NULL,     /*  89  */
                    HP_DF_CH, NULL,     /*  8a  */
                    HP_DF_CH, NULL,     /*  8b  */
                    HP_DF_CH, NULL,     /*  8c  */
                    HP_DF_CH, NULL,     /*  8d  */
                    HP_DF_CH, NULL,     /*  8e  */
                    HP_DF_CH, NULL,     /*  8f  */
                    HP_DF_CH, NULL,     /*  90  */
                    HP_DF_CH, NULL,     /*  91  */
                    HP_DF_CH, NULL,     /*  92  */
                    HP_DF_CH, NULL,     /*  93  */
                    HP_DF_CH, NULL,     /*  94  */
                    HP_DF_CH, NULL,     /*  95  */
                    HP_DF_CH, NULL,     /*  96  */
				    HP_DF_CH, NULL,     /*  97  */
                    HP_DF_CH, NULL,     /*  98  */
                    HP_DF_CH, NULL,     /*  99  */
                    HP_DF_CH, NULL,     /*  9a  */
                    HP_DF_CH, NULL,     /*  9b  */
                    HP_DF_CH, NULL,     /*  9c  */
                    HP_DF_CH, NULL,     /*  9d  */
                    HP_DF_CH, NULL,     /*  9e  */
                    HP_DF_CH, NULL,     /*  9f  */
                    HP_DF_CH, NULL,     /*  a0  */
                    HP_DF_CH, NULL,     /*  a1  */
                    HP_DF_CH, NULL,     /*  a2  */
                    HP_DF_CH, NULL,     /*  a3  */
                    HP_DF_CH, NULL,     /*  a4  */
                    HP_DF_CH, NULL,     /*  a5  */
                    HP_DF_CH, NULL,     /*  a6  */
                    HP_DF_CH, NULL,     /*  a7  */
                    HP_DF_CH, NULL,     /*  a8  */
                    HP_DF_CH, NULL,     /*  a9  */
                    HP_DF_CH, NULL,     /*  aa  */
                    HP_DF_CH, NULL,     /*  ab  */
                    HP_DF_CH, NULL,     /*  ac  */
                    HP_DF_CH, NULL,     /*  ad  */
                    HP_DF_CH, NULL,     /*  ae  */
                    HP_DF_CH, NULL,     /*  af  */
                    HP_DF_CH, NULL,     /*  b0  */
                    HP_DF_CH, NULL,     /*  b1  */
                    HP_DF_CH, NULL,     /*  b2  */
                    HP_DF_CH, NULL,     /*  b3  */
                    HP_DF_CH, NULL,     /*  b4  */
                    HP_DF_CH, NULL,     /*  b5  */
                    HP_DF_CH, NULL,     /*  b6  */
				    HP_DF_CH, NULL,     /*  b7  */
                    HP_DF_CH, NULL,     /*  b8  */
                    HP_DF_CH, NULL,     /*  b9  */
                    HP_DF_CH, NULL,     /*  ba  */
                    HP_DF_CH, NULL,     /*  bb  */
                    HP_DF_CH, NULL,     /*  bc  */
                    HP_DF_CH, NULL,     /*  bd  */
                    HP_DF_CH, NULL,     /*  be  */
                    HP_DF_CH, NULL,     /*  bf  */
                    HP_DF_CH, NULL,     /*  c0  */
                    HP_DF_CH, NULL,     /*  c1  */
                    HP_DF_CH, NULL,     /*  c2  */
                    HP_DF_CH, NULL,     /*  c3  */
                    HP_DF_CH, NULL,     /*  c4  */
                    HP_DF_CH, NULL,     /*  c5  */
                    HP_DF_CH, NULL,     /*  c6  */
                    HP_DF_CH, NULL,     /*  c7  */
                    HP_DF_CH, NULL,     /*  c8  */
                    HP_DF_CH, NULL,     /*  c9  */
                    HP_DF_CH, NULL,     /*  ca  */
                    HP_DF_CH, NULL,     /*  cb  */
                    HP_DF_CH, NULL,     /*  cc  */
                    HP_DF_CH, NULL,     /*  cd  */
                    HP_DF_CH, NULL,     /*  ce  */
                    HP_DF_CH, NULL,     /*  cf  */
                    HP_DF_CH, NULL,     /*  d0  */
                    HP_DF_CH, NULL,     /*  d1  */
                    HP_DF_CH, NULL,     /*  d2  */
                    HP_DF_CH, NULL,     /*  d3  */
                    HP_DF_CH, NULL,     /*  d4  */
                    HP_DF_CH, NULL,     /*  d5  */
                    HP_DF_CH, NULL,     /*  d6  */
				    HP_DF_CH, NULL,     /*  d7  */
                    HP_DF_CH, NULL,     /*  d8  */
                    HP_DF_CH, NULL,     /*  d9  */
                    HP_DF_CH, NULL,     /*  da  */
                    HP_DF_CH, NULL,     /*  db  */
                    HP_DF_CH, NULL,     /*  dc  */
                    HP_DF_CH, NULL,     /*  dd  */
                    HP_DF_CH, NULL,     /*  de  */
                    HP_DF_CH, NULL,     /*  df  */
                    HP_DF_CH, NULL,     /*  e0  */
                    HP_DF_CH, NULL,     /*  e1  */
                    HP_DF_CH, NULL,     /*  e2  */
                    HP_DF_CH, NULL,     /*  e3  */
                    HP_DF_CH, NULL,     /*  e4  */
                    HP_DF_CH, NULL,     /*  e5  */
                    HP_DF_CH, NULL,     /*  e6  */
                    HP_DF_CH, NULL,     /*  e7  */
                    HP_DF_CH, NULL,     /*  e8  */
                    HP_DF_CH, NULL,     /*  e9  */
                    HP_DF_CH, NULL,     /*  ea  */
                    HP_DF_CH, NULL,     /*  eb  */
                    HP_DF_CH, NULL,     /*  ec  */
                    HP_DF_CH, NULL,     /*  ed  */
                    HP_DF_CH, NULL,     /*  ee  */
                    HP_DF_CH, NULL,     /*  ef  */
                    HP_DF_CH, NULL,     /*  f0  */
                    HP_DF_CH, NULL,     /*  f1  */
                    HP_DF_CH, NULL,     /*  f2  */
                    HP_DF_CH, NULL,     /*  f3  */
                    HP_DF_CH, NULL,     /*  f4  */
                    HP_DF_CH, NULL,     /*  f5  */
                    HP_DF_CH, NULL,     /*  f6  */
				    HP_DF_CH, NULL,     /*  f7  */
                    HP_DF_CH, NULL,     /*  f8  */
                    HP_DF_CH, NULL,     /*  f9  */
                    HP_DF_CH, NULL,     /*  fa  */
                    HP_DF_CH, NULL,     /*  fb  */
                    HP_DF_CH, NULL,     /*  fc  */
                    HP_DF_CH, NULL,     /*  fd  */
                    HP_DF_CH, NULL,     /*  fe  */
                    HP_DF_CH, NULL};    /*  ff  */

/* generic 8-bit translation table */
unsigned char GENERIC8_Trans[] = {
                    0x80, NULL,         /*  80  */
                    0x81, NULL,         /*  81  */
                    0x82, NULL,         /*  82  */
                    0x83, NULL,         /*  83  */
                    0x84, NULL,         /*  84  */
                    0x85, NULL,         /*  85  */
                    0x86, NULL,         /*  86  */
                    0x87, NULL,         /*  87  */
                    0x88, NULL,         /*  88  */
                    0x89, NULL,         /*  89  */
                    0x8a, NULL,         /*  8a  */
                    0x8b, NULL,         /*  8b  */
                    0x8c, NULL,         /*  8c  */
                    0x8d, NULL,         /*  8d  */
                    0x8e, NULL,         /*  8e  */
                    0x8f, NULL,         /*  8f  */
                    0x90, NULL,         /*  90  */
                    0x91, NULL,         /*  91  */
                    0x92, NULL,         /*  92  */
                    0x93, NULL,         /*  93  */
                    0x94, NULL,         /*  94  */
                    0x95, NULL,         /*  95  */
                    0x96, NULL,         /*  96  */
				    0x97, NULL,         /*  97  */
                    0x98, NULL,         /*  98  */
                    0x99, NULL,         /*  99  */
                    0x9a, NULL,         /*  9a  */
                    0x9b, NULL,         /*  9b  */
                    0x9c, NULL,         /*  9c  */
                    0x9d, NULL,         /*  9d  */
                    0x9e, NULL,         /*  9e  */
                    0x9f, NULL,         /*  9f  */
                    0xa0, NULL,         /*  a0  */
                    0xa1, NULL,         /*  a1  */
                    0xa2, NULL,         /*  a2  */
                    0xa3, NULL,         /*  a3  */
                    0xa4, NULL,         /*  a4  */
                    0xa5, NULL,         /*  a5  */
                    0xa6, NULL,         /*  a6  */
                    0xa7, NULL,         /*  a7  */
                    0xa8, NULL,         /*  a8  */
                    0xa9, NULL,         /*  a9  */
                    0xaa, NULL,         /*  aa  */
                    0xab, NULL,         /*  ab  */
                    0xac, NULL,         /*  ac  */
                    0xad, NULL,         /*  ad  */
                    0xae, NULL,         /*  ae  */
                    0xaf, NULL,         /*  af  */
                    0xb0, NULL,         /*  b0  */
                    0xb1, NULL,         /*  b1  */
                    0xb2, NULL,         /*  b2  */
                    0xb3, NULL,         /*  b3  */
                    0xb4, NULL,         /*  b4  */
                    0xb5, NULL,         /*  b5  */
                    0xb6, NULL,         /*  b6  */
				    0xb7, NULL,         /*  b7  */
                    0xb8, NULL,         /*  b8  */
                    0xb9, NULL,         /*  b9  */
                    0xba, NULL,         /*  ba  */
                    0xbb, NULL,         /*  bb  */
                    0xbc, NULL,         /*  bc  */
                    0xbd, NULL,         /*  bd  */
                    0xbe, NULL,         /*  be  */
                    0xbf, NULL,         /*  bf  */
                    0xc0, NULL,         /*  c0  */
                    0xc1, NULL,         /*  c1  */
                    0xc2, NULL,         /*  c2  */
                    0xc3, NULL,         /*  c3  */
                    0xc4, NULL,         /*  c4  */
                    0xc5, NULL,         /*  c5  */
                    0xc6, NULL,         /*  c6  */
                    0xc7, NULL,         /*  c7  */
                    0xc8, NULL,         /*  c8  */
                    0xc9, NULL,         /*  c9  */
                    0xca, NULL,         /*  ca  */
                    0xcb, NULL,         /*  cb  */
                    0xcc, NULL,         /*  cc  */
                    0xcd, NULL,         /*  cd  */
                    0xce, NULL,         /*  ce  */
                    0xcf, NULL,         /*  cf  */
                    0xd0, NULL,         /*  d0  */
                    0xd1, NULL,         /*  d1  */
                    0xd2, NULL,         /*  d2  */
                    0xd3, NULL,         /*  d3  */
                    0xd4, NULL,         /*  d4  */
                    0xd5, NULL,         /*  d5  */
                    0xd6, NULL,         /*  d6  */
				    0xd7, NULL,         /*  d7  */
                    0xd8, NULL,         /*  d8  */
                    0xd9, NULL,         /*  d9  */
                    0xda, NULL,         /*  da  */
                    0xdb, NULL,         /*  db  */
                    0xdc, NULL,         /*  dc  */
                    0xdd, NULL,         /*  dd  */
                    0xde, NULL,         /*  de  */
                    0xdf, NULL,         /*  df  */
                    0xe0, NULL,         /*  e0  */
                    0xe1, NULL,         /*  e1  */
                    0xe2, NULL,         /*  e2  */
                    0xe3, NULL,         /*  e3  */
                    0xe4, NULL,         /*  e4  */
                    0xe5, NULL,         /*  e5  */
                    0xe6, NULL,         /*  e6  */
                    0xe7, NULL,         /*  e7  */
                    0xe8, NULL,         /*  e8  */
                    0xe9, NULL,         /*  e9  */
                    0xea, NULL,         /*  ea  */
                    0xeb, NULL,         /*  eb  */
                    0xec, NULL,         /*  ec  */
                    0xed, NULL,         /*  ed  */
                    0xee, NULL,         /*  ee  */
                    0xef, NULL,         /*  ef  */
                    0xf0, NULL,         /*  f0  */
                    0xf1, NULL,         /*  f1  */
                    0xf2, NULL,         /*  f2  */
                    0xf3, NULL,         /*  f3  */
                    0xf4, NULL,         /*  f4  */
                    0xf5, NULL,         /*  f5  */
                    0xf6, NULL,         /*  f6  */
				    0xf7, NULL,         /*  f7  */
                    0xf8, NULL,         /*  f8  */
                    0xf9, NULL,         /*  f9  */
                    0xfa, NULL,         /*  fa  */
                    0xfb, NULL,         /*  fb  */
                    0xfc, NULL,         /*  fc  */
                    0xfd, NULL,         /*  fd  */
                    0xfe, NULL,         /*  fe  */
                    0xff, NULL};        /*  ff  */

/* ECMA-94 translation table */
unsigned char ECMA94_Trans[] = {
                    0x80, NULL,         /*  80  */
                    0x81, NULL,         /*  81  */
                    0x82, NULL,         /*  82  */
                    0x83, NULL,         /*  83  */
                    0x84, NULL,         /*  84  */
                    0x85, NULL,         /*  85  */
                    0x86, NULL,         /*  86  */
                    0x87, NULL,         /*  87  */
                    0x88, NULL,         /*  88  */
                    0x89, NULL,         /*  89  */
                    0x8a, NULL,         /*  8a  */
                    0x8b, NULL,         /*  8b  */
                    0x8c, NULL,         /*  8c  */
                    0x8d, NULL,         /*  8d  */
                    0x8e, NULL,         /*  8e  */
                    0x8f, NULL,         /*  8f  */
                    0x90, NULL,         /*  90  */
                    0x60, NULL,         /*  91  */
                    0x27, NULL,         /*  92  */
                    0x93, NULL,         /*  93  */
                    0x94, NULL,         /*  94  */
                    0x95, NULL,         /*  95  */
                    0x96, NULL,         /*  96  */
				    0x97, NULL,         /*  97  */
                    0x98, NULL,         /*  98  */
                    0x99, NULL,         /*  99  */
                    0x9a, NULL,         /*  9a  */
                    0x9b, NULL,         /*  9b  */
                    0x9c, NULL,         /*  9c  */
                    0x9d, NULL,         /*  9d  */
                    0x9e, NULL,         /*  9e  */
                    0x9f, NULL,         /*  9f  */
                    0xa0, NULL,         /*  a0  */
                    0xa1, NULL,         /*  a1  */
                    0xa2, NULL,         /*  a2  */
                    0xa3, NULL,         /*  a3  */
                    0xa4, NULL,         /*  a4  */
                    0xa5, NULL,         /*  a5  */
                    0xa6, NULL,         /*  a6  */
                    0xa7, NULL,         /*  a7  */
                    0xa8, NULL,         /*  a8  */
                    0xa9, NULL,         /*  a9  */
                    0xaa, NULL,         /*  aa  */
                    0xab, NULL,         /*  ab  */
                    0xac, NULL,         /*  ac  */
                    0xad, NULL,         /*  ad  */
                    0xae, NULL,         /*  ae  */
                    0xaf, NULL,         /*  af  */
                    0xb0, NULL,         /*  b0  */
                    0xb1, NULL,         /*  b1  */
                    0xb2, NULL,         /*  b2  */
                    0xb3, NULL,         /*  b3  */
                    0xb4, NULL,         /*  b4  */
                    0xb5, NULL,         /*  b5  */
                    0xb6, NULL,         /*  b6  */
				    0xb7, NULL,         /*  b7  */
                    0xb8, NULL,         /*  b8  */
                    0xb9, NULL,         /*  b9  */
                    0xba, NULL,         /*  ba  */
                    0xbb, NULL,         /*  bb  */
                    0xbc, NULL,         /*  bc  */
                    0xbd, NULL,         /*  bd  */
                    0xbe, NULL,         /*  be  */
                    0xbf, NULL,         /*  bf  */
                    0xc0, NULL,         /*  c0  */
                    0xc1, NULL,         /*  c1  */
                    0xc2, NULL,         /*  c2  */
                    0xc3, NULL,         /*  c3  */
                    0xc4, NULL,         /*  c4  */
                    0xc5, NULL,         /*  c5  */
                    0xc6, NULL,         /*  c6  */
                    0xc7, NULL,         /*  c7  */
                    0xc8, NULL,         /*  c8  */
                    0xc9, NULL,         /*  c9  */
                    0xca, NULL,         /*  ca  */
                    0xcb, NULL,         /*  cb  */
                    0xcc, NULL,         /*  cc  */
                    0xcd, NULL,         /*  cd  */
                    0xce, NULL,         /*  ce  */
                    0xcf, NULL,         /*  cf  */
                    0xd0, NULL,         /*  d0  */
                    0xd1, NULL,         /*  d1  */
                    0xd2, NULL,         /*  d2  */
                    0xd3, NULL,         /*  d3  */
                    0xd4, NULL,         /*  d4  */
                    0xd5, NULL,         /*  d5  */
                    0xd6, NULL,         /*  d6  */
				    0xd7, NULL,         /*  d7  */
                    0xd8, NULL,         /*  d8  */
                    0xd9, NULL,         /*  d9  */
                    0xda, NULL,         /*  da  */
                    0xdb, NULL,         /*  db  */
                    0xdc, NULL,         /*  dc  */
                    0xdd, NULL,         /*  dd  */
                    0xde, NULL,         /*  de  */
                    0xdf, NULL,         /*  df  */
                    0xe0, NULL,         /*  e0  */
                    0xe1, NULL,         /*  e1  */
                    0xe2, NULL,         /*  e2  */
                    0xe3, NULL,         /*  e3  */
                    0xe4, NULL,         /*  e4  */
                    0xe5, NULL,         /*  e5  */
                    0xe6, NULL,         /*  e6  */
                    0xe7, NULL,         /*  e7  */
                    0xe8, NULL,         /*  e8  */
                    0xe9, NULL,         /*  e9  */
                    0xea, NULL,         /*  ea  */
                    0xeb, NULL,         /*  eb  */
                    0xec, NULL,         /*  ec  */
                    0xed, NULL,         /*  ed  */
                    0xee, NULL,         /*  ee  */
                    0xef, NULL,         /*  ef  */
                    0xf0, NULL,         /*  f0  */
                    0xf1, NULL,         /*  f1  */
                    0xf2, NULL,         /*  f2  */
                    0xf3, NULL,         /*  f3  */
                    0xf4, NULL,         /*  f4  */
                    0xf5, NULL,         /*  f5  */
                    0xf6, NULL,         /*  f6  */
				    0xf7, NULL,         /*  f7  */
                    0xf8, NULL,         /*  f8  */
                    0xf9, NULL,         /*  f9  */
                    0xfa, NULL,         /*  fa  */
                    0xfb, NULL,         /*  fb  */
                    0xfc, NULL,         /*  fc  */
                    0xfd, NULL,         /*  fd  */
                    0xfe, NULL,         /*  fe  */
                    0xff, NULL};        /*  ff  */

/* this table is different in that it translates the whole character
 * set, but allows only one byte translations.	Same length.
 */
unsigned char MATH8_Trans[] = {
/*	    x0	    1	    2	    3	    4	    5	    6	    7 */
/* 000 */   127,    127,    127,    127,    127,    127,    127,    127,
/* 010 */   127,    127,    127,    127,    127,    127,    127,    127,
/* 020 */   127,    127,    127,    127,    127,    127,    127,    127,
/* 030 */   127,    127,    127,    127,    127,    127,    127,    127,
/* 040 */   32,     127,    177,    127,    178,    127,    127,    212,
/* 050 */   40,     41,     238,    43,     44,     45,     46,     47,
/* 060 */   48,     49,     50,     51,     52,     53,     54,     55,
/* 070 */   56,     57,     127,    127,    60,     61,     62,     127,
/* 100 */   239,    65,     66,     86,     68,     69,     85,     67,
/* 110 */   71,     73,     121,    74,     75,     76,     77,     79,
/* 120 */   80,     72,     81,     82,     83,     127,    91,     88,
/* 130 */   78,     87,     70,     127,    64,     127,    180,    95,
/* 140 */   176,    97,     98,     118,    100,    101,    117,    99,
/* 150 */   103,    105,    122,    106,    107,    108,    109,    111,
/* 160 */   112,    104,    113,    114,    115,    116,    123,    120,
/* 170 */   110,    119,    102,    127,    246,    127,    127,    127,
/* 200 */   127,    127,    127,    127,    127,    127,    127,    127,
/* 210 */   127,    127,    127,    127,    127,    127,    127,    127,
/* 220 */   127,    127,    127,    127,    127,    127,    127,    127,
/* 230 */   127,    127,    127,    127,    127,    127,    127,    127,
/* 240 */   160,    84,     39,     92,     235,    36,     127,    127,
/* 250 */   127,    127,    127,    170,    164,    161,    102,    163,
/* 260 */   35,     254,    34,     94,     42,     38,     90,     203,
/* 270 */   37,     93,     125,    63,     127,    246,    236,    127,
/* 300 */   217,    221,    222,    127,    194,    192,    216,    182,
/* 310 */   181,    187,    191,    188,    186,    190,    183,    185,
/* 320 */   215,    89,     127,    127,    127,    180,    33,     202,
/* 330 */   200,    197,    198,    172,    168,    165,    166,    167,
/* 340 */   127,    252,    127,    127,    127,    82,     225,    245,
/* 350 */   228,    224,    246,    225,    226,    227,    228,    245,
/* 360 */   32,     249,    213,    229,    245,    231,    242,    245,
/* 370 */   244,    240,    246,    241,    242,    243,    244,    127  };

