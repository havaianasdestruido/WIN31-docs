echo off
echo +----------------------------------------------------------------------+
echo :  Make TIGA Windows Host driver (.drv)                                :
echo +----------------------------------------------------------------------+
if not exist tiga.drv goto :NOOLDDRV
del tiga.drv
:NOOLDDRV
:MAKE31
echo [ Building TIGA31.DRV - (Win 3.1 multiple resources) ]
touch init.asm
copy tiga31.def tiga.def      >nul
xmsmake OPT=-dBigRes=1 OPT2=-dWINVER=30Ah tiga.drv
copy tiga.drv tiga31.drv       >nul
copy tiga.map tiga31.map       >nul
copy tiga.sym tiga31.sym       >nul
goto END
:END

