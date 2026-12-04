@echo off
cls

cd /d "%~dp0"

call :Target_kernel

if ERRORLEVEL 0 goto Exit_OK

echo There was an error executing script.
echo For any help, please send a report.
pause
goto :eof

:Target_kernel
   rem valid languages: en_US ru_RU de_DE et_EE es_ES
   set lang=en_US

   echo *** building kernel with language '%lang%' ...

   echo lang fix %lang% > lang.inc
   fasm -m 65536 kernel.asm kernel.mnt
   if not %errorlevel%==0 goto :Error_FasmFailed
goto :eof


:Error_FasmFailed
echo error: fasm execution failed
erase lang.inc >nul 2>&1
echo.
pause
exit 1

:Exit_OK
echo.
echo all operations have been done
pause
exit 0
