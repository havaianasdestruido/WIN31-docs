rem %1=ddk destination (drive):(directory)

if "%1" == "" goto usage

md %1\vmdosapp
md %1\vmdosapp\grabber
copy			*.asm	%1\vmdosapp
copy			*.inc	%1\vmdosapp
copy			*.h	%1\vmdosapp
copy		 winoldap.rc	%1\vmdosapp
copy		 winoldap.ico	%1\vmdosapp
copy		 winoldap.def	%1\vmdosapp
copy		 winoldap.lnk	%1\vmdosapp
copy		    makewino	%1\vmdosapp
copy	  grabber\grabber.def	%1\vmdosapp\grabber
copy ..\vxd\shell\wshelloc.inc	%1\vmdosapp

goto end

:usage
echo USAGE:  COPYWOA (drive):(directory)
echo the destination drive & directory must be specified and should be
echo the same destination specified to MAKEDDK. Current directory needs
echo to be VMDOSAPP subdirectory of WIN386 source tree.
:end
