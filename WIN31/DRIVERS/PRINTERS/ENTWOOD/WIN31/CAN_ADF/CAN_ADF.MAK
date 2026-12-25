#
#       makefile for soft font installer of printer driver
#       filename:    SFINSTAL.MAK
#       This makefile needs UNIX compatible make.exe.
#       Testing, Jan. 31, 1989
#

WIN= -W2 -u -c -Asnw -PLM -Gsw -Od -Zpie
#WIN= -W2 -u -c -Asnw -PLM -Gsw -Od -Zpe
OBJECT1= sfinstal.obj sfadd.obj sfutils.obj sfutils2.obj sferase.obj sfdir.obj
OBJECT2= sfpfm.obj sflb.obj  lmemcpy.obj lmemset.obj _opend.obj _readd.obj _delete.obj
OBJECT3= _gtfree.obj sfcopy.obj sfadd2.obj dlgutils.obj _mkdir.obj sfedit.obj transtbl.obj
LIBS= swinlibc user gdi slibw libh /nod

.c.obj:
        cl  $(WIN) $*.c

lmemcpy.obj:    lmemcpy.a
        masm    -I\windows\oem\inc lmemcpy.a;

lmemset.obj:    lmemset.a
        masm    -I\windows\oem\inc lmemset.a;

_opend.obj:     _opend.a
        masm    -I\windows\oem\inc _opend.a;

_readd.obj:     _readd.a
        masm    -I\windows\oem\inc _readd.a;

_delete.obj:    _delete.a
        masm    -I\windows\oem\inc _delete.a;

_gtfree.obj:    _gtfree.a
        masm    -I\windows\oem\inc  -I.\ink _gtfree.a;

_mkdir.obj:    _mkdir.a
        masm    -I\windows\oem\inc _mkdir.a;

sfinstal.obj:   sfinstal.c nocrap.h utils.h sfinstal.h dlgutils.h neededh.h \
                sfdir.h sfutils.h strings.h sfadd.h sferase.h sfcopy.h

sfadd.obj:      sfadd.c nocrap.h neededh.h device.h utils.h debug.h strings.h \
                pfm.h sfadd.h sfdir.h sflb.h sfpfm.h sfutils.h sfinstal.h \
                dlgutils.h dosutils.h

sfdir.obj:      sfdir.c nocrap.h sfdir.h utils.h neededh.h debug.h dosutils.h

sferase.obj:    sferase.c nocrap.h neededh.h strings.h utils.h debug.h sferase.h \
                sfdir.h sflb.h sfutils.h sfinstal.h dlgutils.h

sflb.obj:       sflb.c nocrap.h neededh.h device.h utils.h debug.h sfdir.h \
                sflb.h sfutils.h

sfpfm.obj:      sfpfm.c nocrap.h neededh.h pfm.h sfpfm.h transtbl.h memoman.h \
                strings.h

sfutils.obj:    sfutils.c nocrap.h utils.h fntutils.h neededh.h sfinstal.h \
                dlgutils.h strings.h sfdir.h sflb.h sfutils.h pfm.h

sfutils2.obj:   sfutils.c nocrap.h sflb.h sfutils.h neededh.h dlgutils.h device.h \
                utils.h debug.h sfinstal.h strings.h

sfadd2.obj:     sfadd2.c nocrap.h neededh.h device.h utils.h debug.h strings.h \
                pfm.h sfadd.h sfdir.h sflb.h sfpfm.h sfinstal.h sfutils.h dlgutils.h \
                dosutils.h sfedit.h

sfcopy.obj:     sfcopy.c nocrap.h neededh.h strings.h device.h utils.h debug.h \
                sfcopy.h dlgutils.h sfdir.h sflb.h sfutils.h sfinstal.h

fntutils.obj:   fntutils.c nocrap.h fntutils.h neededh.h debug.h

utils.obj:      utils.c generic.h printer.h hppcl.h debug.h pfm.h paperfmt.h \
                device.h resource.h utils.h debug.h

dlgutils.obj:   dlgutils.c nocrap.h debug.h dlgutils.h

sfedit.obj:     sfedit.c nocrap.h neededh.h utils.h strings.h device.h debug.h sfedit.h \
                dlgutils.h sfdir.h sflb.h sfutils.h pfm.h

transtbl.obj:   transtbl.c nocrap.h pfm.h transtbl.h hppcl.h resource.h debug.h


can_adf.res:    $*.rc $*.rcv nocrap.h resource.h strings.h debug.h version.h \
                usascii.tbl Roman8.tbl generic7.tbl generic8.tbl ecma94.tbl
        rc -r can_adf.rc
		rc -r -d LANG -fo lang.res $*.rc

can_adf.exe:     can_adf.def can_adf.res $(OBJECT1) $(OBJECT2) $(OBJECT3)
#        link /CO @can_adf.lnk
	link  @can_adf.lnk
        rc can_adf.res

