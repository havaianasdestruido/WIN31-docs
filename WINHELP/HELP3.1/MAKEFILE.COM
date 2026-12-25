#############################################################################
#
#  MAKEFILE.COM
#
#  Copyright (C) Microsoft Corporation 1990.
#  All Rights reserved.
#
#############################################################################
#
#  Program Description: Makefile common include
#
#############################################################################
#
#  Revision History:
# 26-Feb-1990 leon	Created
# 17-Apr-1990 w-simont	Added SHED
# 01-May-1990 leon	Make LINK always run in BATCH mode
# 11-Jul-1990 leon	Add udh and hdrv
# 17-Jul-1990 leon      Add $(CV) test for codeview info on all links
# 26-Jul-1990 kevynct   Added "forage"
# 01-Aug-1990 RobertBu	Removed LI from link since wdeb386 barfs on
#			our symbol file if it has line numbers
# 07-Aug-1990 LeoN	Add support for non-recursive makes
# 25-Sep-1990 Tomsn     Add defines.. for Zeck subdir.
# 12-Nov-1990 larrypo   Added mrbc.tgt
# 15-Nov-1990 leon      Removed non-recursive builds
# 17-Dec-1990 LeoN      Removed UDH
# 25-Jan-1991 DavidFe   Added Mac build targets
# 30-Jan-1991 leoN      Add warning level 4 support
# 03-Feb-1991 RussPJ    Added line numbers to .map file
# 05-Feb-1991 LeoN	Remove /BATCH from link
# 19-Feb-1991 LeoN	Help3.1 Clone
# 03-Jul-1991 LeoN      Add PWBRMAKE def so I can used PWB 2.0
#
#############################################################################

# If we've already been included, anything more would be redundant
#
!IFNDEF MAKEFILE_COM
MAKEFILE_COM=1

!INCLUDE $(INIT)\help31.opt


# If HELPDIR not pre-defined (either by user, or by parent makefile) then
# we assume we're invoked in a component subdirectory, and assume it's
# location, two stories above us.
#
!IFNDEF HELPDIR
HELPDIR=$(MAKEDIR)\..\..
!ENDIF
!IFDEF H31DIR
HELPDIR=$(H31DIR)
!ENDIF

# Components of this help project. (Trailing dots significant)
#
COMPONENTS =  adt. anno. bitmap. bookmark. btree. compress. \
!IFDEF ADVISORBLD
  advisor. \
!ENDIF
  fcmanage.  forage. frame. fs. hc. hdrv. \
	makephr. megasort. nav. os2layer. \
	rtf. search. shed. winapp. winlayer. winpmlyr. \
        zeck.

# define the range of this build. If not Clean, Tools or Test, bust be
# building the PROJECT
#
!IFNDEF CLEAN
!IFNDEF TOOLS
!IFNDEF TEST
PROJECT = 1
!ENDIF
!ENDIF
!ENDIF

# set default options if not already defined
#
!IFNDEF MAC
MAC     = 0                             # This be a Mac Build
!ENDIF
!IFNDEF BROWSE
BROWSE	= 0				# C6 Browser info
!ENDIF
!IFNDEF COVER
COVER	= 0				# code coverage version
!ENDIF
!IFNDEF DEBUG
DEBUG	= 0				# debugging version
!ENDIF
!IFNDEF PROFILE
PROFILE = 0				# profileing version
!ENDIF
!IFDEF RAWHIDE
O_RAWHIDE = -DRAWHIDE
!ENDIF

!IFNDEF NAME				# local user's name
NAME	= NOONE
!ENDIF
!IFNDEF COPTS				# additional C Options
COPTS=
!ENDIF
!IFNDEF LOPTS				# additional Link Options
LOPTS=
!ENDIF
!IFNDEF MOPTS				# additional Masm Options
MOPTS=
!ENDIF

# Set debug type to none, d or c
#
!IF $(COVER)
DEBTYPE = c
!ENDIF
!IF !$(DEBUG)
DEBTYPE = n
!ENDIF

