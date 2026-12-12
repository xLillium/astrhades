@echo off
setlocal
cd /d "%~dp0"
if not defined WICKED_HOME set "WICKED_HOME=%USERPROFILE%\tools\WickedEngine"
if not exist "%WICKED_HOME%\source\build\WickedEngine\WickedEngine.lib" (
    echo Set WICKED_HOME to the folder containing the Wicked Engine source and build.
    echo See docs\building.md for setup or download the ready-to-play game from
    echo https://github.com/xLillium/astrhades/releases/latest
    exit /b 1
)
if exist "%WICKED_HOME%\msvc_env.bat" (
    call "%WICKED_HOME%\msvc_env.bat" cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl
    if errorlevel 1 exit /b 1
    call "%WICKED_HOME%\msvc_env.bat" cmake --build build --parallel 6
    if errorlevel 1 exit /b 1
    exit /b 0
)
rem Standard x64 Native Tools Command Prompt, no custom helper required.
where cl.exe >nul 2>nul
if errorlevel 1 (
    echo Run Build.bat from an x64 Native Tools Command Prompt for Visual Studio.
    exit /b 1
)
if exist "%WICKED_HOME%\sdk_overlay\d3dcommon.h" set "INCLUDE=%WICKED_HOME%\sdk_overlay;%INCLUDE%"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl
if errorlevel 1 exit /b 1
cmake --build build --parallel 6
exit /b %errorlevel%
