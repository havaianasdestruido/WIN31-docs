@echo off

if (%1)==() goto ERREND

echo List File	_LTEXT	_LDATA	Per-VM-Mem	Locked-Mem	Unlocked-Mem	Locked-Per-VM-Mem	Unlocked-Per-VM-Mem	Mem-Comment>\listsize.txt

:top
walk /p /d %1 command /c gs2 %%s

shift
if NOT (%1)==() goto top

goto EGRESS

:ERREND
echo 
echo USAGE:  %0 [dir1] [dir2] ...
echo    EG:  %0 vmm
echo         %0 vmm vxd
echo 

:EGRESS
