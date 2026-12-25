mkdir %1
mkdir %1\resource
mkdir %1\debug
mkdir %1\nodebug
mkdir %1\symbols
mkdir %1\symbols\debug
mkdir %1\symbols\nodebug
mkdir %1\sdk
mkdir %1\ddk

copy c:\sonic\resource %1\resource

copy c:\sonic\retail\*.* %1\nodebug
del %1\nodebug\*.sym
del %1\nodebug\mcipionr.drv
copy c:\sonic\retail\*.sym %1\symbols\nodebug\*.sym

copy c:\sonic\rbin\*.* %1\debug
del %1\debug\*.sym
copy c:\sonic\rbin\*.sym %1\symbols\debug\*.sym

xcopy c:\sonic\sdk  %1\sdk /s
xcopy c:\sonic\ddk  %1\ddk /s



