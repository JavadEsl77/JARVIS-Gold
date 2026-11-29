@echo off
setlocal
set "QT_ROOT=C:\Users\JaWaD.Esl\AppData\Local\JarvisQt\6.8.3\mingw_64"
set "MINGW_ROOT=C:\Users\JaWaD.Esl\AppData\Local\JarvisQt\Tools\mingw1310_64"
set "PATH=%MINGW_ROOT%\bin;%QT_ROOT%\bin;%PATH%"
call "%QT_ROOT%\bin\qt-cmake.bat" -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_MAKE_PROGRAM="%MINGW_ROOT%\bin\mingw32-make.exe"
if errorlevel 1 exit /b %errorlevel%
cmake --build build-mingw -j 6
if errorlevel 1 exit /b %errorlevel%
"%QT_ROOT%\bin\windeployqt.exe" --release --qmldir . --compiler-runtime build-mingw\JARVIS-Gold-Qt-Prototype.exe
if errorlevel 1 exit /b %errorlevel%
endlocal
