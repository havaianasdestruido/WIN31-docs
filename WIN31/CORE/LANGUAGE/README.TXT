This directory contains all the files needed to create
the Language drivers for Windows 3.x.

The way to create a new language driver is:

1. Create a new Language table LANGxxx.tbl with the
   appropiate values for that language.

2. Add an entry in the makefile to produce the Language
   driver.

3. In the case of Special cases, create the "Special Characters" table
   at the beginning of the file LANGxxx.tbl.


IMPORTANT NOTE:  Because the way the file LANGxxx.tbl is parsed to
                 create the final tables, IT IS NOT VALID TO DEFINE
                 COMMA AS ','.  Instead define COMMA  EQU  ',' and then
                 use COMMA in the table.


There are some compilation flags to be aware of:

SPECIALCHR - This flag is used to enable the code that handles
             special cases for sorting.  Examples of these cases
             are:  Spanish "ch" sorts as one character between
             "c" and "d".  German "á" (greek beta) sorts as "ss".

Once SPECIALCHR is enabled, some of the following flags have to be used.

EXPAND1 - Code that enables the use of the function ExpandA in the Special
          Characters Table (SpecialTab).  This function expands one character
          into two characters.  This function is used for characters like
          German ss (á) or French ae (‘).

COMPRESS1 - Code that enables the use of the function CompressA in the Special
            Characters Table (SpecialTab).  This function compress two
            characters into an "unknown" character.  This function is used
            for the Spanish letters Ch and Ll.  Ch sorts between C and D, and
            Ll sorts between L and M.

COMPRESS2 - Code that enables the use of the function CompressB in the Special
            Characters Table (SpecialTab).  This function compress two
            characters into a "known" character.  This function is used
            for the characters like Duch ij that maps to 'y'.

The rest of the flags are:

(For future use.  It is not implemented yet)
NOLOWTBL - No lowercase table is needed because the lowercase
           conversion is done by substracting a constant to
           the uppercase value.  Using this flag makes the
           code slower but smaller.

(For future use.  It is not implemented yet)
NOUPPTBL - No uppercase table is needed because the uppercase
           conversion is done by adding a constant to the
           lowercase value.



The structure of the tables is as follows (Look at any of the LANGxxx.tbl files)


For the normal Language Table:

Start   LangTab

LangStruct  <Sorting Order, Lowercase, Uppercase, Secondary Weight + Flags>


LangStruct  <NonLetter + 95, "'", "'",>
LangStruct  <   Letter +  0, 'a', 'A', Weight2_8 + fAlpha + fLower>
      .
      .
      .

End     LangTab


For the special characters Table:

labelB  SpecialTab

    SpecialStruct   <'c', 'h', 'H', 1, codeOFFSET CompressA> ;'ch' and 'cH'
    SpecialStruct   <'C', 'h', 'H', 1, codeOFFSET CompressA> ;'Ch' and 'CH'
    SpecialStruct   <'l', 'l', 'L', 1, codeOFFSET CompressA> ;'ll' and 'lL'
    SpecialStruct   <'L', 'l', 'L', 1, codeOFFSET CompressA> ;'Ll' and 'LL'
    SpecialStruct   <'i', 'j', 'J', 'y', codeOFFSET CompressB> ;'ij' and 'iJ'
    SpecialStruct   <'I', 'j', 'J', 'Y', codeOFFSET CompressB> ;'Ij' and 'IJ'
    SpecialStruct   <0dfh, 's', 's', , codeOFFSET ExpandA> ; German 'ss' (á)
    SpecialStruct   <0c6h, 'A', 'E', , codeOFFSET ExpandA> ; French 'AE' (’)
    SpecialStruct   <0e6h, 'a', 'e', , codeOFFSET ExpandA> ; French 'ae' (‘)

labelB  SpecialEnd
