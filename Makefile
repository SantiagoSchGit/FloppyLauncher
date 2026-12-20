BUILD = build
LAUNCHER_BUILD = $(BUILD)\launcher
LAUNCHER_TARGET = $(BUILD)\FloppyLauncher.exe

CXX = cl
CXXFLAGS = /nologo /std:c++17 /utf-8 /W4 /EHsc
LDFLAGS = /link advapi32.lib ole32.lib oleaut32.lib runtimeobject.lib user32.lib

LAUNCHER_SOURCES = src\FloppyLauncher\ejecucion\main.cpp src\FloppyLauncher\aplicacion\ApplicationController.cpp src\FloppyLauncher\entrada\ventana\ventana.cpp src\FloppyLauncher\entrada\dispositivos\dispositivo.cpp src\FloppyLauncher\entrada\dispositivos\RemovableDeviceScanner.cpp src\FloppyLauncher\dominio\disquetes\disquete.cpp src\FloppyLauncher\dominio\validacion\ResultadoValidacion.cpp src\FloppyLauncher\dominio\validacion\FloppyValidator.cpp src\FloppyLauncher\dominio\validacion\GameConfigValidator.cpp src\FloppyLauncher\ejecucion\ejecutar.cpp src\FloppyLauncher\ejecucion\ShellLauncher.cpp src\FloppyLauncher\ejecucion\launchers\SteamLauncher.cpp src\FloppyLauncher\ejecucion\launchers\EpicLauncher.cpp src\FloppyLauncher\ejecucion\launchers\MicrosoftStoreLauncher.cpp src\FloppyLauncher\ejecucion\launchers\LauncherFactory.cpp src\FloppyLauncher\infraestructura\logger\Logger.cpp

.PHONY: all run clean rebuild release

all: $(LAUNCHER_TARGET)

$(LAUNCHER_TARGET): $(LAUNCHER_SOURCES)
	@if not exist "$(BUILD)" mkdir "$(BUILD)"
	@if not exist "$(LAUNCHER_BUILD)" mkdir "$(LAUNCHER_BUILD)"
	$(CXX) $(CXXFLAGS) /Fe:$(LAUNCHER_TARGET) /Fo$(LAUNCHER_BUILD)\ $(LAUNCHER_SOURCES) $(LDFLAGS)

run: $(LAUNCHER_TARGET)
	$(LAUNCHER_TARGET)

clean:
	@if exist "$(BUILD)\launcher" rmdir /s /q "$(BUILD)\launcher"
	@if exist "$(BUILD)\agent" rmdir /s /q "$(BUILD)\agent"
	@if exist "$(BUILD)\creator" rmdir /s /q "$(BUILD)\creator"
	@if exist "$(LAUNCHER_TARGET)" del /q "$(LAUNCHER_TARGET)"
	@if exist "$(BUILD)\FloppyLauncherCreator.exe" del /q "$(BUILD)\FloppyLauncherCreator.exe"
	@if exist "*.obj" del /q "*.obj"
	@if exist "$(BUILD)\floppy_launcher.log" del /q "$(BUILD)\floppy_launcher.log"

rebuild: clean all

release: $(LAUNCHER_TARGET)
	@if exist "$(LAUNCHER_BUILD)\*.obj" del /q "$(LAUNCHER_BUILD)\*.obj"
