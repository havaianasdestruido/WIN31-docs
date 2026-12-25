OBJ = cvt.obj setup.obj  hash.obj read.obj parse.obj control.obj command.obj textbin.obj support.obj write.obj action.obj


cvt.obj: cvt.c cvt.h
	cl /AS /c /Zi /Focvt.obj cvt.c

setup.obj: setup.c cvt.h
	cl /AS /c /Zi /Fosetup.obj setup.c

hash.obj: hash.c cvt.h
	cl /AS /c /Zi /Fohash.obj hash.c

read.obj: read.c cvt.h
	cl /AS /c /Zi /Foread.obj read.c

parse.obj: parse.c cvt.h
	cl /AS /c /Zi /Foparse.obj parse.c

control.obj: control.c cvt.h
	cl /AS /c /Zi /Focontrol.obj control.c

command.obj: command.c cvt.h
	cl /AS /c /Zi /Focommand.obj command.c

write.obj: write.c cvt.h
	cl /AS /c /Zi /Fowrite.obj write.c

support.obj: support.c cvt.h
	cl /AS /c /Zi /Fosupport.obj support.c

textbin.obj: textbin.c cvt.h
	cl /AS /c /Zi /Fotextbin.obj textbin.c

action.obj: action.c cvt.h
	cl /AS /c /Zi /Foaction.obj action.c


cvt.exe: $(OBJ)
	link  /ST:18000 /CO @cvt.lnk

