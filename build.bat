@echo off

setlocal

call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64

set PROTOTYPE=09d

if not exist build\%PROTOTYPE% (
    mkdir build\%PROTOTYPE%
)

set CL_FLAGS=/EHsc /std:c++17 /DUNICODE /D_UNICODE /I external\webview2\include
set OBJECTS=

call :compile prototypes\%PROTOTYPE%\main.cpp prototype_main
call :compile runtime\response.cpp runtime_response
call :compile runtime\request.cpp runtime_request
call :compile runtime\dispatcher.cpp runtime_dispatcher
call :compile runtime\capabilities\capabilities.cpp runtime_capabilities_registry
call :compile runtime\capabilities\ping.cpp runtime_capabilities_ping
call :compile runtime\capabilities\version.cpp runtime_capabilities_version
call :compile runtime\capabilities\close.cpp runtime_capabilities_close
call :compile runtime\capabilities\sirs.cpp runtime_capabilities_sirs
call :compile runtime\capabilities\ipc.cpp runtime_capabilities_ipc
call :compile runtime\capabilities\filesystem.cpp runtime_capabilities_filesystem
call :compile runtime\capabilities\cache.cpp runtime_capabilities_cache
call :compile runtime\capabilities\process.cpp runtime_capabilities_process
call :compile runtime\capabilities\utilities.cpp runtime_capabilities_utilities
call :compile runtime\ipc\bus.cpp runtime_ipc_bus
call :compile runtime\filesystem\filesystem.cpp runtime_filesystem
call :compile runtime\cache\cache.cpp runtime_cache
call :compile runtime\process\process.cpp runtime_process
call :compile runtime\utilities\utilities.cpp runtime_utilities
call :compile runtime\windows_backend.cpp runtime_windows_backend

link ^
%OBJECTS% ^
/LIBPATH:external\webview2\x64 ^
WebView2LoaderStatic.lib ^
dcomp.lib ^
user32.lib ^
gdi32.lib ^
ole32.lib ^
shell32.lib ^
windowscodecs.lib ^
advapi32.lib ^
crypt32.lib ^
wevtapi.lib ^
/OUT:build\%PROTOTYPE%\prototype.exe

if errorlevel 1 (
    echo.
    echo ===== BUILD FAILED =====
    exit /b 1
)

echo.
echo ===== BUILD SUCCESS =====
echo.
echo Launching...

start "" build\%PROTOTYPE%\prototype.exe

exit /b 0

:compile
cl %CL_FLAGS% /c %1 /Fo:build\%PROTOTYPE%\%2.obj
if errorlevel 1 exit /b 1
set OBJECTS=%OBJECTS% build\%PROTOTYPE%\%2.obj
exit /b 0
