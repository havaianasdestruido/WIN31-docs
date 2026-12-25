@echo off
if EXIST makeddk.bat cd ..
REM %1==ddk destination [drive]:[directory]
REM %2==DEBUG enlistment directory

@if (%2)==() goto usage
if NOT EXIST makeflag.mk goto WRONGDIRRET
if NOT EXIST %2\makeflag.mk goto WRONGDIRDBG
echo on

md %1\include
copy include\debug.inc %1\include
copy include\dosmgr.inc %1\include
copy include\dosnet.inc %1\include
copy include\ebios.inc %1\include
copy include\int2fapi.inc %1\include
copy include\int31.inc %1\include
copy include\opttest.inc %1\include
copy include\blockdev.inc %1\include
copy include\int13.inc %1\include
copy include\pagefile.inc %1\include
copy include\pageswap.inc %1\include
copy include\smartdrv.inc %1\include
copy include\pdb.inc %1\include
copy include\ps2equ.inc %1\include
copy include\shell.inc %1\include
copy include\shellfsc.inc %1\include
copy include\sysinfo.inc %1\include
copy include\v86mmgr.inc %1\include
copy include\vcd.inc %1\include
copy include\vdd.inc %1\include
copy include\vdd2.inc %1\include
copy include\vddgrb.inc %1\include
copy include\vdmad.inc %1\include
copy include\vkd.inc %1\include
copy include\vkdpaste.inc %1\include
copy include\vmd.inc %1\include
copy include\vmm.inc %1\include
copy include\vmpoll.inc %1\include
copy include\vpicd.inc %1\include
copy include\bimodint.inc %\include
copy include\vsd.inc %1\include
copy include\vtd.inc %1\include
copy include\vmdavga.inc %1\include
copy include\vmdaega.inc %1\include
copy include\vmdacga.inc %1\include
copy include\vmdaherc.inc %1\include
copy include\vmda.inc %1\include
copy include\windows.inc %1\include
copy include\vnetbios.inc %1\include
copy include\wcmacros.inc %1\include
copy include\version.h %1\include
copy include\ver.h %1\include
copy include\common.ver %1\include

copy dosinc\arena.asm %1\include
copy vmdosapp\selectio.inc %1\include
copy vmdosapp\statusfl.inc %1\include

md %1\tools
md %1\tools\debug
md %1\tools\nodebug
echo copying debug version of win386.exe to destination\tools
copy %2\win386.exe %1\tools\debug
copy %2\win386s.sym %1\tools\debug\win386.sym
copy win386s.sym %1\tools\nodebug\win386.sym
copy tools\addhdr.exe %1\tools
copy tools\link386.exe %1\tools
copy tools\mapsym32.exe %1\tools
copy tools\masm5.exe %1\tools
copy tools\wdeb386.exe %1\tools
copy tools\link4.exe %1\tools

cd > %1\bld_ddk.1
tools\sed "s/^/s\/tools\//" %1\bld_ddk.1 > %1\bld_ddk.0
tools\sed "s/$/\\tools\//" %1\bld_ddk.0 > %1\bld_ddk.1
tools\sed "s/\\/\\\\/g" %1\bld_ddk.1 > %1\bld_ddk.0
del %1\bld_ddk.1

md %1\ebios
copy vxd\ebios\*.asm %1\ebios
copy vxd\ebios\*.inc %1\ebios
copy vxd\ebios\*.def %1\ebios
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\ebios\bld_ddkd.bat
tools\run -d%1\ebios bld_ddkd.bat ebios
del %1\ebios\bld_ddkd.bat

md %1\pageswap
copy vxd\pageswap\*.asm %1\pageswap
copy vxd\pageswap\*.inc %1\pageswap
copy vxd\pageswap\*.def %1\pageswap
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\pageswap\bld_ddkd.bat
tools\run -d%1\pageswap bld_ddkd pageswap
del %1\pageswap\bld_ddkd.bat

md %1\pagefile
copy vxd\pagefile\*.asm %1\pagefile
copy vxd\pagefile\*.inc %1\pagefile
copy vxd\pagefile\*.def %1\pagefile
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\pagefile\bld_ddkd.bat
tools\run -d%1\pagefile bld_ddkd pagefile
del %1\pagefile\bld_ddkd.bat

md %1\vddega
copy vxd\ega\*.asm %1\vddega
copy vxd\ega\*.inc %1\vddega
copy vxd\ega\ega\*.def %1\vddega
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vddega\bld_ddkd.bat
tools\run -d%1\vddega bld_ddkd vddega -DEGA
del bld_ddk.1
del %1\vddega\bld_ddkd.bat

md %1\vddv7vga
copy vxd\v7vdd\*.asm %1\vddv7vga
copy vxd\v7vdd\*.inc %1\vddv7vga
copy vxd\v7vdd\*.def %1\vddv7vga
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vddv7vga\bld_ddkd.bat
tools\run -d%1\vddv7vga bld_ddkd vddv7vga -DVGA31
del bld_ddk.1
del %1\vddv7vga\bld_ddkd.bat

md %1\vddvga
copy vxd\vdd\*.asm %1\vddvga
copy vxd\vdd\*.inc %1\vddvga
copy vxd\vdd\vga\*.def %1\vddvga
copy vxd\vdd\8514\*.def %1\vddvga
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vddvga\bld_ddkd.bat
tools\run -d%1\vddvga bld_ddkd vddvga -DVGA -DVGA31 -DSysVMin2ndBank

tools\sed "s/vddvga/vdd8514/g" %1\vddvga\makefile. > %1\vddvga\make8514.
tools\sed "s/vdd8514.obj/vddvga.obj/g" %1\vddvga\make8514. > %1\bld_ddk.1
tools\sed "s/vdd8514.lst/vddvga.lst/g" %1\bld_ddk.1 > %1\vddvga\make8514.
tools\sed "s/vdd8514.asm/vddvga.asm/g" %1\vddvga\make8514. > %1\bld_ddk.1
tools\sed "s/Version=-DVGA /Version=-DVGA8514 /" %1\bld_ddk.1 > %1\vddvga\make8514.
tools\sed "s/vddvga/vdd8514/g" %1\vddvga\vddvga.lnk > %1\bld_ddk.1
tools\sed "s/vdd8514.obj/vddvga.obj/g" %1\bld_ddk.1 > %1\vddvga\vdd8514.lnk

del %1\vddvga\makevga
ren %1\vddvga\makefile makevga
del %1\bld_ddk.1
del %1\vddvga\bld_ddkd.bat

md %1\vddcga
copy vxd\cga\*.asm %1\vddcga
copy vxd\cga\*.inc %1\vddcga
copy vxd\cga\*.def %1\vddcga
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vddcga\bld_ddkd.bat
tools\run -d%1\vddcga bld_ddkd vddcga
del %1\vddcga\bld_ddkd.bat

md %1\vddherc
copy vxd\herc\*.asm %1\vddherc
copy vxd\herc\*.inc %1\vddherc
copy vxd\herc\*.def %1\vddherc
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vddherc\bld_ddkd.bat
tools\run -d%1\vddherc bld_ddkd vddherc
del %1\vddherc\bld_ddkd.bat


md %1\vdmad
copy vxd\vdmad\*.asm %1\vdmad
copy vxd\vdmad\*.inc %1\vdmad
copy vxd\vdmad\*.def %1\vdmad
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vdmad\bld_ddkd.bat
tools\run -d%1\vdmad bld_ddkd vdmad
del %1\vdmad\bld_ddkd.bat

md %1\vkd
copy vxd\vkd\*.asm %1\vkd
copy vxd\vkd\*.inc %1\vkd
copy vxd\vkd\*.def %1\vkd
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vkd\bld_ddkd.bat
tools\run -d%1\vkd bld_ddkd vkd -DSupport_Reboot
del %1\vkd\bld_ddkd.bat

md %1\vmd
copy vxd\vmd\*.asm %1\vmd
copy vxd\vmd\*.inc %1\vmd
copy vxd\vmd\*.def %1\vmd
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vmd\bld_ddkd.bat
tools\run -d%1\vmd bld_ddkd vmd
del %1\vmd\bld_ddkd.bat

md %1\vcd
copy vxd\vcd\*.asm %1\vcd
copy vxd\vcd\*.inc %1\vcd
copy vxd\vcd\*.def %1\vcd
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vcd\bld_ddkd.bat
tools\run -d%1\vcd bld_ddkd vcd -DSHARE_IRQ
del %1\vcd\bld_ddkd.bat

md %1\combuff
copy vxd\combuff\*.asm %1\combuff
copy vxd\combuff\*.inc %1\combuff
copy vxd\combuff\*.def %1\combuff
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\combuff\bld_ddkd.bat
tools\run -d%1\combuff bld_ddkd combuff
del %1\combuff\bld_ddkd.bat

md %1\vfd
copy vxd\vfd\*.asm %1\vfd
copy vxd\vfd\*.inc %1\vfd
copy vxd\vfd\*.def %1\vfd
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vfd\bld_ddkd.bat
tools\run -d%1\vfd bld_ddkd vfd
del %1\vfd\bld_ddkd.bat

md %1\biosxlat
copy vxd\biosxlat\*.asm %1\biosxlat
copy vxd\biosxlat\*.inc %1\biosxlat
copy vxd\biosxlat\*.def %1\biosxlat
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\biosxlat\bld_ddkd.bat
tools\run -d%1\biosxlat bld_ddkd biosxlat
del %1\biosxlat\bld_ddkd.bat

