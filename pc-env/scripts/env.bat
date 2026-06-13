@echo off
if not defined ROOT set "ROOT=%CD%"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"

set "PCENV=%ROOT%\pc-env"
set "ARM2D_SRC=%ROOT%\Arm-2D"
set "SRC_TEMPLATE=%ARM2D_SRC%\examples\[template][pc][vscode]"

set "MINGW32_ROOT=%PCENV%\tools\mingw32"
set "MINGW32_BIN=%MINGW32_ROOT%\bin"

set "OFFLINE_ROOT=%PCENV%\offline"
set "RUNTIME_ROOT=%PCENV%\runtime"
set "WORK_ROOT=%RUNTIME_ROOT%\work"
set "WORK_ARM2D=%WORK_ROOT%\Arm-2D"
set "WORK_TEMPLATE=%WORK_ARM2D%\examples\[template][pc][vscode]"
set "WORK_BUILD=%WORK_ROOT%\build"
set "WORK_OBJ=%WORK_ROOT%\obj"

rem These paths are relative to SRC_TEMPLATE and are passed to the template Makefile.
set "WORK_BUILD_MAKE=../../../pc-env/runtime/work/build"
set "WORK_OBJ_MAKE=../../../pc-env/runtime/work/obj"

set "PCENV_TMP=%RUNTIME_ROOT%\tmp"
if not exist "%PCENV_TMP%" mkdir "%PCENV_TMP%"

set "TEMP=%PCENV_TMP%"
set "TMP=%PCENV_TMP%"
set "TMPDIR=%PCENV_TMP%"

set "PATH=%MINGW32_BIN%;%PATH%"
