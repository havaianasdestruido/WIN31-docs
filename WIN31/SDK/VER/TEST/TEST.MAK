#CFLAGS = -c -AS -Gs -Oas -W3 -Zpe
#AFLAGS = /DmemS=1
#LFLAGS =

CFLAGS = -c -AS -Gs -Od -W3 -Zipe -DDEBUG
AFLAGS = /Zi /DmemS=1 /DDEBUG
LFLAGS = /CO


all: test.exe getver.exe

# DOS .LIB version test program
test.exe:  test.obj ..\ver.lib
	link $(LFLAGS) test,test,test/map,..\ver.lib slibce/noe/nod,NUL

# DOS .LIB version extraction program
getver.exe:  getver.obj ..\ver.lib
	link $(LFLAGS) getver,getver,getver/map,..\ver.lib slibce/noe/nod,NUL

# inference rules for generic build
.c.obj:
	cl $(CFLAGS) $<
.asm.obj:
	masm $(AFLAGS) $<;


