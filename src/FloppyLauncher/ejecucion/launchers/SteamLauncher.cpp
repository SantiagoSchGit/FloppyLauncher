#include <iostream>
#include "SteamLauncher.hpp"
#include "../ShellLauncher.hpp"

ResultadoEjecucion SteamLauncher::ejecutar(const Juego& juego)
{
    const std::wstring protocolo =
        L"steam://rungameid/" +
        std::to_wstring(juego.steamAppId);

    std::cout
        << "Ejecutando mediante Steam. AppID: "
        << juego.steamAppId
        << '\n';

    return abrirConShell(protocolo, "Steam");
}
