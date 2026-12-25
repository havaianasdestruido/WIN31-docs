#############################################################################
# Make file for Windows 3.1 XGA Monochrome Text Code                        #
#############################################################################

DEST = OBJ
LIST = LIST
MASM = -z -t -b63 -p
;MASMEXE = masmdos
MASMEXE = masm

#---------------------------------------------------------------------------#
# The following modules are for protect-mode monochrome text code only      #
#---------------------------------------------------------------------------#

$(DEST)\pstrmem.obj:    pstrmem.asm pstrmem.inc macros.mac
    $(MASMEXE) $(MASM) pstrmem,$(DEST)\,$(LIST)\;

$(DEST)\pbldstr.obj:    pbldstr.asm pstrmem.inc macros.mac
    $(MASMEXE) $(MASM) pbldstr,$(DEST)\,$(LIST)\;

$(DEST)\psmartpr.obj:   psmartpr.asm pstrmem.inc macros.mac
    $(MASMEXE) $(MASM) psmartpr,$(DEST)\,$(LIST)\;

#---------------------------------------------------------------------------#
# The following modules are needed regardless of the mode                   #
#---------------------------------------------------------------------------#

$(DEST)\chkstk.obj:     chkstk.asm
    $(MASMEXE) $(MASM) chkstk,$(DEST)\,$(LIST)\;

#---------------------------------------------------------------------------#
# Dummy link to resolve externals (this section is normally commented out)  #
#---------------------------------------------------------------------------#

#AlwaysDone:
#        cd lib
#        link @..\monotext.lnk