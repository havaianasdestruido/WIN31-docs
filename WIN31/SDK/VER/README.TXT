This directory contains the Version Stamping library.

This library allows apps to be tagged with a specific version number for
reference of the Windows setup program or other apps.  It is provided
in both dynamic and static link forms, VER.DLL and VER.LIB.  The import
library for the DLL is VERW.DLL.  The LIB is compatible with any model
short of HUGE as it uses FAR data and code pointers.

To make both libraries, use XMSMAKE ALL.  'ALL' is a pseudo-target that
builds both libraries.

The TEST subdirectory contains both a Windows test program (TESTW) and
a DOS test program (TEST).  These show how the library can be used.

The TEST subdirectory also contains a test .VER file.  These files are
used to tag DOS EXE files which cannot have resources like those in
Windows EXE files.  These VER files are produced by copying the file
VERIMAGE.VER to the name of the desired .VER file, by creating a
resource script similar to the one in TEST\VERTEST.RC and by using
RC.EXE to put the resource in this dummy .EXE file.  An example sequence:

	COPY VERIMAGE.VER FOO.VER
	[Create FOO.RC]
	RC FOO.RC FOO.VER

After this, FOO.VER will be a version stamp if FOO.RC has a correct script.

