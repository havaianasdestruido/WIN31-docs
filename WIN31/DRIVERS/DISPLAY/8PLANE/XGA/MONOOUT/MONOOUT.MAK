#############################################################################
# Make file for Windows 3.1 XGA Monochrome Output() and BitBlt() Code                        #
#############################################################################
R=.                             # Relative Root Directory For The Build
###
A=$(R)                          # Relative Assembler File Directory
I=..\INC                        # Relative Include File Directory
O=OBJ                           # Relative Object File Directory
L=..\LST                        # Relative List File Directory
C=..\CRF                        # Relative Cross Reference File Directory
###
AF=$*                           # Assembler Source File Name
LF=NUL                          # List File Name, NUL value meant TRAP 0D !!
CF=NUL                          # Xref File Name, NUL value meant TRAP 0D !!
OF=$*                           # Object File Name
###
Cmac= $(I)\cmacros.inc
##
MFLAGS=-z -t -b63 -p -dDEBUG            # Assembler Flags
#  Case sensitivity (-ML)
#
ASSEMBLE=masm $(A)\$(AF),$(O)\$(OF),$(L)$(LF),$(C)$(CF) # Assembler Command

$(O)\xrobject.obj : $(A)\xrobject.asm $(Cmac) color.inc gdidefs.inc
    $(Assemble) $(Mflags)

$(O)\xcolor.obj : $(A)\xcolor.asm $(Cmac) color.inc gdidefs.inc
    $(Assemble) $(Mflags)

$(O)\xdrwmode.obj : $(A)\xdrwmode.asm $(Cmac)
    $(Assemble) $(Mflags)

$(O)\xchkstk.obj : $(A)\xchkstk.asm $(Cmac)
    $(Assemble) $(Mflags)

$(O)\xhdither.obj : $(A)\xhdither.asm $(Cmac)
    $(Assemble) $(Mflags)

$(O)\xoutput.obj : $(A)\xoutput.asm $(Cmac) color.inc gdidefs.inc
    $(Assemble) $(Mflags)

$(O)\xbitblt.obj : $(A)\xbitblt.asm $(Cmac) color.inc gdidefs.inc
    $(Assemble) $(Mflags)
