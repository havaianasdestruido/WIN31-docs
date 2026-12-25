#==============================================================================
#
# NAME: XGA.MAK
#
# DESCRIPTION: Make file for WINDOWS XGA Display Driver.
#
# CHANGE HISTORY:
#
#    09/18/91 <KJE> - Modified to encorporate changes to allow
#                     Multi-Resolution support to be built into one XGA
#                     Display Driver (.DRV) file.
#
#==============================================================================

BLD=.

R=.                             # Relative Root Directory For The Build
###
A=$(R)\ASM                      # Relative Assembler File Directory
I=$(R)\INC                      # Relative Include File Directory
O=$(R)\OBJ                      # Relative Object File Directory
L=$(R)\LST                      # Relative List File Directory
C=$(R)\CRF                      # Relative Cross Reference File Directory
Lib=$(R)\LIB                    # Relative Library Directory
###
AF=$*                           # Assembler Source File Name
LF=NUL                          # List File Name, NUL value meant TRAP 0D !!
CF=NUL                          # Xref File Name, NUL value meant TRAP 0D !!
OF=$*                           # Object File Name
###
Xgrp= $(I)\xdata.inc $(I)\xequ.inc $(I)\xmac.inc    # Commonly Used Includes
Cmac= $(I)\cmacros.inc
XGdi= $(I)\XGdiDefs.inc
Gdi = $(I)\gdiDefs.inc
DMQS=$(I)\dmqsstrc.inc $(I)\dmqsdata.inc $(I)\dmqsequ.inc $(I)\dmqsinit.inc
GenFunc=$(I)\file.inc $(I)\message.inc $(I)\errcode.inc $(I)\string.inc $(I)\memory.inc
###
MFLAGS= -z-t-b63-p         # Assembler Flags         # Standard Asm Flags
Ml=-Ml                     # Very Odd Assembler Flag # Quirky Asm Flags
#MFLAGS=-I$(I) -z -t -b63 -p -dDEBUG  # Assembler Flags
#Ml=-Ml -dDEBUG                       # Very Odd Assembler Flag
#
#  Followig are descriptions for the
#   Zi - CodeView info
#   z  - Display error lines
#   t  - Supress messages on success
#   n  - Supress tables in listings
#   b  - Set the memory buffer size for assembles to max (63K)
#   p  - Check for impure code
#   Ml - Make symbols case sensitive
#   I  - Set include path (before the INCLUDE environment variable).
#
ASSEMBLE=masm $(A)\$(AF),$(O)\$(OF),$(LF),$(CF)               # Assembler Command
NOTE_FAILURES= ; >> $(BLD)\FAILURES                      # Redirection Op.
RESET_FAILURES=Echo BEGINING NEW BUILD > $(BLD)\FAILURES
BUILD_START= Echo $* - Build started >> $(BLD)\FAILURES  # Mark Build Start
BUILD_END= Echo $* - Build ended   >> $(BLD)\FAILURES    # Mark Build End

#==============================================================================
# Build The Object Files
#==============================================================================

# <D31>
AlwaysDone:
    $(RESET_FAILURES)

$(O)\sswitch.obj:  $(A)\sswitch.asm $(XGdi) $(Cmac) $(Xgrp)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\rld.obj:  $(A)\rld.asm $(I)\rlebitm.inc $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\dibtoscr.obj:  $(A)\dibtoscr.asm $(I)\dibdefs.inc      \
                    $(I)\gditype.inc  $(I)\gdibitm.inc  $(Cmac) $(Xgrp)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\bitblt.obj: $(A)\bitblt.asm $(Xgrp) $(Cmac) $(XGdi) \
                 $(I)\xrop.inc
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\llevblit.obj: $(A)\llevblit.asm $(Xgrp) $(Cmac) $(XGdi)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vramvram.obj: $(A)\vramvram.asm $(Xgrp) $(Cmac) $(XGdi)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\brush.obj: $(A)\brush.asm $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\charwdth.obj: $(A)\charwdth.asm $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\colorinf.obj: $(A)\colorinf.asm $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags)  $(NOTE_FAILURES)
    $(Build_End)

$(O)\colour.obj: $(A)\colour.asm $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\control.obj: $(A)\control.asm $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\dibentry.obj:  $(A)\dibentry.asm $(I)\rlebitm.inc $(XGdi) $(Cmac) $(Xgrp)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\dibframe.obj:  $(A)\dibframe.asm $(I)\dibdefs.inc $(I)\dibframe.inc \
                    $(I)\gditype.inc  $(I)\gdibitm.inc  $(Cmac) $(Xgrp)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\dibstuff.obj:  $(A)\dibstuff.asm $(I)\dibframe.inc $(Cmac) $(Xgrp)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\dibstuf4.obj: $(A)\dibstuf4.asm $(I)\dibdefs.inc $(I)\dibframe.inc  \
    $(Cmac) $(Xgrp)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\dithers.obj: $(A)\dithers.asm $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\dither.obj: $(A)\dither.asm $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\enum.obj: $(A)\enum.asm $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\getfont.obj: $(A)\getfont.asm $(I)\textout.inc $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\output.obj: $(A)\output.asm $(I)\output.inc $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\output4.obj: $(A)\output4.asm $(I)\output.inc $(I)\outtable.inc $(Xgrp) \
                  $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\output8.obj: $(A)\output8.asm $(I)\output.inc $(I)\outtable.inc $(Xgrp) \
                  $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\polyline.obj: $(A)\polyline.asm $(I)\output.inc $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\scanline.obj: $(A)\scanline.asm $(I)\output.inc $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\rectngle.obj: $(A)\rectngle.asm $(I)\output.inc $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

