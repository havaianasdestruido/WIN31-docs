#  Terminal ver. 3.00   Make file dependencies
# International mods
# NOTE INTL_SRC, INTL_EXE and LANG are external macros set by international

!IFNDEF LANG
RES_DIR=.\messages\usa
!ELSE
RES_DIR=$(INTL_SRC)\$(LANG)\apps\terminal
EXE_DIR=$(INTL_EXE)
!ENDIF

ERASE=COMMAND /C ERASE $*.
OBJ= 

!ifdef OS2
CL=CL -c -AM -G2sw -Os -Zpe -FPa /Fo$@ -DOS2
RCFLAGS=-DOS2
!else
CL=CL -c -AM -Gsw -Os -Zpe -FPa /Fo$@ -I.
RCFLAGS=
!endif

!ifdef DEBUG
CL_CVW=CL -d -c -u -AM -Gsw -Od -Zipe /Fo$@ -FPa
LFLAGS=$(LFLAGS)/CO
!else
CL_CVW=$(CL)
!endif

#CL_SYMDEB=CL -d -c -u -AM -Gsw -Od -Zpde /Fo$@ -FPa

MASM=MASM -I\WIN30\LIB $*,$@;

#International mods
!IFNDEF LANG
target:  terminal.exe
!ELSE
target: terminal.$(LANG)
!ENDIF

#
#  Make the terminal emulation resources
#

TRMVT52.BIN: TRMVT52.ASM
   MASM $*;
   LINK $*;
   EXE2BIN $*.EXE $@
   ERASE $*.EXE
   ERASE $*.OBJ

TRMVT100.BIN: TRMVT100.ASM
   MASM $*;
   LINK $*;
   EXE2BIN $*.EXE $@
   ERASE $*.EXE
   ERASE $*.OBJ

TRMTTY.BIN: $*.ASM
   MASM $*;
   LINK $*;
   EXE2BIN $*.EXE $@
   ERASE $*.EXE
   ERASE $*.OBJ

#
#  Combine resources to create DYNACOMM.RES
#
#International mods
!IFNDEF LANG
dynacomm.rc : $(RES_DIR)\dynacomm.rc $(RES_DIR)\terminal.rcv
    copy $(RES_DIR)\dynacomm.rc
    copy $(RES_DIR)\terminal.rcv

fileopen.rc : $(RES_DIR)\fileopen.rc
    copy $(RES_DIR)\fileopen.rc

DYNACOMM.RES: DYNACOMM.RC trmvt52.bin trmvt100.bin trmtty.bin DCRC.h fileopen.rc
   rc $(RCFLAGS) -r DYNACOMM.RC
!ELSE
DYNACOMM.RES: $(RES_DIR)\dynacomm.res
    copy $(RES_DIR)\dynacomm.res
!ENDIF
   
#
#  Make OBJs out of 'C' source files
#

$(OBJ)CONNECT.OBJ: $*.C
   $(CL_CVW) -NT _$* $*.C

$(OBJ)INITCODE.OBJ: $*.C
   $(CL_CVW) -NT _$* $*.C

$(OBJ)WINMAIN.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)WNDPROC.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)CHRPAINT.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)DATESTUF.OBJ: $*.C winrev.h
   $(CL) -NT _$* $*.C

$(OBJ)DCUTIL1.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)DCUTIL2.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)DCUTIL3.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)DOFILE.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)FILEOPEN.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)ICON.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)KERMIT.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)KEYBOARD.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)MDMUTIL.OBJ: $*.C
   $(CL_CVW) -NT _$* $*.C

$(OBJ)MENUS.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)MESSAGES.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)MODEMINP.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)PHONE.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)PRINTFIL.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)RCVBFILE.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)RDMODEM.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)SCROLL.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)SERIAL.OBJ: $*.C
   $(CL_CVW) -NT _$* $*.C

$(OBJ)SETTINGS.OBJ: $*.C
   $(CL_CVW) -NT _$* $*.C

$(OBJ)SHOWSTAT.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)SNDBFILE.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)TERM.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)TERMFILE.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)TEXTXFER.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)TRMSPCL.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)TSKCTRL.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)XFERUTIL.OBJ: $*.C
   $(CL) -NT _$* $*.C

$(OBJ)XMODEM.OBJ: $*.C
   $(CL) -NT _$* $*.C


#
#  Make OBJ out of assembly source code
#

$(OBJ)_DCUTIL0.OBJ: $*.ASM
   $(MASM)

terminal.exe:   INITCODE.obj    WINMAIN.obj     WNDPROC.obj     CHRPAINT.obj \
                DCUTIL1.obj     DCUTIL2.obj     DCUTIL3.obj     DOFILE.obj   \
                FILEOPEN.obj    ICON.obj        KERMIT.obj      KEYBOARD.obj \
                MDMUTIL.obj     MENUS.obj       MESSAGES.obj    MODEMINP.obj \
                PHONE.obj       PRINTFIL.obj    RCVBFILE.obj    RDMODEM.obj  \
                SCROLL.obj      SERIAL.obj      SETTINGS.obj    SHOWSTAT.obj \
                SNDBFILE.obj    TERM.obj        TERMFILE.obj    TEXTXFER.obj \
                TRMSPCL.obj     TSKCTRL.obj     XFERUTIL.obj    CONNECT.obj  \
                XMODEM.obj      _DCUTIL0.obj    dynacomm.res    datestuf.obj
        echo  > CON:
        echo linking (i'm slow - be patient) > CON:
        link $(LFLAGS) /MAP @DYNACOMM.LNK
        echo  > CON:
        mapsym terminal
        echo rc > CON:
        rc $(RCFLAGS) dynacomm.res terminal.exe
!       ifdef OS2
        exehdr /newfiles terminal.exe
!       endif

#International mods
iclean:
    del *.res
    del *.rc

terminal.$(LANG) : iclean dynacomm.res
    copy $(EXE_DIR)\terminal.exe terminal.$(LANG)
    rc $(RCFLAGS) dynacomm.res terminal.$(LANG)
