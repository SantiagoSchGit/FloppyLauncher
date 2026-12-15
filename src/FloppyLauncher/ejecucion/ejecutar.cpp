#include "ejecutar.hpp"

GameExecutor::GameExecutor(LauncherFactory& factory)
    : factory_(factory)
{
}

ResultadoEjecucion GameExecutor::ejecutar(const Juego& juego)
{
    ResultadoEjecucion resultadoFactory =
        ResultadoEjecucion::ConfiguracionInvalida;

    const std::unique_ptr<ILauncher> launcher = factory_.crear(
        juego,
        resultadoFactory
    );

    if (!launcher)
    {
        return resultadoFactory;
    }

    return launcher->ejecutar(juego);
}
