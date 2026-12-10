#pragma once

#include "../juego/juego.hpp"
#include "ResultadoValidacion.hpp"

class GameConfigValidator
{
public:
    ResultadoValidacion validar(
        const Juego& juego
    ) const;
};
