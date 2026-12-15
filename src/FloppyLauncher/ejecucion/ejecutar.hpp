#pragma once

#include "../dominio/juego/juego.hpp"
#include "ResultadoEjecucion.hpp"
#include "launchers/LauncherFactory.hpp"

class GameExecutor
{
public:
    explicit GameExecutor(LauncherFactory& factory);

    ResultadoEjecucion ejecutar(const Juego& juego);

private:
    LauncherFactory& factory_;
};