# locations of component directories
#
ADT	    = $(HELPDIR)\src\adt
ADVISOR	    = $(HELPDIR)\src\advisor
ANNO	    = $(HELPDIR)\src\anno
BITMAP	    = $(HELPDIR)\src\bitmap
BOOKMARK    = $(HELPDIR)\src\bookmark
BTREE	    = $(HELPDIR)\src\btree
COMPRESS    = $(HELPDIR)\src\compress
FCMANAGE    = $(HELPDIR)\src\fcmanage
FORAGE	    = $(HELPDIR)\src\forage
FRAME	    = $(HELPDIR)\src\frame
FS	    = $(HELPDIR)\src\fs
HC	    = $(HELPDIR)\src\hc
HDRV	    = $(HELPDIR)\src\hdrv
MAKEPHR     = $(HELPDIR)\src\makephr
MEGASORT    = $(HELPDIR)\src\megasort
NAV	    = $(HELPDIR)\src\nav
OS2LAYER    = $(HELPDIR)\src\os2layer
RTF	    = $(HELPDIR)\src\rtf
SEARCH	    = $(HELPDIR)\src\search
WINAPP	    = $(HELPDIR)\src\winapp
WINPMLAYER  = $(HELPDIR)\src\winpmlyr
WINLAYER    = $(HELPDIR)\src\winlayer
SHED        = $(HELPDIR)\src\shed
#UDH	    = $(HELPDIR)\src\udh
ZECK	    = $(HELPDIR)\src\zeck

# locations of various include directories
#
INCDIR	    = $(HELPDIR)\inc
OS2INCDIR   = $(INCDIR)\os2inc
WININCDIR   = $(INCDIR)\wininc
LYRINCDIR   = a mistake

# Locations of the destination library directories
#
!IF $(DEBUG)
WINLIBDIR   = $(HELPDIR)\winlib
OS2LIBDIR   = $(HELPDIR)\os2lib
MACLIB	    = "{HelpLib}"
BINDIR	    = $(HELPDIR)\bin
# This is a placeholder for the winapp build
WPMLIBDIR   = $(HELPDIR)\wpmlib
!ELSE
WINLIBDIR   = $(HELPDIR)\nwinlib
OS2LIBDIR   = $(HELPDIR)\nos2lib
MACLIB	    = "{HelpNLib}"
BINDIR	    = $(HELPDIR)\nbin
# This is a placeholder for the winapp build
WPMLIBDIR   = $(HELPDIR)\nwpmlib
!ENDIF

# location of project tools & stuff
#
!IFDEF THCTOOLS

!IFDEF PROTECT
PATH	= $(THCTOOLS)\bin;$(THCTOOLS)\binp
C2	= -B2 c2l
!ELSE
PATH	= $(THCTOOLS)\bin;$(THCTOOLS)\binr
!ENDIF

INCLUDE = $(THCTOOLS)\include
LIB	= $(THCTOOLS)\lib

!ENDIF

BAT	= bat
!IFDEF PROTECT
BAT	= cmd
!ENDIF

# tools
#
# win and os2
ASM	= masm
BIND	= bind
CC	= cl
LIBR	= lib
LINK	= link
MARKEXE = markexe
SED	= sed
RC	= rc

!IFNDEF PWBRMAKE
PWBRMAKE= pwbrmake
!ENDIF

# tool command line flags
#
# flags

# win and os/2 stuff
AFLAGS	    = -i$(INCDIR) -Dmem_l -DsizeD=1 $(MOPTS)
MASM	    = -i$(INCDIR) -b63 -z -ml -mx -t $(MOPTS)
NOLOGO	    = -nologo

!IF $(DEBUG)
CV	    =defined
!ENDIF

!IFDEF CV
CVOPT	    =/CO
!ENDIF

!IF $(DEBUG)
DF	    = -DDEBUG
!ENDIF

LFLAGS      = /NOE/MAP$(LOPTS)$(CVOPT)

# win and os/2 settings

!IFDEF W4
WLEVEL      = -W4
!ELSE
WLEVEL      = -W3
!ENDIF

!IF $(DEBUG)
CL          = $(DF) -c -Od -DC6 -D$(NAME) -I$(INCDIR) $(WLEVEL) -Zip -Gs $(COPTS) $(NOLOGO) $(O_RAWHIDE)
!ELSE
CL          = $(DF) $(C2) -c -Owceg -DC6 -D$(NAME) -I$(INCDIR) $(WLEVEL) -Zip -Gs $(COPTS) $(NOLOGO) $(O_RAWHIDE)
!ENDIF

!IF $(PROFILE)
CL          = $(CL) -DPROFILE
!ENDIF

CFLAGS_WIN  = -AM -DWIN -I$(WININCDIR) -Gwc
CFLAGS_OS2  = -AL -DOS2 -I$(OS2INCDIR) -Gc -Lp

