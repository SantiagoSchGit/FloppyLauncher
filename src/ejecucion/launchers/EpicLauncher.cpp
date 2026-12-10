#include <iostream>
#include <string>

#include "EpicLauncher.hpp"
#include "../ShellLauncher.hpp"

namespace
{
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

    const std::wstring protocolo =
        L"com.epicgames.launcher://apps/" +
        codificarEpicAppId(juego.epicAppId) +
        L"?action=launch&silent=true";

    std::cout
        << "Ejecutando mediante Epic Games.\n";

    return abrirConShell(protocolo, "Epic Games");
}
