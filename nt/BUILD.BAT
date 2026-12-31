@echo off
rem Native Windows Borland C++ 5.0 (BCC32 + TLINK32) build for CPTDAWN.DLL (Worldgroup 3.x NT)
if "%BC5%"=="" set BC5=C:\BC5
if "%WGDEV%"=="" set WGDEV=C:\WGDEV
if not exist obj mkdir obj
if not exist out mkdir out
set CFLAGS=-c -3 -Od -k- -a4 -WM -D_RTLDLL -K -w- -DGCWINNT -DSTATIC=static -Dbtvblk=dfablk -DBTVFILE=DFAFILE -DMSGFILE=HMCVFILE -Dfar= -D_far= -D__far= -Dnear= -Dhuge=
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWN.obj ..\dos\SRC\DAWN.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNUTL.obj ..\dos\SRC\DAWNUTL.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNROUT.obj ..\dos\SRC\DAWNROUT.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNCOMM.obj ..\dos\SRC\DAWNCOMM.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNZAP.obj ..\dos\SRC\DAWNZAP.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNCOMB.obj ..\dos\SRC\DAWNCOMB.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNTIME.obj ..\dos\SRC\DAWNTIME.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNMONS.obj ..\dos\SRC\DAWNMONS.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNMAP.obj ..\dos\SRC\DAWNMAP.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNHAPP.obj ..\dos\SRC\DAWNHAPP.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNITMS.obj ..\dos\SRC\DAWNITMS.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\DAWNMINE.obj ..\dos\SRC\DAWNMINE.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\wg3_compat.obj wg3_compat.c
if errorlevel 1 exit /b 1
%BC5%\BIN\TLINK32 -V3.10 -Tpd -ap -m -s -L%BC5%\LIB %BC5%\LIB\C0D32.OBJ obj\DAWN.obj+obj\DAWNUTL.obj+obj\DAWNROUT.obj+obj\DAWNCOMM.obj+obj\DAWNZAP.obj+obj\DAWNCOMB.obj+obj\DAWNTIME.obj+obj\DAWNMONS.obj+obj\DAWNMAP.obj+obj\DAWNHAPP.obj+obj\DAWNITMS.obj+obj\DAWNMINE.obj+obj\wg3_compat.obj,out\CPTDAWN.DLL,out\CPTDAWN.MAP,%BC5%\LIB\CW32MTI.LIB+%BC5%\LIB\IMPORT32.LIB+%WGDEV%\LIB\wgserver.lib+%WGDEV%\LIB\galgsbl.lib+%WGDEV%\LIB\galme.lib,CPTDAWN.DEF
if errorlevel 1 exit /b 1
if exist CPTDTXT.MSG %WGDEV%\BIN\WGSMSX.EXE CPTDTXT.MSG
if exist CPTDRMS.MSG %WGDEV%\BIN\WGSMSX.EXE CPTDRMS.MSG
echo Built out\CPTDAWN.DLL
