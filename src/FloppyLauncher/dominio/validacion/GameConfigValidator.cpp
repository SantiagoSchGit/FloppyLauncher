#include "GameConfigValidator.hpp"

ResultadoValidacion GameConfigValidator::validar(
    const Juego& juego
) const
{
    if (juego.nombre.empty() || juego.launcher.empty())
    {
        return ResultadoValidacion::CampoFaltante;
    }

    if (juego.launcher == "steam" && juego.steamAppId == 0)
    {
        return ResultadoValidacion::CampoFaltante;
    }

    if (juego.launcher == "epic" && juego.epicAppId.empty())
    {
        return ResultadoValidacion::CampoFaltante;
    }

    if ((juego.launcher == "microsoft_store" ||
         juego.launcher == "microsoft") &&
        (juego.microsoftPackageFamilyName.empty() ||
         juego.microsoftApplicationId.empty()))
    {
        return ResultadoValidacion::CampoFaltante;
    }

    return ResultadoValidacion::Valido;
}
