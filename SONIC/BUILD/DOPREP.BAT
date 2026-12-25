echo on

cd \sonic\rbin
out *.*
echo y | del *.*

cd \sonic\rinc
out *.*
in -i mmsysver.h mmsysver.ver
echo y | del *.*

cd \sonic\rlib
out *.*
echo y | del *.*

cd \sonic\retail
out *.*
echo y | del *.*

cd \sonic\sdk\debug
out *.*
echo y | del *.*

cd \sonic\sdk\nodebug
out *.*
echo y | del *.*

cd \sonic\sdk\inc
out *.*
echo y | del *.*

cd \sonic\sdk\dll
out *.*
in -i oemsetup.inf
echo y | del *.*

cd \sonic\sdk\wlib
out *.*
echo y | del *.*

cd \sonic\ddk
out mmddk.inc
out mmddk.h
del mmddk.inc
del mmddk.h

cd \sonic\rinc
out mmsysver.h
edit mmsysver.h
in mmsysver.h

cd \sonic\build
echo Don't forget to check MMSYSVER.H IN



