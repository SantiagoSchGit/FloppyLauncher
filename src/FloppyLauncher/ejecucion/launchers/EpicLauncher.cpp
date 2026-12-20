#include "../../../FloppyView/FloppyView/Common/EpicLibrary.hpp"
#include "../../infraestructura/logger/Logger.hpp"
#include <iostream>
#include <string>

#include "EpicLauncher.hpp"
#include "../ShellLauncher.hpp"

namespace
{
    ResultadoEjecucion fallo(const wchar_t* mensaje)
    {
        Logger::error(winrt::to_string(mensaje));
        MessageBoxW(nullptr, mensaje, L"FloppyLauncher - Epic", MB_OK | MB_ICONWARNING);
        return ResultadoEjecucion::ErrorAlEjecutar;
    }

    std::optional<ResultadoEjecucion> lanzarUsb(const Juego& juego)
    {
        namespace fs = std::filesystem;
        const bool solicitado = juego.epicClient == "legendary";
        const auto id = fs::u8path(juego.epicAppId).wstring();
        if (juego.unidad.empty() || !Legendary::validId(id))
        {
            if (solicitado) return ResultadoEjecucion::ConfiguracionInvalida;
            return std::nullopt;
        }
        const auto base = fs::path(juego.unidad) / L"EpicGames";
        const auto dir = base / id;
        // Compatibilidad con los USB creados antes del campo epic_client.
        if (!solicitado && !fs::is_directory(base)) return std::nullopt;
        if (EpicLibrary::registered(juego.epicAppId, dir))
        {
            Logger::info("Epic reconoce el juego en esta unidad.");
            return std::nullopt;
        }
        const auto exe = Legendary::configured();
        const bool carpeta = fs::is_directory(dir);
        if (!solicitado && !carpeta && exe.empty()) return std::nullopt;
        if (exe.empty()) return fallo(L"Configurá Legendary en FloppyView para abrir este juego.");
        const auto registros = Legendary::list(exe, true);
        if (registros)
        {
            for (const auto& game : *registros)
            {
                if (game.id != juego.epicAppId || game.dlc) continue;
                if (_wcsicmp(game.path.lexically_normal().c_str(), dir.lexically_normal().c_str()))
                {
                    if (!solicitado && !carpeta) return std::nullopt;
                    return fallo(L"Legendary tiene otra ruta registrada. Comprobá la letra del USB.");
                }
                if (!carpeta || game.executable.empty() || game.executable.is_absolute() ||
                    !fs::is_regular_file(dir / game.executable))
                    return fallo(L"Falta el ejecutable del juego en el USB. Revisá la unidad y repará la instalación con Legendary.");
                Logger::info("Iniciando mediante Legendary desde el USB.");
                if (!Legendary::run(exe, L"launch " + id))
                    return fallo(L"Legendary no pudo abrir el juego. Revisá la sesión y la instalación.");
                return ResultadoEjecucion::Exito;
            }
        }
        if (!solicitado && !carpeta) return std::nullopt;
        return fallo(L"Legendary no reconoce la instalación del USB. Comprobá la sesión o importá el juego en esta PC.");
    }

    std::wstring codificarEpicAppId(const std::string& appId)
    {
        std::wstring resultado;

        for (const char caracter : appId)
        {
            if (caracter == ':')
            {
                resultado += L"%3A";
            }
            else
            {
                resultado += static_cast<wchar_t>(caracter);
            }
        }

        return resultado;
    }
}

ResultadoEjecucion EpicLauncher::ejecutar(const Juego& juego)
{
    if (juego.epicAppId.empty())
    {
        return ResultadoEjecucion::ConfiguracionInvalida;
    }

    try
    {
        if (auto resultado = lanzarUsb(juego)) return *resultado;
    }
    catch (...) { return fallo(L"No se pudo comprobar la instalación de Epic en el USB."); }

    const std::wstring protocolo =
        L"com.epicgames.launcher://apps/" +
        codificarEpicAppId(juego.epicAppId) +
        L"?action=launch&silent=true";

    std::cout
        << "Ejecutando mediante Epic Games.\n";

    return abrirConShell(protocolo, "Epic Games");
}
