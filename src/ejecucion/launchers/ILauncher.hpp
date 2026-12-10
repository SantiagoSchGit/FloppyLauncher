#pragma once

#include "../../dominio/juego/juego.hpp"
#include "../ResultadoEjecucion.hpp"

class ILauncher
{
public:
    virtual ~ILauncher() = default;

    virtual ResultadoEjecucion ejecutar(const Juego& juego) = 0;
};
