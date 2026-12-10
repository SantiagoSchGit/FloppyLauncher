#include <iostream>
#include <memory>

#include "../../infraestructura/logger/Logger.hpp"
#include "EpicLauncher.hpp"
#include "LauncherFactory.hpp"
#include "MicrosoftStoreLauncher.hpp"
#include "SteamLauncher.hpp"

std::unique_ptr<ILauncher> LauncherFactory::crear(
    const Juego& juego,
    ResultadoEjecucion& resultado
) const
{
    if (juego.launcher == "steam")
    {
        resultado = ResultadoEjecucion::Exito;
        return std::make_unique<SteamLauncher>();
    }

    if (juego.launcher == "epic")
    {
        resultado = ResultadoEjecucion::Exito;
        return std::make_unique<EpicLauncher>();
    }

    if (juego.launcher == "microsoft_store" ||
        juego.launcher == "microsoft")
    {
        resultado = ResultadoEjecucion::Exito;
        return std::make_unique<MicrosoftStoreLauncher>();
    }

    Logger::error(
        "Launcher no soportado: " + juego.launcher
    );

    resultado = ResultadoEjecucion::LauncherNoSoportado;

    return nullptr;
}
