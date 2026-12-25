#---------------------------------------------------------------------#
# FILE: RESTIGA.MAK                                                   #
#                                                                     #
# Make file for TIGA Windows 3.1 driver                               #
#                                                                     #
# Updated: 12/04/91 - JGL                                             #
#---------------------------------------------------------------------#

config.obj:     config.asm
    masm -v-z-t-b63 config;

config.bin:     config.obj
    link config;
    exe2bin config
    del config.exe

configl2.obj:     configl2.asm
    masm -v-z-t-b63 configl2;

configl2.bin:     configl2.obj
    link configl2;
    exe2bin configl2
    del configl2.exe

configh1.obj:     configh1.asm
    masm -v-z-t-b63 configh1;

configh1.bin:     configh1.obj
    link configh1;
    exe2bin configh1
    del configh1.exe

colortab.obj:  colortab.asm
    masm -v-z-t-b63 colortab;

colortab.bin:  colortab.obj
    link colortab;
    exe2bin colortab
    del colortab.exe

fonts.obj:      fonts.asm
    masm -v -z -t -b63 fonts;

fonts.bin:      fonts.obj
    link fonts;
    exe2bin fonts
    del fonts.exe

mconfig.obj:     mconfig.asm
    masm -v-z-t-b63 mconfig;

mconfig.bin:     mconfig.obj
    link mconfig;
    exe2bin mconfig
    del mconfig.exe

mclrtab.obj:  mclrtab.asm
    masm -v-z-t-b63 mclrtab;

mclrtab.bin:  mclrtab.obj
    link mclrtab;
    exe2bin mclrtab
    del mclrtab.exe

lconfig.obj:     lconfig.asm
    masm -v-z-t-b63 lconfig;

lconfig.bin:     lconfig.obj
    link lconfig;
    exe2bin lconfig
    del lconfig.exe

lclrtab.obj:  lclrtab.asm
    masm -v-z-t-b63 lclrtab;

lclrtab.bin:  lclrtab.obj
    link lclrtab;
    exe2bin lclrtab
    del lclrtab.exe

tiga.res:       tiga.rc                                         \
                normal.cur  ibeam.cur   wait.cur    cross.cur   \
                up.cur      size.cur    icon.cur    sample.ico  \
                hand.ico    ques.ico    bang.ico    note.ico    \
                config.bin  fonts.bin   colortab.bin		    \
                mconfig.bin mclrtab.bin	lconfig.bin lclrtab.bin
     rc -r tiga.rc
