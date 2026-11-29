@echo off
rem From a fresh clone to a configured tree, from any working directory. Runs, from the repository root:
rem   tools\build_c.cmd                                  (the C tools, into build\tools\)
rem   build\tools\doctor.exe --fix toolchain orig        (tools\bin, tools\compilers, orig\GORMITI\sys\main.dol)
rem   build\tools\configure.exe                          (build.ninja, objdiff.json)
rem The game files are never downloaded: copy them into orig\GORMITI\ first (orig\INVENTORY.md). Then run
rem build\tools\gate.exe. Options are passed to build_c.cmd (--parallel N).
setlocal EnableExtensions
set "ROOT=%~dp0.."
if /i "%~1"=="--help" goto usage
if /i "%~1"=="-h" goto usage
if /i "%~1"=="/?" goto usage
call "%~dp0build_c.cmd" %*
if errorlevel 1 exit /b %ERRORLEVEL%
pushd "%ROOT%" || exit /b 2
"build\tools\doctor.exe" --fix toolchain orig
if errorlevel 1 goto fail
"build\tools\configure.exe"
if errorlevel 1 goto fail
popd
echo bootstrap: done; next: build\tools\gate.exe
exit /b 0

:fail
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%

:usage
echo Usage: bootstrap.cmd [--parallel N ^| -j N] [--help]
echo   Builds the C tools, installs the pinned toolchain and the compilers, checks orig\GORMITI against
echo   orig\INVENTORY.md and derives sys\main.dol, then configures the build. Next: build\tools\gate.exe
exit /b 0
