#CFLAGS = -c -AS -Gsw -Oas -W2 -Zpe
#AFLAGS = /DmemS=1
#LFLAGS =

CFLAGS = -c -AS -Gsw -Od -W2 -Zipe -DDEBUG
AFLAGS = /Zi /DmemS=1 /DDEBUG
LFLAGS = /CO

testw.exe: testw.obj testw.def testw.res ..\verw.lib
	link $(LFLAGS) @<<
		testw
		testw.exe
		testw.map/map,
		..\VERW.LIB COMMDLG.LIB SLIBCEW.LIB LIBW.LIB/NOE/NOD
		testw.def

<<
	rc testw.res testw.exe

.c.obj:
	cl $(CFLAGS) $*.c

.asm.obj:
	masm $(AFLAGS) $*.asm;

.rc.res:
	rc -r $*.rc

