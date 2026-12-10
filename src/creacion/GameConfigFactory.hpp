#pragma once

#include <memory>

#include "IGameConfigBuilder.hpp"

class GameConfigFactory
{
public:
    std::unique_ptr<IGameConfigBuilder> crear(
        const JuegoLocal& juego
    ) const;
};
