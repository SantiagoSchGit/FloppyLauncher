#include "ApplicationController.hpp"

#include "../infraestructura/logger/Logger.hpp"

ApplicationController::ApplicationController()
    : gameExecutor_(launcherFactory_)
{
}

void ApplicationController::procesarUnidad(
    const std::wstring& rutaUnidad
)
{
    const auto juego = disqueteReader_.leer(rutaUnidad);

    if (!juego.has_value())
    {
        return;
    }

    const ResultadoValidacion resultadoFloppy =
        floppyValidator_.validar(*juego);

    if (resultadoFloppy != ResultadoValidacion::Valido)
    {
        Logger::error(
            std::string("Floppy rechazado: ") +
            descripcionValidacion(resultadoFloppy)
        );

        return;
    }

    const ResultadoValidacion resultadoJson =
        gameConfigValidator_.validar(juego->juego);

    if (resultadoJson != ResultadoValidacion::Valido)
    {
        Logger::error(
            std::string("Configuracion rechazada: ") +
            descripcionValidacion(resultadoJson)
        );

        return;
    }

    const ResultadoEjecucion resultado =
        gameExecutor_.ejecutar(juego->juego);

    if (resultado != ResultadoEjecucion::Exito)
    {
        Logger::error(
            "La ejecucion del juego termino con error."
        );
    }
}
