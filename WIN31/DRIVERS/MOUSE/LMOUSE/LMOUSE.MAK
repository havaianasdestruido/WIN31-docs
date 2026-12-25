#===========================================================================#
#                   POLYTRON MAKEFILE FOR LMOUSE.DRV                        #
#                                                                           #
#       18-Oct-90                                                           #
#       Wynn                                                                #
#                                                                           #
#===========================================================================#
#
#       Object files 
#
OBJS =  lmouse.obj mseries.obj cseries.obj inport.obj logibus.obj\
        ps_two.obj os2i33.obj
#
#       Common dependency file for the object files 
#
DFILES = structs.inc lmouse.inc cmacros.inc lmouse.def lmouse.lnk lmouse.mak
#
#       Assembler directive
#
.asm.obj :

#        masm $< /v /L /N /ML /W2;;
        masm $< /v /N /ML /W2;;
#
#       Windows linker and resource compiler
#

lmouse.drv : $(OBJS)
        link4 @lmouse.lnk               #linker for windows
        rc -v lmouse.rc lmouse.drv      #bind the resource to the driver
        copy lmouse.drv ..\files
        mapsym lmouse
#
#       Dependencies
#
lmouse.obj  : $(DFILES) windefs.inc windows.inc 

mserial.obj : $(DFILES) ins8250.inc

cserial.obj : $(DFILES) ins8250.inc

inport.obj  : $(DFILES) inport.inc

logibus.obj : $(DFILES)

ps_two.obj  : $(DFILES)

os2i33.obj  : $(DFILES)


##################### PVCS #####################
#$Header:
#
#$Log:
