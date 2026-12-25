cd ..
REM batch file to build VMM & devices

if (%2)==(stripsym) del win386.ssm
if (%2)==(stripsym) goto skipvmm

set BLDALL=T

cd vmm\debug
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vmm\mmgr
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vmm\loader
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vmm
IF EXIST makefile ..\tools\xmsmake norecur
IF ERRORLEVEL 1 goto exit
cd ..
:skipvmm

cd vxd\biosxlat
IF EXIST makefile ..\..\tools\xmsmake ..\..\biosxlat.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\debug
IF EXIST makefile ..\..\tools\xmsmake ..\..\debug.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\dosmgr
IF EXIST makefile ..\..\tools\xmsmake ..\..\dosmgr.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\dosnet
IF EXIST makefile ..\..\tools\xmsmake ..\..\dosnet.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\ebios
IF EXIST makefile ..\..\tools\xmsmake ..\..\ebios.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\aebios
IF EXIST makefile ..\..\tools\xmsmake ..\..\aebios.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\hpebios
IF EXIST makefile ..\..\tools\xmsmake ..\..\hpebios.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\cga
IF EXIST makefile ..\..\tools\xmsmake ..\..\vddcga.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\herc
IF EXIST makefile ..\..\tools\xmsmake ..\..\vddherc.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\ega\ega
IF EXIST makefile ..\..\..\tools\xmsmake ..\..\..\vddega.386
IF EXIST makefile ..\..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..\..

cd vxd\ega\vga
IF EXIST makefile ..\..\..\tools\xmsmake ..\..\..\vddvga.386
IF EXIST makefile ..\..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..\..

cd vxd\ega\8514
IF EXIST makefile ..\..\..\tools\xmsmake ..\..\..\vdd8514.386
IF EXIST makefile ..\..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..\..

cd vxd\ega\ctvga
IF EXIST makefile ..\..\..\tools\xmsmake ..\..\..\vddct441.386
IF EXIST makefile ..\..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..\..

cd vxd\pageswap
IF EXIST makefile ..\..\tools\xmsmake ..\..\pageswap.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\parity
IF EXIST makefile ..\..\tools\xmsmake ..\..\parity.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\reboot
IF EXIST makefile ..\..\tools\xmsmake ..\..\reboot.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\shell
IF EXIST makefile ..\..\tools\xmsmake ..\..\wshell.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vcd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vcd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\combuff
IF EXIST makefile ..\..\tools\xmsmake ..\..\combuff.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vdmad
IF EXIST makefile ..\..\tools\xmsmake ..\..\vdmad.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vfd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vfd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vhd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vhd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

if %2 == stripsym goto skipfd
cd vxd\fastdisk
IF EXIST makefile ..\..\tools\xmsmake ..\..\fastdisk.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..
:skipfd

cd vxd\vkd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vkd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vmcpd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vmcpd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vmd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vmd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vmpoll
IF EXIST makefile ..\..\tools\xmsmake ..\..\vmpoll.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vnetbios
IF EXIST makefile ..\..\tools\xmsmake ..\..\vnetbios.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vpd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vpd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vpicd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vpicd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vprod
IF EXIST makefile ..\..\tools\xmsmake ..\..\vprod.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vsd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vsd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\vtd
IF EXIST makefile ..\..\tools\xmsmake ..\..\vtd.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\v86mmgr
IF EXIST makefile ..\..\tools\xmsmake ..\..\v86mmgr.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\lanman10
IF EXIST makefile ..\..\tools\xmsmake ..\..\lanman10.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\baninst
IF EXIST makefile ..\..\tools\xmsmake ..\..\baninst.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

REM cd vxd\v7vdd
REM IF NOT EXIST v7 GOTO EndV7
REM ..\..\tools\make opt="-DV7VGA" v7
REM IF ERRORLEVEL 1 goto exit
REM copy vddv7vga.386 ..\..
REM copy vddv7vga.sym ..\..
REM :EndV7
REM cd ..\..

cd vxd\vnetw
IF NOT EXIST vnetware GOTO EndVNetWare
..\..\tools\make vnetware
IF ERRORLEVEL 1 goto exit
copy vnetware.386 ..\..
copy vnetware.sym ..\..
:EndVNetWare
cd ..\..

cd vxd\vipx
IF NOT EXIST vipx GOTO EndVipx
..\..\tools\make vipx
IF ERRORLEVEL 1 goto exit
copy vipx.386 ..\..
copy vipx.sym ..\..
:EndVipx
cd ..\..

cd vxd\windebug
IF EXIST makefile ..\..\tools\xmsmake ..\..\windebug.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

cd vxd\cdpscsi
IF EXIST makefile ..\..\tools\xmsmake ..\..\cdpscsi.386
IF EXIST makefile ..\..\tools\xmsmake %2
IF ERRORLEVEL 1 goto exit
cd ..\..

if (%2) == (stripsym) goto combsyms

set BLDALL=

cd vmm
IF EXIST makefile ..\tools\xmsmake win386
IF ERRORLEVEL 1 goto exit
cd ..

IF NOT *%1 == * bldda
goto exit

:combsyms
cd vmm
xmsmake stripsym
cd ..
del win386.bak
del win386s.sym
ren win386.ssm win386s.sym

:exit
