#pragma once

#include <memory>

#include "../../dominio/juego/juego.hpp"
#include "../ResultadoEjecucion.hpp"
#include "ILauncher.hpp"

class LauncherFactory
{
public:
    std::unique_ptr<ILauncher> crear(
        const Juego& juego,
        ResultadoEjecucion& resultado
    ) const;
};
