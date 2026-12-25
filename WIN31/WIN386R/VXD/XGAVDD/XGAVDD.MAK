###############################################################################
#           The Definition Block                                              #
#               Used To Tell Make Where Everything Is To Be Found             #
###############################################################################
R=. # Relative Root Directory For The Build
###
A=$(R)\ASM # Relative Assembler File Directory
I=$(R)\INCLUDE # Relative Include File Directory
O=$(R)\OBJ # Relative Object File Directory
L=$(R)\LST # Relative List File Directory
C=$(R)\CRF # Relative Cross Reference File Directory
Lib=$(R)\LIB # Relative Library Directory
###
AF=$(@B)    # Assembler Source File Name
LF=NUL   # List File Name
CF=NUL   # Xref File Name
OF=$(@B)    # Object File Name
###
# comment this definition out with a "#", if building a non-debugging version
# Debug=-DDEBUG -DFILE=$*
Version=-DEWAY -DVGA
# Warnings=-w2
Mflags= -p -Mx $(ListIt) $(Warnings) $(Version) $(Debug)     # Assembler Flags
Ml=-Ml                     # Very Odd Assembler Flag # Quirky Asm Flags
#
#   Zi - CodeView Info                               # Describe The Flags
#   z  - Display Error Lines
#   t  - Supress Messages On Success
#   n  - Supress Tabls In Listings
#   b  - Set The Buffer Size
#   p  - Check For Impure Code
#   Ml - May Symbols Case Sensitive
#
Assemble=Masm5 $(A)\$(AF),$(O)\$(OF),$(L)\$(LF),$(C)\$(CF)  # Assembler Command
NOTE_FAILURES= ; >> $(R)\FAILURES                          # Redirection Op.
Build_Start= Echo Building $* >> $(R)\FAILURES             # Mark Build Start
Build_End= Echo $* Build Complete >> $(R)\FAILURES         # Mark Build End
#
# international mode
LANGFILE=vddmsg.asm
LANGBIN=vddmsg.obj
!IFNDEF LANG
RES_DIR=$(A)\messages\usa
!ELSE
RES_DIR=$(INTL_SRC)\$(LANG)\win386\vxd\xgavdd
!ENDIF

OBJ= $(O)\vddsave.obj $(O)\vddctl.obj $(O)\vddeway.obj $(O)\vdddata.obj \
     $(O)\vddinit.obj $(O)\vddint.obj $(O)\vddmem.obj $(O)\vddmsg.obj \
     $(O)\vddproc.obj $(O)\vddstate.obj $(O)\vddsvc.obj $(O)\vddtio.obj $(O)\vddvga.obj

###############################################################################
#                                                                             #
#                The Make Code To Build The Object Files                      #
#                                                                             #
###############################################################################

# target

# international mode
!IFNDEF LANG
all: Always A-done
!ELSE
all: Always A-intl
!ENDIF

# international mode

$(A)\$(LANGFILE): $(RES_DIR)\$(@F)
                  copy $(RES_DIR)\$(@F) $(A)\$(@F)

$(O)\vddsave.obj : $(A)\vddsave.asm $(I)\debug.inc $(I)\vga.inc \
         $(I)\vddgrb.inc $(I)\vdd.inc $(I)\shell.inc \
         $(I)\shellfsc.inc $(I)\ega.inc $(I)\vmdaega.inc \
         $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddctl.obj : $(A)\vddctl.asm $(I)\debug.inc $(I)\pageswap.inc \
         $(I)\ega.inc $(I)\vmdaega.inc $(I)\vdd.inc \
         $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddeway.obj: $(A)\vddeway.asm $(A)\vddsetup.asm $(I)\debug.inc \
         $(I)\xequ.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vdddata.obj : $(A)\vdddata.asm $(I)\ega.inc $(I)\vmdaega.inc \
         $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddinit.obj : $(A)\vddinit.asm $(I)\debug.inc $(I)\vdd2.inc \
         $(I)\vdd.inc $(I)\ega.inc $(I)\vmdaega.inc \
         $(I)\vmm.inc $(A)\vddsetup.asm
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddint.obj : $(A)\vddint.asm $(I)\debug.inc $(I)\ega.inc \
         $(I)\vmdaega.inc $(I)\vdd.inc $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddmem.obj : $(A)\vddmem.asm $(I)\debug.inc $(I)\ega.inc \
         $(I)\vmdaega.inc $(I)\pageswap.inc $(I)\vdd.inc \
         $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddmsg.obj : $(A)\vddmsg.asm $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddproc.obj : $(A)\vddproc.asm $(I)\debug.inc \
         $(I)\vddgrb.inc $(I)\shell.inc $(I)\shellfsc.inc \
         $(I)\ega.inc $(I)\vmdaega.inc $(I)\vdd.inc \
         $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddstate.obj : $(A)\vddstate.asm $(I)\debug.inc $(I)\ega.inc \
         $(I)\vmdaega.inc $(I)\vdd.inc $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddsvc.obj : $(A)\vddsvc.asm $(I)\debug.inc $(I)\shell.inc \
         $(I)\shellfsc.inc $(I)\ega.inc $(I)\vmdaega.inc \
         $(I)\vdd.inc $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddtio.obj : $(A)\vddtio.asm $(I)\vga.inc $(I)\debug.inc \
         $(I)\vdd.inc $(I)\ega.inc $(I)\vmdaega.inc \
         $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vddvga.obj : $(A)\vddvga.asm $(I)\vga.inc $(I)\debug.inc \
         $(I)\ega.inc $(I)\vmdaega.inc $(I)\vmm.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

###############################################################################
#  The Make Code To Link Objects Together                                     #
#                                                                             #
###############################################################################

Always:
       del failures

A-done: $(OBJ)
        cd $(O)
        link386 @..\xgavdd.lnk
         cd ..\Lib
        addhdr xgavdd.386
        mapsym32 xgavdd
#        copy xgavdd.386 c:\windows\system
#        copy xgavdd.sym c:\windows\system
        cd..
        type failures

A-intl: iclean $(OBJ)
         cd $(O)
        link386 @..\xgavdd.lnk
         cd ..\Lib
        addhdr xgavdd.386
        cd..
        type failures
        IF EXIST $(A)\$(LANGFILE) ERASE $(A)\$(LANGFILE)

iclean:
       IF EXIST $(A)\$(LANGFILE) ERASE $(A)\$(LANGFILE)
       IF EXIST $(O)\$(LANGBIN) ERASE $(O)\$(LANGBIN) 