# with browse turned on, we use FULL pathnames in the compile commands. This
# allows the browser to not have to ask for the location of files it's going
# to.
#
# Note that this probably causes the DOS command line length to be exceeded.
#
!IF $(BROWSE)
BROWSE_WIN  = /FR$(WINLIBDIR)\ $<
BROWSE_OS2  = /FR$(OS2LIBDIR)\ $<
!ELSE
!IFDEF PROTECT
BROWSE_WIN  = $<
BROWSE_OS2  = $<
!ELSE
BROWSE_WIN  = $(<F)
BROWSE_OS2  = $(<F)
!ENDIF
!ENDIF

# default target. Since this gets included before all the target definitions
# in various places, we make a psuedo-target here to force the dependancy
# on the targets in individual makefiles.
#
deftargt:   environ default

# environ psuedo target. Used to ensure that environment variables are set
# correctly when using NMK. Note that when using NMAKE directly, the only
# environment variables inheritted by the spawned commands are those that
# were set prior to nmake being executed.
#
environ:    \
# win and os/2 stuff
!IFNDEF ENVDEF
	    remember
	set PATH=$(PATH)
	set CL=$(CL)
	set INCLUDE=$(INCLUDE)
	set LIB=$(LIB)
	set MASM=$(MASM)
	set HELPDIR=$(HELPDIR)
!ELSE

!ENDIF

# remember psuedo target. Used to update the "memory" of environment
# variables as they were set during this most recent run. They are overridden
# by those specified on the command line.
#
# Items that cannot be changed on the command line should not be saved to
# help31.opt, since this makes it most difficult to change these settings.
# However, some of these may be useful to know, and so should be printed
# out. It will currently print out anything different from the default
# settings.
#
remember:
	@echo DEBUG=$(DEBUG) >$(INIT)\help31.opt
!IF "$(MAC)" == "1"
	@echo MAC=$(MAC)     >>$(INIT)\help31.opt
!ENDIF
	type	$(INIT)\help31.opt
!IF "$(PROFILE)" != "0"
	@echo PROFILE=$(PROFILE)
!ENDIF
!IF "$(COVER)" != "0"
	@echo COVER=$(COVER)
!ENDIF
!IF "$(BROWSE)" != "0"
	@echo BROWSE=$(BROWSE)
!ENDIF
!IF "$(COPTS)" != ""
	@echo COPTS=$(COPTS)
!ENDIF
!IF "$(LOPTS)" != ""
	@echo LOPTS=$(LOPTS)
!ENDIF
!IF "$(MOPTS)" != ""
	@echo MOPTS=$(MOPTS)
!ENDIF


# lasttarg psuedo target. Use to initialize the "memory" of psuedo targets
# being built. Each psuedo target appends to this line with it's own name
# when actually built.
#
TARGFILE = $(INIT)\help31.tgt
TARGTEMP = $(INIT)\help31.tmp

lasttarg: environ
!IFNDEF ENVDEF
        @echo DEFAULT=1         >$(TARGFILE)
        @echo default:  environ >>$(TARGFILE)
!ENDIF

winhelp.tgt:    lasttarg
    $(SED) -e "/default:/s/$$/ winhelp/" $(TARGFILE) >$(TARGTEMP)
    del $(TARGFILE)
    ren $(TARGTEMP) help31.tgt

hc.tgt: 	lasttarg
    $(SED) -e "/default:/s/$$/ hc/" $(TARGFILE) >$(TARGTEMP)
    del $(TARGFILE)
    ren $(TARGTEMP) help31.tgt

hcp.tgt: 	lasttarg
    $(SED) -e "/default:/s/$$/ hcp/" $(TARGFILE) >$(TARGTEMP)
    del $(TARGFILE)
    ren $(TARGTEMP) help31.tgt

shed.tgt: lasttarg
    $(SED) -e "/default:/s/$$/ shed/" $(TARGFILE) >$(TARGTEMP)
    del $(TARGFILE)
    ren $(TARGTEMP) help31.tgt

forage.tgt: lasttarg
    $(SED) -e "/default:/s/$$/ forage/" $(TARGFILE) >$(TARGTEMP)
    del $(TARGFILE)
    ren $(TARGTEMP) help31.tgt

hdrv.tgt: lasttarg
    $(SED) -e "/default:/s/$$/ hdrv/" $(TARGFILE) >$(TARGTEMP)
    del $(TARGFILE)
    ren $(TARGTEMP) help31.tgt

mrbc.tgt: lasttarg
    $(SED) -e "/default:/s/$$/ mrbc/" $(TARGFILE) >$(TARGTEMP)
    del $(TARGFILE)
    ren $(TARGTEMP) help31.tgt

!ENDIF

# get include file set definitions for dependancy generation
#
!INCLUDE $(HELPDIR)\inc\makefile.inc
