@echo off
rem Project Unknown (new VISE menu) - build ProjectUnknown.asi with MSVC.
rem Put this folder next to the old project, or copy sdk\vicehook next to it.
rem Set NOPAUSE=1 for scripted builds.
setlocal EnableExtensions
cd /d "%~dp0"

if "%VICEHOOK_SDK%"=="" set "VICEHOOK_SDK=%~dp0..\sdk\vicehook"
if exist "%~dp0sdk\vicehook\inc\main.h" set "VICEHOOK_SDK=%~dp0sdk\vicehook"
if not exist "%VICEHOOK_SDK%\inc\main.h" (
  echo Can't find the ViceHook SDK ^(inc\main.h^).
  goto fail
)

where cl >nul 2>&1
if not errorlevel 1 goto have_cl
set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto no_vswhere
setlocal EnableDelayedExpansion
for /f "usebackq delims=" %%I in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do if exist "%%I\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
endlocal & set "VCVARS=%VCVARS%"
:no_vswhere
if not defined VCVARS for %%E in (Community Professional Enterprise BuildTools) do (
  if exist "%ProgramFiles%\Microsoft Visual Studio\2022\%%E\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\%%E\VC\Auxiliary\Build\vcvars64.bat"
  if exist "E:\Program Files\Visual Studio\%%E\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=E:\Program Files\Visual Studio\%%E\VC\Auxiliary\Build\vcvars64.bat"
)
if not defined VCVARS (
  echo Visual Studio's C++ compiler was not found.
  goto fail
)
echo Loading the Visual Studio x64 compiler...
call "%VCVARS%" >nul
where cl >nul 2>&1
if errorlevel 1 (
  echo The Visual Studio tools loaded, but cl.exe is not available.
  goto fail
)
:have_cl

if not exist build mkdir build

set "VHLIBDIR="
if exist "%VICEHOOK_SDK%\ViceHook.lib" set "VHLIBDIR=%VICEHOOK_SDK%"
if exist "%~dp0..\build\ViceHook.lib" set "VHLIBDIR=%~dp0..\build"
if not defined VHLIBDIR (
  if not exist "%VICEHOOK_SDK%\ViceHook.def" (
    echo The ViceHook SDK has neither ViceHook.lib nor ViceHook.def.
    goto fail
  )
  lib /nologo /machine:x64 /def:"%VICEHOOK_SDK%\ViceHook.def" /out:build\ViceHook.lib >nul
  set "VHLIBDIR=%~dp0build"
)

echo Building ProjectUnknown.asi ...
cl /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /W3 /Brepro /D_CRT_SECURE_NO_WARNINGS /I"%VICEHOOK_SDK%\inc" /Isrc /Fobuild\ src\*.cpp /link /Brepro /LIBPATH:"%VHLIBDIR%" ViceHook.lib gdiplus.lib user32.lib shell32.lib hid.lib setupapi.lib winhttp.lib /OUT:build\ProjectUnknown.asi > build\cl.log 2>&1
set "CL_ERR=%errorlevel%"
type build\cl.log
if not "%CL_ERR%"=="0" goto fail

echo.
echo Built build\ProjectUnknown.asi
goto done

:fail
echo.
echo Build failed.
if not defined NOPAUSE pause
exit /b 1

:done
if not defined NOPAUSE pause