md %1\int13
copy vxd\int13\*.asm %1\int13
copy vxd\int13\*.inc %1\int13
copy vxd\int13\*.def %1\int13
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\int13\bld_ddkd.bat
tools\run -d%1\int13 bld_ddkd int13
del %1\int13\bld_ddkd.bat

md %1\wdctrl
copy vxd\wdctrl\*.asm %1\wdctrl
copy vxd\wdctrl\*.inc %1\wdctrl
copy vxd\wdctrl\*.def %1\wdctrl
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\wdctrl\bld_ddkd.bat
tools\run -d%1\wdctrl bld_ddkd wdctrl
del %1\wdctrl\bld_ddkd.bat

md %1\ldosnet
copy history\dosnet\*.asm %1\ldosnet
copy history\dosnet\*.inc %1\ldosnet
copy history\dosnet\dosnet.def %1\ldosnet\ldosnet.def
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\ldosnet\bld_ddkd.bat
tools\run -d%1\ldosnet bld_ddkd ldosnet
del %1\ldosnet\bld_ddkd.bat

md %1\vnetbios
copy vxd\vnetbios\*.asm %1\vnetbios
copy vxd\vnetbios\*.inc %1\vnetbios
copy vxd\vnetbios\*.def %1\vnetbios
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vnetbios\bld_ddkd.bat
tools\run -d%1\vnetbios bld_ddkd vnetbios
del %1\vnetbios\bld_ddkd.bat

md %1\vpd
copy vxd\vpd\*.asm %1\vpd
copy vxd\vpd\*.inc %1\vpd
copy vxd\vpd\*.def %1\vpd
tools\sed -f %1\bld_ddk.0 batch\bld_ddkd.bat > %1\vpd\bld_ddkd.bat
tools\run -d%1\vpd bld_ddkd vpd
del %1\vpd\bld_ddkd.bat

md %1\oemfonts
copy vmdosapp\fonts\*.asm %1\oemfonts
copy vmdosapp\fonts\*.rc %1\oemfonts
copy vmdosapp\fonts\*.inc %1\oemfonts
copy include\cmacros.inc %1\oemfonts
copy vmdosapp\fonts\*.fnt %1\oemfonts
tools\sed "s/\.\.\\\.\.\\TOOLS\\//" vmdosapp\fonts\cga40.def > %1\oemfonts\cga40.def
tools\sed "s/\.\.\\\.\.\\TOOLS\\//" vmdosapp\fonts\cga80.def > %1\oemfonts\cga80.def
tools\sed "s/\.\.\\\.\.\\TOOLS\\//" vmdosapp\fonts\ega40.def > %1\oemfonts\ega40.def
tools\sed "s/\.\.\\\.\.\\TOOLS\\//" vmdosapp\fonts\ega80.def > %1\oemfonts\ega80.def
tools\sed "s/\.\.\\\.\.\\TOOLS\\//" vmdosapp\fonts\herc.def > %1\oemfonts\herc.def
copy vmdosapp\fonts\makefont. %1\oemfonts\makefile.
copy vmdosapp\fonts\fonts. %1\oemfonts

md %1\grabbers
copy vmdosapp\grabpnt.inc %1\grabbers
copy include\wcmacros.inc %1\grabbers
copy vmdosapp\grabber\*.inc %1\grabbers
copy vmdosapp\grabber\*.asm %1\grabbers
tools\sed "s/\.\.\\\.\.\\TOOLS\\//" vmdosapp\grabber\grabber.def > %1\grabbers\grabber.def
copy vmdosapp\grabber\*.rc %1\grabbers
copy vmdosapp\grabber\makeega. %1\grabbers\makefile
copy vmdosapp\grabber\makevga. %1\grabbers
copy vmdosapp\grabber\makedib. %1\grabbers
copy vmdosapp\grabber\makecga. %1\grabbers
copy vmdosapp\grabber\makeherc. %1\grabbers
copy vmdosapp\grabber\makeplsm. %1\grabbers
copy vmdosapp\grabber\makeplsm. %1\grabbers
del %1\grabbers\8514*.*
del %1\grabbers\grb8514.rc

del %1\bld_ddk.0
goto end

:WRONGDIRRET
@echo This batch file must be run from the RETAIL enlistment of the Win386
@echo project.  Please try again.
goto USAGE

:WRONGDIRDBG
@echo %2 is not enlisted in the Win386 project (DEBUG) version.  
@echo Please try again.
goto USAGE


:USAGE
@echo USAGE:  %0 [drive]:[directory] [DEBUG tree]
@echo where:  [drive]:[directory] is the TARGET drive and directory.
@echo         [DEBUG tree] is the path to the root of the DEBUG enlistment.

:end
@echo on
