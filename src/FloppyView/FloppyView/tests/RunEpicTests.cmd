@echo off
cd /d "%~dp0.."
set "dir=obj\Epic test %RANDOM%"
mkdir "%dir%" || exit /b 1
pushd "%dir%"
set "writer=..\..\Services\FloppyWriter"
set "games=..\..\Services\GameProvider\GamesProviderC"
set "boot=..\..\..\..\FloppyLauncher"
cl /utf-8 /I%boot% /nologo /std:c++17 /EHsc /I%writer% /I%games% /I..\..\Services\DeviceProvider\DeviceProviderC ..\..\tests\EpicIntegrationTests.cpp %games%\EpicGameProvider.cpp %writer%\Adapters\Epic\Installer\EpicInstaller.cpp %writer%\Adapters\Epic\EpicConfigBuilder.cpp %boot%\dominio\disquetes\disquete.cpp %boot%\ejecucion\launchers\EpicLauncher.cpp %boot%\ejecucion\ShellLauncher.cpp %boot%\infraestructura\logger\Logger.cpp /Fe:EpicTests.exe /link ole32.lib oleaut32.lib runtimeobject.lib
if errorlevel 1 exit /b 1
EpicTests.exe
if errorlevel 1 exit /b 1
popd

