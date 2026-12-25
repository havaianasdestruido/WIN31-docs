ECHO OFF

if (%makedoc%)==() goto ABORTDOC
IF NOT EXIST .\WIN386.MK GOTO ABORTDOC

ECHO Documentation will be in project root directory

DEL DOC.TXT
DEL MSG.TXT

ECHO *************************************************************** >>DOC.TXT
ECHO *************************************************************** >>DOC.TXT
ECHO Loader documentation >>DOC.TXT
ECHO --------------------------------------------------------------- >>DOC.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO Loader documentation >>MSG.TXT
ECHO --------------------------------------------------------------- >>MSG.TXT

cd vmm\loader
NMAKE
type DOCFILE.TXT >>..\DOC.TXT
type MSGFILE.TXT >>..\MSG.TXT
cd ..\..


ECHO *************************************************************** >>DOC.TXT
ECHO *************************************************************** >>DOC.TXT
ECHO VMM documentation >>DOC.TXT
ECHO --------------------------------------------------------------- >>DOC.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO VMM documentation >>MSG.TXT
ECHO --------------------------------------------------------------- >>MSG.TXT

cd vmm\mmgr
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vmm\debug
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vmm
NMAKE
type DOCFILE.TXT >>..\DOC.TXT
type MSGFILE.TXT >>..\MSG.TXT
cd ..


ECHO *************************************************************** >>DOC.TXT
ECHO *************************************************************** >>DOC.TXT
ECHO VxD documentation >>DOC.TXT
ECHO --------------------------------------------------------------- >>DOC.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO VxD documentation >>MSG.TXT
ECHO --------------------------------------------------------------- >>MSG.TXT

cd vxd\vkd
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vdmad\.
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\reboot\.
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\ebios\.
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..
cd vxd\debug
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vpicd
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vmpoll
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vmcpd
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vmd
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

rem cd vxd\vexecd
rem NMAKE
rem type DOCFILE.TXT >>..\..\DOC.TXT
rem type MSGFILE.TXT >>..\..\MSG.TXT
rem cd ..\..

rem cd vxd\vhirqd
rem NMAKE
rem type DOCFILE.TXT >>..\..\DOC.TXT
rem type MSGFILE.TXT >>..\..\MSG.TXT
rem cd ..\..

cd vxd\vtd
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vpd
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vnetbios
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vcd
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vprod
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vsd
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\parity
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\pageswap
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\dosmgr
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\shell
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

rem cd vxd\shell\wshell
rem NMAKE
rem type DOCFILE.TXT >>..\..\..\DOC.TXT
rem type MSGFILE.TXT >>..\..\..\MSG.TXT
rem cd ..\..\..

rem cd vxd\shell\dshell
rem NMAKE
rem type DOCFILE.TXT >>..\..\..\DOC.TXT
rem type MSGFILE.TXT >>..\..\..\MSG.TXT
rem cd ..\..\..

cd vxd\biosxlat
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\v86mmgr
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\ega
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\vdd
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\AEBIOS
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\BANINST
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\CDPSCSI
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\CGA
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\COMBUFF
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\DOSNET
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\FASTDISK
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\HERC
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\HPEBIOS
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

rem cd vxd\INT31
rem NMAKE
rem type DOCFILE.TXT >>..\..\DOC.TXT
rem type MSGFILE.TXT >>..\..\MSG.TXT
rem cd ..\..

cd vxd\INTTRACE
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\LANMAN10
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

rem cd vxd\NETWORK
rem NMAKE
rem type DOCFILE.TXT >>..\..\DOC.TXT
rem type MSGFILE.TXT >>..\..\MSG.TXT
rem cd ..\..

cd vxd\VFD
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\VHD
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\VIPX
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\VNETW
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\BIOSHOOK
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\BLOCKDEV
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\WINDEBUG
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

rem cd vxd\WINLOAD
rem NMAKE
rem type DOCFILE.TXT >>..\..\DOC.TXT
rem type MSGFILE.TXT >>..\..\MSG.TXT
rem cd ..\..

cd vxd\INT13
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

cd vxd\WDCTRL
NMAKE
type DOCFILE.TXT >>..\..\DOC.TXT
type MSGFILE.TXT >>..\..\MSG.TXT
cd ..\..

ECHO *************************************************************** >>DOC.TXT
ECHO *************************************************************** >>DOC.TXT
ECHO VMDOSAPP documentation >>DOC.TXT
ECHO --------------------------------------------------------------- >>DOC.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO VMDOSAPP documentation >>MSG.TXT
ECHO --------------------------------------------------------------- >>MSG.TXT

cd vmdosapp
NMAKE
type DOCFILE.TXT >>..\DOC.TXT
type MSGFILE.TXT >>..\MSG.TXT
cd ..

ECHO *************************************************************** >>DOC.TXT
ECHO *************************************************************** >>DOC.TXT
ECHO INCLUDE documentation >>DOC.TXT
ECHO --------------------------------------------------------------- >>DOC.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO *************************************************************** >>MSG.TXT
ECHO INCLUDE documentation >>MSG.TXT
ECHO --------------------------------------------------------------- >>MSG.TXT

cd include
NMAKE
type DOCFILE.TXT >>..\DOC.TXT
type MSGFILE.TXT >>..\MSG.TXT
cd ..
GOTO ALLDONE


:ABORTDOC

ECHO Not in WIN386 project root or MAKEDOC variable not set. 
ECHO CD to root directory and try again.



:ALLDONE
