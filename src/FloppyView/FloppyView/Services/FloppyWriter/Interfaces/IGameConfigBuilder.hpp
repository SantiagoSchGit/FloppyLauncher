#pragma once

#include <string>

#include "JuegoLocal.hpp"

class IGameConfigBuilder
{
public:
    virtual ~IGameConfigBuilder() = default;

    virtual std::string generar(
        const JuegoLocal& juego
    ) const = 0;
};
