@echo off
setlocal
if "%~2"=="" (
    echo Usage: build.cmd directory-containing-game.h output.exe
    exit /b 2
)
if not exist "%SDL2_DIR%\lib\x64\SDL2.lib" (
    echo Missing SDL2 x64 SDK. Set SDL2_DIR to the --work path used by sdl_windows.py.
    exit /b 2
)
set "CONFIG=%~f1"
set "OUTPUT=%~f2"
if not exist "%CONFIG%\game.h" (
    echo Missing game.h in "%CONFIG%"
    exit /b 2
)
if not exist "%~dp2" mkdir "%~dp2"
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
)
if defined VSPATH call "%VSPATH%\Common7\Tools\VsDevCmd.bat" -no_logo -host_arch=x64 -arch=x64
pushd "%CONFIG%" || exit /b 1
rc.exe /nologo /fo icon.res icon.rc || exit /b 1
cl.exe /MP4 /nologo /std:c++20 /utf-8 /W4 /DNDEBUG /EHsc /O2 /MT /DUNICODE /D_UNICODE /I"%CONFIG%" /I"%SDL2_DIR%\include" /I"%CONFIG%\imgui" /Fe"%OUTPUT%" "%~dp0host.cpp" imgui\imgui.cpp imgui\imgui_draw.cpp imgui\imgui_widgets.cpp imgui\imgui_tables.cpp imgui\backends\imgui_impl_sdlrenderer2.cpp icon.res /link /Brepro /SUBSYSTEM:WINDOWS /ENTRY:wmainCRTStartup shell32.lib ole32.lib uuid.lib bcrypt.lib comdlg32.lib gdi32.lib user32.lib winmm.lib "%SDL2_DIR%\lib\x64\SDL2.lib"
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
