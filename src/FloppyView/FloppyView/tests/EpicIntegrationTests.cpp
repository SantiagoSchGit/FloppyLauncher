// Ejecutar con tests/RunEpicTests.cmd desde una consola de desarrollador de Visual Studio.
#include "Adapters/Epic/EpicConfigBuilder.hpp"
#include "dominio/disquetes/disquete.hpp"
#include "ejecucion/launchers/EpicLauncher.hpp"
#include "EpicGameProvider.hpp"
#include "../Common/EpicLibrary.hpp"
#include "Adapters/Epic/Installer/EpicInstaller.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cassert>
#include <windows.h>
#define _SILENCE_EXPERIMENTAL_COROUTINE_DEPRECATION_WARNINGS
#include <winrt/base.h>

namespace fs = std::filesystem;

int wmain(int argc, wchar_t** argv)
{
    const auto root = fs::current_path();
    const auto target = root / "EpicGames" / "Demo";
    // La copia llamada legendary.exe simula el protocolo de consola.
    if (argc > 1)
    {
        const std::wstring command = argv[1];
        if (command == L"-y" && argc == 5 && std::wstring(argv[2]) == L"egl-sync" &&
            std::wstring(argv[3]) == L"--export-only" && std::wstring(argv[4]) == L"--one-shot")
        {
            const auto dir = root / "Epic/EpicGamesLauncher/Data/Manifests";
            std::ofstream(dir / "demo.item") << R"({"AppName":"Demo","LaunchExecutable":"files.test","InstallLocation":")"
                << target.generic_string() << R"("})";
            return 0;
        }
        if (command == L"launch" && argc == 3 && std::wstring(argv[2]) == L"Demo")
        {
            std::ofstream(root / "launch.test", std::ios::app) << "1";
            return 0;
        }
        if (command == L"info" && argc == 4 && std::wstring(argv[3]) == L"--json")
        {
            if (std::wstring(argv[2]) == L"Demo")
                std::cout << R"({"manifest":{"disk_size":1200000001,"download_size":500000000}})";
            else std::cout << R"({"manifest":{"download_size":500000000}})";
            return 0;
        }
        if (command == L"list-games")
        {
            std::cout << R"([{"app_name":"Demo","app_title":"Demo game","dlcs":[{"app_name":"extra"}]},{"app_name":"Second","app_title":"Second game"}])";
            return 0;
        }
        if (command == L"list-installed")
        {
            if (!fs::exists(target / "files.test") && !fs::exists(root / "stale.test")) std::cout << "[]";
            else
            {
                auto path = fs::exists(root / "other.test") ? root : target;
                std::cout << R"([{"app_name":"Demo","title":"Installed","executable":"files.test","install_size":1234567,"install_path":")"
                          << path.generic_string() << R"("}])";
            }
            return 0;
        }
        if (command == L"install" && (fs::exists(root / "stale.test")
            ? argc == 9 && std::wstring(argv[8]) == L"--force" : argc == 8) && std::wstring(argv[2]) == L"Demo" &&
            std::wstring(argv[3]) == L"--base-path" && fs::path(argv[4]) == target.parent_path() &&
            std::wstring(argv[5]) == L"--game-folder" && std::wstring(argv[6]) == L"Demo" &&
            std::wstring(argv[7]) == L"--skip-dlcs")
        {
            std::ofstream(target / "files.test") << "ok";
            return 0;
        }
        return 2;
    }

    winrt::init_apartment();
    const auto cli = root / "legendary_windows_x64.exe";
    fs::copy_file(fs::absolute(argv[0]), cli);
    SetEnvironmentVariableW(L"LOCALAPPDATA", root.c_str());
    SetEnvironmentVariableW(L"PROGRAMDATA", root.c_str());
    fs::create_directory(root / "FloppyView");
    const auto config = root / "FloppyView/config.ini";
    EpicGameProvider provider;
    EpicInstaller installer;
    assert(!provider.estaDisponible());
    assert(WritePrivateProfileStringW(L"EPIC", L"LegendaryPath", cli.c_str(), config.c_str()));
    assert(provider.estaDisponible());
    fs::copy_file(cli, root / "legendary.exe");
    assert(WritePrivateProfileStringW(L"EPIC", L"LegendaryPath", (root / "legendary.exe").c_str(), config.c_str()));
    assert(provider.estaDisponible());
    assert(WritePrivateProfileStringW(L"EPIC", L"LegendaryPath", cli.c_str(), config.c_str()));
    assert(provider.espacioTiendaMb(L"Demo") == 1201);
    assert(provider.espacioTiendaMb(L"Second") == 0);
    assert(provider.espacioTiendaMb(L"Demo --help") == 0);
    auto games = provider.obtenerJuegos();
    assert(games.size() == 2 && !games[0].instalado && games[0].id == "Demo");
    ExternalStorage usb;
    usb.ruta = root.wstring();
    assert(installer.disponible(games[0]));
    assert(installer.solicitar(games[0], usb).destino == target.wstring());
    assert(installer.instalar(games[0], usb) == ResultadoCreacion::Exito);
    games = provider.obtenerJuegos();
    assert(games.size() == 2 && games[0].instalado && games[0].sizeMb == 2);
    std::ofstream(root / "game.floppy") << "FLOPPY_LAUNCHER_IDENTIFIER\nversion=1\n";
    fs::rename(target / "files.test", root / "stale.test");
    assert(installer.instalar(games[0], usb) == ResultadoCreacion::Exito);
    EpicConfigBuilder builder;
    for (bool nuevo : {false, true})
    {
        std::ofstream(root / "game.json") << (nuevo ? builder.generarUsb(games[0]) : builder.generar(games[0]));
        const auto disk = DisqueteReader{}.leer(root.wstring());
        assert(disk && (disk->juego.epicClient == "legendary") == nuevo);
        assert(EpicLauncher{}.ejecutar(disk->juego) == ResultadoEjecucion::Exito);
    }
    assert(fs::file_size(root / "launch.test") == 2);
    assert(!EpicLibrary::exportOnce(cli, "Demo", target));
    fs::create_directories(EpicLibrary::manifests());
    assert(EpicLibrary::exportOnce(cli, "Demo", target));
    assert(EpicLibrary::registered("Demo", target));
    assert(!EpicLibrary::registered("Demo", root));
    assert(!EpicLibrary::registered("Other", target));
    std::ofstream(root / "other.test") << "registered elsewhere";
    assert(installer.instalar(games[0], usb) == ResultadoCreacion::OtraInstalacion);
    games[0].id = "../bad";
    assert(!installer.disponible(games[0]));
    std::cout << "Epic integration tests passed\n";
}
