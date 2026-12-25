#=====================================================================
#
# NAME: XGARES.MAK
#
# DESCRIPTION: Make file for XGA Device Driver Resources for
#              WINDOWS 3.0 and WINDOWS 3.1.
#
# CHANGE HISTORY:
#
# 09/17/91 <KJE> - Creation; to allow resource for both high and
#                  low resolutions to be encorporated into one
#                  display driver (.DRV) file.
#
#=====================================================================

#=====================================================================
# Globally used paths
#=====================================================================
DRIVER30=\win31\drivers\display\8plane\xga\DRIVER30
DRIVER31=\win31\drivers\display\8plane\xga\DRIVER31
BLD=\win31\drivers\display\8plane\xga\RESOURCE
LO=$(BLD)\LOWRES
HI=$(BLD)\HIRES

#=====================================================================
# Assembler invocation options
#=====================================================================
AF=$*                           # Assembler Source File Name
OF=$*                           # Object File Name
LF=NUL                          # List File Name (None)
CF=NUL                          # Xref File Name (None)
MFLAGS= -v-z-t-b63-p            # Standard MASM Flags

#=====================================================================
# Assembler Macros
#=====================================================================
AssembleLO=masm $(LO)\$(AF),$(LO)\$(OF),$(LF),$(CF);
AssembleHI=masm $(HI)\$(AF),$(HI)\$(OF),$(LF),$(CF);

NOTE_FAILURES=>> $(BLD)\FAILURES                        # Redirection Option
ResetFailures=Echo BEGINING NEW BUILD > $(BLD)\FAILURES # Overwrite mode.
BuildStart= Echo Build STARTED for ($@) >> $(BLD)\FAILURES  # Mark Build Start
BuildEnd= Echo Build ENDED for ($@) >> $(BLD)\FAILURES    # Mark Build End

#*********************************************************************
# START of build...
#*********************************************************************
AlwaysDone:
    $(ResetFailures)

#=====================================================================
# Low Resolution Resources build section.
#=====================================================================

$(LO)\config.obj: $(LO)\config.asm
    $(BuildStart)
    $(AssembleLO) $(MFLAGS) $(NOTE_FAILURES)
    $(BuildEnd)

$(LO)\config.bin: $(LO)\config.obj
    $(BuildStart)
    link $(LO)\config, $(LO)\config; $(NOTE_FAILURES)
    exe2bin $(LO)\config, $(LO)\config; $(NOTE_FAILURES)
    erase $(LO)\config.exe
    $(BuildEnd)

$(LO)\colortab.obj: $(LO)\colortab.asm
    $(BuildStart)
    $(AssembleLO) $(MFLAGS)  $(NOTE_FAILURES)
    $(BuildEnd)

$(LO)\colortab.bin: $(LO)\colortab.obj
    $(BuildStart)
    link $(LO)\colortab ,$(LO)\colortab; $(NOTE_FAILURES)
    exe2bin $(LO)\colortab, $(LO)\colortab; $(NOTE_FAILURES)
    erase $(LO)\colortab.exe
    $(BuildEnd)

$(LO)\fonts.obj: $(LO)\fonts.asm
    $(BuildStart)
    $(AssembleLO) $(MFLAGS) $(NOTE_FAILURES)
    $(BuildEnd)

$(LO)\fonts.bin: $(LO)\fonts.obj
    $(BuildStart)
    link $(LO)\fonts, $(LO)\fonts; $(NOTE_FAILURES)
    exe2bin $(LO)\fonts, $(LO)\fonts; $(NOTE_FAILURES)
    erase $(LO)\fonts.exe
    $(BuildEnd)

#=====================================================================
# High Resolution Resources build section.
#=====================================================================

$(HI)\config.obj: $(HI)\config.asm
    $(BuildStart)
    $(AssembleHI) $(MFLAGS) $(NOTE_FAILURES)
    $(BuildEnd)

$(HI)\config.bin: $(HI)\config.obj
    $(BuildStart)
    link $(HI)\config, $(HI)\config; $(NOTE_FAILURES)
    exe2bin $(HI)\config, $(HI)\config; $(NOTE_FAILURES)
    erase $(HI)\config.exe
    $(BuildEnd)

#=====================================================================
# BEGIN: <KJE04>
#=====================================================================

$(HI)\conf4bpp.obj: $(HI)\conf4bpp.asm
    $(BuildStart)
    $(AssembleHI) $(MFLAGS) $(NOTE_FAILURES)
    $(BuildEnd)

$(HI)\conf4bpp.bin: $(HI)\conf4bpp.obj
    $(BuildStart)
    link $(HI)\conf4bpp, $(HI)\conf4bpp; $(NOTE_FAILURES)
    exe2bin $(HI)\conf4bpp, $(HI)\conf4bpp; $(NOTE_FAILURES)
    erase $(HI)\conf4bpp.exe
    $(BuildEnd)
#=====================================================================
# END: <KJE04>
#=====================================================================

