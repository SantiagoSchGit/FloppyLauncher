BUILD = build
AGENT_BUILD = $(BUILD)\agent
CREATOR_BUILD = $(BUILD)\creator

AGENT_TARGET = $(BUILD)\FloppyLauncher.exe
CREATOR_TARGET = $(BUILD)\FloppyLauncherCreator.exe

CXX = cl
CXXFLAGS = /nologo /std:c++17 /W4 /EHsc
LDFLAGS = /link advapi32.lib ole32.lib oleaut32.lib runtimeobject.lib

COMMON_SOURCES = src\aplicacion\ApplicationController.cpp src\aplicacion\CatalogController.cpp src\aplicacion\CrearController.cpp src\aplicacion\MemoriaController.cpp src\catalogo\GameCatalog.cpp src\catalogo\SteamGameProvider.cpp src\catalogo\MicrosoftStoreGameProvider.cpp src\memorias\ExternalStorageCatalog.cpp src\creacion\SteamConfigBuilder.cpp src\creacion\EpicConfigBuilder.cpp src\creacion\MicrosoftStoreConfigBuilder.cpp src\creacion\GameConfigFactory.cpp src\creacion\FloppyWriter.cpp src\dominio\disquetes\disquete.cpp src\dominio\validacion\ResultadoValidacion.cpp src\dominio\validacion\FloppyValidator.cpp src\dominio\validacion\GameConfigValidator.cpp src\ejecucion\ejecutar.cpp src\ejecucion\ShellLauncher.cpp src\ejecucion\launchers\SteamLauncher.cpp src\ejecucion\launchers\EpicLauncher.cpp src\ejecucion\launchers\MicrosoftStoreLauncher.cpp src\ejecucion\launchers\LauncherFactory.cpp src\entrada\ventana\ventana.cpp src\entrada\catalogo\CatalogoConsola.cpp src\entrada\crear\CrearConsola.cpp src\entrada\memorias\MemoriasConsola.cpp src\entrada\dispositivos\dispositivo.cpp src\infraestructura\logger\Logger.cpp

AGENT_SOURCES = src\ejecucion\main.cpp $(COMMON_SOURCES)
CREATOR_SOURCES = src\crear\main.cpp $(COMMON_SOURCES)

.PHONY: all run run-crear clean rebuild release

all: $(AGENT_TARGET) $(CREATOR_TARGET)

$(AGENT_TARGET): $(AGENT_SOURCES)
	@if not exist "$(BUILD)" mkdir "$(BUILD)"
	@if not exist "$(AGENT_BUILD)" mkdir "$(AGENT_BUILD)"
	$(CXX) $(CXXFLAGS) /Fe:$(AGENT_TARGET) /Fo$(AGENT_BUILD)\ $(AGENT_SOURCES) $(LDFLAGS)

$(CREATOR_TARGET): $(CREATOR_SOURCES)
	@if not exist "$(BUILD)" mkdir "$(BUILD)"
	@if not exist "$(CREATOR_BUILD)" mkdir "$(CREATOR_BUILD)"
	$(CXX) $(CXXFLAGS) /Fe:$(CREATOR_TARGET) /Fo$(CREATOR_BUILD)\ $(CREATOR_SOURCES) $(LDFLAGS)

run: $(AGENT_TARGET)
	$(AGENT_TARGET)

run-crear: $(CREATOR_TARGET)
	$(CREATOR_TARGET)

clean:
	@if exist "$(BUILD)" rmdir /s /q "$(BUILD)"
	@if exist "FloppyLauncher.exe" del /q "FloppyLauncher.exe"
	@if exist "FloppyLauncherCreator.exe" del /q "FloppyLauncherCreator.exe"
	@if exist "*.obj" del /q "*.obj"
	@if exist "floppy_launcher.log" del /q "floppy_launcher.log"

rebuild: clean all

release: rebuild
	@if exist "$(AGENT_BUILD)\*.obj" del /q "$(AGENT_BUILD)\*.obj"
	@if exist "$(CREATOR_BUILD)\*.obj" del /q "$(CREATOR_BUILD)\*.obj"
