@echo off
setlocal
cd /d "%~dp0"
if not exist "bin\AshenVow.exe" (
    if not exist "Build.bat" (
        echo Extract the entire Ashen Vow folder before launching.
        pause
        exit /b 1
    )
    call "%~dp0Build.bat"
    if errorlevel 1 (
        pause
        exit /b 1
    )
)
start "Ashen Vow" /D "%~dp0bin" "%~dp0bin\AshenVow.exe" %*
