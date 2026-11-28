@echo off
:: ---------------------------------------------------------------------------
::  THE CASTLE - compila ed esegue l'harness di test senza Unreal.
::  Va lanciato da "x64 Native Tools Command Prompt for VS 2022"
::  (o da un prompt in cui cl.exe sia nel PATH).
::  Output: Tools\Headless\out\*.bmp e audio.wav
:: ---------------------------------------------------------------------------
setlocal
pushd "%~dp0"
set CORE=..\..\Source\TheCastle\Private\Core
set DATA=..\..\..\..\data
if not exist out mkdir out
cl /nologo /std:c++17 /EHsc /O2 /W3 /I"%DATA%" /Fe:out\castle_headless.exe /Fo:out\ ^
   HeadlessMain.cpp %CORE%\CastleHardware.cpp %CORE%\CastlePsg.cpp %CORE%\CastlePawn.cpp ^
   %CORE%\CastleSupport.cpp %CORE%\CastleSeg3.cpp %CORE%\CastleSeg4.cpp %CORE%\CastleSeg7.cpp ^
   %CORE%\CastleAudio.cpp %CORE%\CastleV9.cpp %CORE%\CastleMain.cpp %CORE%\CastleMachine.cpp
if errorlevel 1 goto :fail
out\castle_headless.exe out
popd
exit /b 0
:fail
echo Compilazione fallita
popd
exit /b 1