$(HI)\colortab.obj: $(HI)\colortab.asm
    $(BuildStart)
    $(AssembleHI) $(MFLAGS) $(NOTE_FAILURES)
    $(BuildEnd)

$(HI)\colortab.bin: $(HI)\colortab.obj
    $(BuildStart)
    link $(HI)\colortab, $(HI)\colortab; $(NOTE_FAILURES)
    exe2bin $(HI)\colortab, $(HI)\colortab; $(NOTE_FAILURES)
    erase $(HI)\colortab.exe
    $(BuildEnd)

$(HI)\fonts.obj: $(HI)\fonts.asm
    $(BuildStart)
    $(AssembleHI) $(MFLAGS) $(NOTE_FAILURES)
    $(BuildEnd)

$(HI)\fonts.bin: $(HI)\fonts.obj
    $(BuildStart)
    link $(HI)\fonts, $(HI)\fonts; $(NOTE_FAILURES)
    exe2bin $(HI)\fonts, $(HI)\fonts; $(NOTE_FAILURES)
    erase $(HI)\fonts.exe
    $(BuildEnd)

#=====================================================================
# Now let us RC compile all this stuff together!
#=====================================================================
$(BLD)\XGA.RES:  $(BLD)\XGA.RC                                                   \
   $(BLD)\normal.cur  $(BLD)\ibeam.cur    $(BLD)\wait.cur     $(BLD)\cross.cur   \
   $(BLD)\up.cur      $(BLD)\size.cur     $(BLD)\icon.cur     $(BLD)\sample.ico  \
   $(BLD)\hand.ico    $(BLD)\ques.ico     $(BLD)\bang.ico     $(BLD)\note.ico    \
   $(LO)\config.bin   $(LO)\fonts.bin     $(LO)\colortab.bin                     \
   $(LO)\combo.bmp    $(LO)\down.bmp      $(LO)\downd.bmp     $(LO)\downi.bmp    \
   $(LO)\left.bmp     $(LO)\leftd.bmp     $(LO)\lefti.bmp     $(LO)\maxd.bmp     \
   $(LO)\min.bmp      $(LO)\mind.bmp      $(LO)\mnarrow.bmp   $(LO)\obtncorn.bmp \
   $(LO)\obtsize.bmp  $(LO)\obutton.bmp   $(LO)\ocheck.bmp    $(LO)\oclose.bmp   \
   $(LO)\odown.bmp    $(LO)\oleft.bmp     $(LO)\ored.bmp      $(LO)\orest.bmp    \
   $(LO)\oright.bmp   $(LO)\osize.bmp     $(LO)\oup.bmp       $(LO)\ozoom.bmp    \
   $(LO)\restore.bmp  $(LO)\restored.bmp  $(LO)\right.bmp     $(LO)\rightd.bmp   \
   $(LO)\righti.bmp   $(LO)\sysmenu.bmp   $(LO)\up.bmp        $(LO)\upd.bmp      \
   $(LO)\upi.bmp      $(LO)\max.bmp                                              \
   $(HI)\config.bin   $(HI)\conf4bpp.bin  $(HI)\fonts.bin     $(HI)\colortab.bin \
   $(HI)\combo.bmp    $(HI)\down.bmp      $(HI)\downd.bmp     $(HI)\downi.bmp    \
   $(HI)\left.bmp     $(HI)\leftd.bmp     $(HI)\lefti.bmp     $(HI)\maxd.bmp     \
   $(HI)\min.bmp      $(HI)\mind.bmp      $(HI)\mnarrow.bmp   $(HI)\obtncorn.bmp \
   $(HI)\obtsize.bmp  $(HI)\obutton.bmp   $(HI)\ocheck.bmp    $(HI)\oclose.bmp   \
   $(HI)\odown.bmp    $(HI)\oleft.bmp     $(HI)\ored.bmp      $(HI)\orest.bmp    \
   $(HI)\oright.bmp   $(HI)\osize.bmp     $(HI)\oup.bmp       $(HI)\ozoom.bmp    \
   $(HI)\restore.bmp  $(HI)\restored.bmp  $(HI)\right.bmp     $(HI)\rightd.bmp   \
   $(HI)\righti.bmp   $(HI)\sysmenu.bmp   $(HI)\up.bmp        $(HI)\upd.bmp      \
   $(HI)\upi.bmp      $(HI)\max.bmp
      $(BuildStart)
#=====================================================================
# Build the WINDOWS 3.0 and BELOW resources
#=====================================================================
   rc -v -r $(BLD)\XGAHI.RC $(NOTE_FAILURES)
   rc -v -r $(BLD)\XGALO.RC $(NOTE_FAILURES)
#=====================================================================
# Build the WINDOWS 3.1 resources
#=====================================================================
   rc -v -r $(BLD)\XGA.RC $(NOTE_FAILURES)
#=====================================================================
# Copy the results of the build to the appropriate driver
# directories.
#=====================================================================
   copy XGAHI.RES $(DRIVER30)
   copy XGALO.RES $(DRIVER30)
   copy XGA.RES $(DRIVER31)
   $(BuildEnd)
