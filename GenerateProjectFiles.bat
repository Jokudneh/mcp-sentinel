@echo off
setlocal enabledelayedexpansion
set ROOT=%~dp0
set UBT=%ROOT%Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll
if not exist "%UBT%" (
  echo UnrealBuildTool not built, running bootstrap
  dotnet build "%ROOT%Engine\Source\Programs\UnrealBuildTool\UnrealBuildTool.csproj" -c Development -o "%ROOT%Engine\Binaries\DotNET\UnrealBuildTool"
  if errorlevel 1 exit /b 2
)
dotnet "%UBT%" -projectfiles -project="%ROOT%Engine.uproject" -game -engine -progress -vscode
if errorlevel 1 (
  echo GenerateProjectFiles failed with code %errorlevel%
  exit /b %errorlevel%
)
cmake -S "%ROOT%." -B "%ROOT%out\win64" -G "Visual Studio 17 2022" -A x64 -DATH_RELEASE_CHANNEL=beta
exit /b %errorlevel%