#$(O)\polygon.obj: $(A)\polygon.asm $(I)\output.inc $(Xgrp) $(XGdi) $(Cmac)
#    $(Build_Start)
#    $(Assemble) $(Mflags) $(NOTE_FAILURES)
#    $(Build_End)

$(O)\pixel.obj: $(A)\pixel.asm $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\robject.obj: $(A)\robject.asm $(XGrp) $(Cmac) $(XGdi)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\savescrn.obj: $(A)\savescrn.asm $(Cmac) $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\scanlr.obj: $(A)\scanlr.asm $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\sprite.obj: $(A)\sprite.asm $(Xgrp) $(Cmac) $(XGdi)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\strblt.obj: $(A)\strblt.asm $(I)\textout.inc $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\strext.obj: $(A)\strext.asm $(I)\textout.inc $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
#    $(AddLib) $(NOTE_FAILURES)
    $(Build_End)

$(O)\strmem.obj: $(A)\strmem.asm $(I)\textout.inc $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\strprep.obj: $(A)\strprep.asm $(I)\textout.inc $(Xgrp) $(XGdi) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
#    $(AddLib) $(NOTE_FAILURES)
    $(Build_End)

$(O)\stubs.obj: $(A)\stubs.asm $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\tbinit.obj: $(A)\tbinit.asm $(Cmac) $(XGdi) $(XGrp)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\textout.obj: $(A)\textout.asm $(I)\textout.inc $(Xgrp) $(Cmac) $(XGdi)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\hwsetup.obj : $(A)\hwsetup.asm $(I)\hwsetup.inc $(Xgrp)\
                   $(Cmac) $(XGdi) $(DMQS)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\hwcrtc.obj : $(A)\hwcrtc.asm $(I)\hwsetup.inc $(Xgrp) $(DMQS)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\hwcopy.obj : $(A)\hwcopy.asm $(I)\hwsetup.inc $(Xgrp) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\xdata.obj : $(A)\xdata.asm $(Cmac) $(I)\xequ.inc $(XGdi)
    $(Build_Start)
#    $(Assemble) -I$(I) $(NOTE_FAILURES)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

#$(O)\xswitch.obj : $(A)\xswitch.asm $(I)\vmm.inc $(Xgrp) $(Cmac)
#    $(Build_Start)
#    $(Assemble) $(Mflags) $(NOTE_FAILURES)
#    $(Build_End)

#--------------- <KJE03> DMQS Service Source Build Begins ---------------------#

$(O)\dmqsdata.obj : $(A)\dmqsdata.asm $(DMQS) $(GenFunc) $(Xgrp) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\dmqsinit.obj : $(A)\dmqsinit.asm $(DMQS) $(GenFunc) $(Xgrp) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\file.obj : $(A)\file.asm $(DMQS) $(GenFunc) $(Xgrp) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\memory.obj : $(A)\memory.asm $(DMQS) $(GenFunc) $(Xgrp) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\message.obj : $(A)\message.asm $(DMQS) $(GenFunc) $(Xgrp) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\string.obj : $(A)\string.asm $(DMQS) $(GenFunc) $(Xgrp) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

$(O)\vga.obj : $(A)\vga.asm $(DMQS) $(GenFunc) $(Xgrp) $(Cmac)
    $(Build_Start)
    $(Assemble) $(Mflags) $(NOTE_FAILURES)
    $(Build_End)

#--------- <JTG001> Monochrome memory ExtTextOut code begins -----------------#

MonoMemoryText:
         $(Build_Start)
         cd monotext
         make monotext.mak >> $(R)\FAILURES
         cd ..
         $(Build_End)

#--------- <JTG001> Monochrome memory ExtTextOut code ends -------------------#

#--------- <WET001> Monochrome memory Output & BitBlt code begins -----------------#

MonoMemoryOutput:
         $(Build_Start)
         cd monoout
         make monoout.mak >> $(R)\FAILURES
         cd ..
         $(Build_End)

##--------- <WET001> Monochrome memory Output & BitBlt code ends -------------------#

#==============================================================================
# Link objects built and Attach resource to create the final driver (.DRV)
# file to be placed in the WINDOWS environment.
#==============================================================================
AlwaysDone:
   cd resource
   buildres
   cd ..
   make linkres.mak

