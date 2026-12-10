#include <iostream>
#include <string>

#include "MicrosoftStoreLauncher.hpp"
#include "../ShellLauncher.hpp"

ResultadoEjecucion MicrosoftStoreLauncher::ejecutar(
    const Juego& juego
)
{
    if (juego.microsoftPackageFamilyName.empty() ||
        juego.microsoftApplicationId.empty())
    {
        return ResultadoEjecucion::ConfiguracionInvalida;
    }

    const std::wstring aumid =
        std::wstring(
            juego.microsoftPackageFamilyName.begin(),
            juego.microsoftPackageFamilyName.end()
        ) +
        L"!" +
        std::wstring(
            juego.microsoftApplicationId.begin(),
            juego.microsoftApplicationId.end()
        );

    const std::wstring destino =
        L"shell:AppsFolder\\" + aumid;

    std::cout
        << "Ejecutando mediante Microsoft Store.\n";

    return abrirConShell(destino, "Microsoft Store");
}
