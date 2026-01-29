@echo off

setlocal EnableDelayedExpansion

:: Check if the correct number of arguments are provided
if "%~1"=="" (
    echo "Usage: %~nx0 [z702bx|z702dx] [on|off]"
    exit /b 1
)
if "%~2"=="" (
    echo "Usage: %~nx0 [z702bx|z702dx] [on|off]"
    exit /b 1
)

:: Define valid SDR strategies and git pull options
set valid_sdr_strategies=Z702BX Z702DX
set valid_git_pull_options=ON OFF

:: Convert the arguments to uppercase
set arg1=%~1
set arg2=%~2

call :ToUpperCase arg1
call :ToUpperCase arg2

:: Check if the first argument is a valid SDR strategy
echo !valid_sdr_strategies! | findstr /R /C:"\<!arg1!\>" >nul 2>&1
if ERRORLEVEL 1 (
    echo Invalid SDR strategy: !arg1!. Expected 'Z702BX' or 'Z702DX'
    exit /b 1
)

:: Check if the second argument is a valid git pull option
echo !valid_git_pull_options! | findstr /R /C:"\<!arg2!\>" >nul 2>&1
if ERRORLEVEL 1 (
    echo Invalid git pull option: !arg2!. Expected 'ON' or 'OFF'
    exit /b 1
)

set sdr_strategy=!arg1!
set git_pull_switch=!arg2!

echo Configuring ...
cmake -G "Ninja" --toolchain toolchain/win_x86_64-linux_aarch64.cmake -S . -DSDR_STRATEGY=!sdr_strategy! -DPULL_GIT_REPO=!git_pull_switch! -B build/linux_aarch64-win_cc -DCMAKE_BUILD_TYPE=Release

echo Building ...
cmake --build build/linux_aarch64-win_cc --clean-first

echo Installing ...
cmake --install build/linux_aarch64-win_cc --prefix install/linux_aarch64-win_cc

echo Done
pause

:ToUpperCase
:: Subroutine to convert a variable VALUE to all upper case.
:: The argument for this subroutine is the variable NAME.
set %~1=!%~1:a=A!
set %~1=!%~1:b=B!
set %~1=!%~1:c=C!
set %~1=!%~1:d=D!
set %~1=!%~1:e=E!
set %~1=!%~1:f=F!
set %~1=!%~1:g=G!
set %~1=!%~1:h=H!
set %~1=!%~1:i=I!
set %~1=!%~1:j=J!
set %~1=!%~1:k=K!
set %~1=!%~1:l=L!
set %~1=!%~1:m=M!
set %~1=!%~1:n=N!
set %~1=!%~1:o=O!
set %~1=!%~1:p=P!
set %~1=!%~1:q=Q!
set %~1=!%~1:r=R!
set %~1=!%~1:s=S!
set %~1=!%~1:t=T!
set %~1=!%~1:u=U!
set %~1=!%~1:v=V!
set %~1=!%~1:w=W!
set %~1=!%~1:x=X!
set %~1=!%~1:y=Y!
set %~1=!%~1:z=Z!
goto:EOF