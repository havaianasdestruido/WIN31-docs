driver=ibm4019
speed=-u -c -Alnw -PLM -Gsw -Oat -Zpe
size= -u -c -Alnw -PLM -Gsw -Oas -Zpe
I=-I. -I.. -DWIN30EXTDEV

copy.obj:   ..\$*.asm
	masm -I..\ -I\lib ..\$*.asm;

heap.obj: ..\$*.a
	masm -v -I.\ -I\lib ..\$*.a;

lstrncpy.obj:      ..\$*.a
		masm    -I..\  ..\$*.a;

lmemset.obj:      ..\$*.a
		masm    -I..\  ..\$*.a;

minidrv.obj:      ..\$*.c
	cl $(size) $(i) -NT _TEXT ..\$*.c

initprn.obj:    $*.c ..\gen.h ..\devstruc.h ..\tables.h
	cl $(size) $(i) -NT _TEXT $*.c

truetype.obj:    $*.c  ..\truetype.h
	cl $(size) $(i) -NT _TEXT $*.c

selfont.obj:    $*.c ..\gen.h ..\devstruc.h ..\tables.h
	cl $(size) $(i) -NT _TEXT $*.c

extfonti.obj:    $*.c ..\gen.h ..\devstruc.h ..\tables.h
	cl $(size) $(i) -NT _TEXT $*.c

#download.obj:    $*.c ..\gen.h ..\devstruc.h ..\tables.h
#    cl $(size) $(i) -NT _TEXT $*.c

#scalewid.obj:    $*.c ..\gen.h ..\devstruc.h ..\tables.h
#    cl $(size) $(i) -NT _TEXT $*.c

dump.obj:      $*.c ..\gen.h ..\devstruc.h ..\tables.h
	cl $(speed) $(i) -NT _DUMP $*.c

tables.exe:   $*.c  ..\tables.h
	cl $(i) $*.c

tables.dat:    tables.exe
	tables

command.dat:   tables.exe
	tables

minidrv.res:  minidrv.rc  ..\resource.h command.dat tables.dat trans.dat
	rc -r minidrv.rc

minidrv.drv:
	link @minidrv.lnk
	rc minidrv.res minidrv.exe
	command /c copy minidrv.exe $(driver).drv
	command /c copy minidrv.map $(driver).map
	mapsym $(driver)



