/*
    File:       sfnt_en.h

    Written by: Mike Reed

    Copyright:  c 1989-1990 by Apple Computer, Inc., all rights reserved.

    Change History (most recent first):

        <8+>     7/16/90    MR      Fixed INTEL version of tag_GlyphData
         <8>     7/16/90    MR      Conditionalize redefinition of script codes
         <7>     7/13/90    MR      Conditionalize enums to allow for byte-reversal on INTEL chips
         <6>     6/30/90    MR      Remove tag reference to 'mvt ' and 'cryp'
         <4>     6/26/90    MR      Add all script codes, with SM naming conventions
         <3>     6/20/90    MR      Change tag enums to #defines to be ansi-correct
         <2>      6/1/90    MR      Add postscript name to sfnt_NameIndex and 'post' to tags.
    To Do:
*/

#ifndef SFNT_ENUNS

typedef enum {
    plat_Unicode,
    plat_Macintosh,
    plat_ISO,
    plat_MS
} sfnt_PlatformEnum;

#ifndef smRoman
typedef enum {
    smRoman,
    smJapanese,
    smTradChinese,
    smChinese = smTradChinese,
    smKorean,
    smArabic,
    smHebrew,
    smGreek,
    smCyrillic,
    smRussian = smCyrillic,
    smRSymbol,
    smDevanagari,
    smGurmukhi,
    smGujarati,
    smOriya,
    smBengali,
    smTamil,
    smTelugu,
    smKannada,
    smMalayalam,
    smSinhalese,
    smBurmese,
    smKhmer,
    smThai,
    smLaotian,
    smGeorgian,
    smArmenian,
    smSimpChinese,
    smTibetan,
    smMongolian,
    smGeez,
    smEthiopic = smGeez,
    smAmharic = smGeez,
    smSlavic,
    smEastEurRoman = smSlavic,
    smVietnamese,
    smExtArabic,
    smSindhi = smExtArabic,
    smUninterp
} sfnt_ScriptEnum;
#endif

typedef enum {
    lang_English,
    lang_French,
    lang_German,
    lang_Italian,
    lang_Dutch,
    lang_Swedish,
    lang_Spanish,
    lang_Danish,
    lang_Portuguese,
    lang_Norwegian,
    lang_Hebrew,
    lang_Japanese,
    lang_Arabic,
    lang_Finnish,
    lang_Greek,
    lang_Icelandic,
    lang_Maltese,
    lang_Turkish,
    lang_Yugoslavian,
    lang_Chinese,
    lang_Urdu,
    lang_Hindi,
    lang_Thai
} sfnt_LanguageEnum;

typedef enum {
    name_Copyright,
    name_Family,
    name_Subfamily,
    name_UniqueName,
    name_FullName,
    name_Version,
    name_Postscript
} sfnt_NameIndex;

typedef long sfnt_TableTag;

#ifndef INTEL

#define tag_FontHeader          'head'
#define tag_HoriHeader          'hhea'
#define tag_IndexToLoc          'loca'
#define tag_MaxProfile          'maxp'
#define tag_ControlValue        'cvt '
#define tag_PreProgram          'prep'
#define tag_GlyphData           'glyf'
#define tag_HorizontalMetrics   'hmtx'
#define tag_CharToIndexMap      'cmap'
#define tag_Kerning             'kern'
#define tag_HoriDeviceMetrics   'hdmx'
#define tag_NamingTable         'name'
#define tag_FontProgram         'fpgm'
#define tag_Postscript          'post'
#define tag_Editor0             'edt0'
#define tag_Editor1             'edt1'
#define tag_LSTH                'LTSH'
#define tag_Vdmx		'VDMX'

#else

#define tag_FontHeader          0x64616568        /* 'head' */
#define tag_HoriHeader          0x61656868        /* 'hhea' */
#define tag_IndexToLoc          0x61636f6c        /* 'loca' */
#define tag_MaxProfile          0x7078616d        /* 'maxp' */
#define tag_ControlValue        0x20747663        /* 'cvt ' */
#define tag_PreProgram          0x70657270        /* 'prep' */
#define tag_GlyphData           0x66796c67        /* 'glyf' */
#define tag_HorizontalMetrics   0x78746d68        /* 'hmtx' */
#define tag_CharToIndexMap      0x70616d63        /* 'cmap' */
#define tag_FontProgram         0x6d677066        /* 'fpgm' */
#define tag_Postscript          0x74736f70        /* 'post' */

#define tag_Editor0             0x30746465        /* 'edt0' */
#define tag_Editor1             0x31476465        /* 'edt1' */
#define tag_OS_2                0x322f534f        /* 'OS/2' */
#define tag_Kerning             0x6e72656b        /* 'kern' */
#define tag_Encryption          0x70797263        /* 'cryp' */
#define tag_NamingTable         0x656d616e        /* 'name' */
#define tag_HoriDeviceMetrics   0x786d6468        /* 'hdmx' */
#define tag_LinearThreeshold    0x4853544c        /* 'LTSH' */
#define tag_Vdmx		0x584d4456	  /* 'VDMX' */

#endif      /* intel */

#endif      /* not sfnt_enums */

#define SFNT_ENUMS
