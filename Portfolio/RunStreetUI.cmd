@echo off
setlocal
if not defined UE58_ROOT set "UE58_ROOT=D:\UE_5.8"
set "EDITOR=%UE58_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%EDITOR%" (
    echo Set UE58_ROOT to your UE 5.8 installation.
    pause
    exit /b 1
)
if not exist "%~dp0Binaries\Win64\UnrealEditor-Portfolio.dll" (
    call "%UE58_ROOT%\Engine\Build\BatchFiles\Build.bat" PortfolioEditor Win64 Development -Project="%~dp0Portfolio.uproject" -WaitMutex
    if errorlevel 1 (
        pause
        exit /b 1
    )
)
start "" "%EDITOR%" "%~dp0Portfolio.uproject" -game -windowed -ResX=1440 -ResY=810 -NoSplash -NoScreenMessages -DisablePlugins=ModelContextProtocol,MCPClientToolset,ToolsetRegistry -ExecCmds="t.MaxFPS 90" %*
