#pragma once

#include <string>

#include "../catalogo/JuegoLocal.hpp"

class IGameConfigBuilder
{
public:
    virtual ~IGameConfigBuilder() = default;

    virtual std::string generar(
        const JuegoLocal& juego
    ) const = 0;
};
