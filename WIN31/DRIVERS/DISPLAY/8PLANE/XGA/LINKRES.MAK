#==============================================================================
#
# NAME: LINKRES.MAK
#
# DESCRIPTION: LINK and RESOURCE attach MAKE file for the WINDOWS XGA
#              Display Driver
#
# CHANGE HISTORY:
#
#    09/18/91 <KJE> - CREATION; addition of Multi-Resolution function for
#                     XGA Driver, allowing high and low resolution resource
#                     to be built into one driver (.DRV) file.
#
#==============================================================================

BLD=\win31\drivers\display\8plane\xga                    # Build Directory.
DRIVER30=$(BLD)\DRIVER30      # Directory where built driver files are placed.
DRIVER31=$(BLD)\DRIVER31      # Directory where built driver files are placed.
WINDIR30=                     # WINDOWS directory to put driver for testing.
WINDIR31=                     # WINDOWS directory to put driver for testing.

NoteFailures= >> $(BLD)\FAILURES
FinalizeMessage= Echo Begining LINK & RESOURCE Build...>> $(BLD)\FAILURES

#==============================================================================
# Finalize the XGA Driver build by linking and attaching necessary resource
# and placing all related driver files in the WINDOWS environment for testing.
#==============================================================================

AlwaysDone:
   $(FinalizeMessage)
#==============================================================================
# Link Objects.
#==============================================================================
   link @XGAHI.LNK  $(NoteFailures)
   link @XGALO.LNK  $(NoteFailures)
   link @XGA.LNK    $(NoteFailures)
#==============================================================================
# Attach Display Driver Resources.
#==============================================================================
   rc -v $(DRIVER30)\XGAHI.RES $(DRIVER30)\XGAHI.DRV  $(NoteFailures)
   rc -v $(DRIVER30)\XGALO.RES $(DRIVER30)\XGALO.DRV  $(NoteFailures)
   rc -v $(DRIVER31)\XGA.RES   $(DRIVER31)\XGA.DRV    $(NoteFailures)
#==============================================================================
# Create Symbol Table for WINDOWS 3.0 Driver.
#==============================================================================
   mapsym -n -l $(DRIVER30)\DISPLAY.MAP  $(NoteFailures)
   copy DISPLAY.SYM  $(DRIVER30)
   erase DISPLAY.SYM
#==============================================================================
# Create Symbol Table for WINDOWS 3.1 Driver.
#==============================================================================
   mapsym -n -l $(DRIVER31)\DISPLAY.MAP  $(NoteFailures)
   copy DISPLAY.SYM  $(DRIVER31)
   erase DISPLAY.SYM
#==============================================================================
# Copy newly built 3.0 and 3.1 Driver to appropraite WINDOWS Directories.
#==============================================================================
#   copybld $(WINDIR30) $(DRIVER30)
#   copybld $(WINDIR31) $(DRIVER31)
