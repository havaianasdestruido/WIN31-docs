cd ..
REM batch file to build VMM & devices


cd vmm\debug
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vmmdebug.txt
del msgfile.txt
cd ..\..

cd vmm\mmgr
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\mmgr.txt
del msgfile.txt
cd ..\..

cd vmm\loader
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\loader.txt
del msgfile.txt
cd ..\..

cd vmm
IF EXIST makefile ..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vmm.txt
del msgfile.txt
cd ..

cd vxd\biosxlat
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\biosxlat.txt
del msgfile.txt
cd ..\..

cd vxd\debug
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\debug.txt
del msgfile.txt
cd ..\..

cd vxd\dosmgr
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\dosmgr.txt
del msgfile.txt
cd ..\..

cd vxd\dosnet
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\dosnet.txt
del msgfile.txt
cd ..\..

cd vxd\ebios
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\ebios.txt
del msgfile.txt
cd ..\..

cd vxd\cga
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\cga.txt
del msgfile.txt
cd ..\..

cd vxd\herc
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\herc.txt
del msgfile.txt
cd ..\..

cd vxd\ega
IF EXIST makefile ..\..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\ega.txt
del msgfile.txt
cd ..\..

cd vxd\pageswap
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\pageswap.txt
del msgfile.txt
cd ..\..

cd vxd\parity
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\parity.txt
del msgfile.txt
cd ..\..

cd vxd\reboot
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\reboot.txt
del msgfile.txt
cd ..\..

cd vxd\shell
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\shell.txt
del msgfile.txt
cd ..\..

cd vxd\vcd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vcd.txt
del msgfile.txt
cd ..\..

cd vxd\vdmad
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vdmad.txt
del msgfile.txt
cd ..\..

cd vxd\vfd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vfd.txt
del msgfile.txt
cd ..\..

cd vxd\vhd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vhd.txt
del msgfile.txt
cd ..\..

cd vxd\fastdisk
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\fastdisk.txt
del msgfile.txt
cd ..\..

cd vxd\vkd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vkd.txt
del msgfile.txt
cd ..\..

cd vxd\vmcpd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vmcpd.txt
del msgfile.txt
cd ..\..

cd vxd\vmd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vmd.txt
del msgfile.txt
cd ..\..

cd vxd\vmpoll
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vmpoll.txt
del msgfile.txt
cd ..\..

cd vxd\vnetbios
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vnetbios.txt
del msgfile.txt
cd ..\..

cd vxd\vpd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vpd.txt
del msgfile.txt
cd ..\..

cd vxd\vpicd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vpicd.txt
del msgfile.txt
cd ..\..

cd vxd\vprod
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vprod.txt
del msgfile.txt
cd ..\..

cd vxd\vsd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vsd.txt
del msgfile.txt
cd ..\..

cd vxd\vtd
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\vtd.txt
del msgfile.txt
cd ..\..

cd vxd\v86mmgr
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\v86mmgr.txt
del msgfile.txt
cd ..\..

cd vxd\windebug
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\windebug.txt
del msgfile.txt
cd ..\..

cd vxd\cdpscsi
IF EXIST makefile ..\..\tools\nmake msg
IF ERRORLEVEL 1 goto exit
copy msgfile.txt %1\cdpscsi.txt
del msgfile.txt
cd ..\..

:exit
