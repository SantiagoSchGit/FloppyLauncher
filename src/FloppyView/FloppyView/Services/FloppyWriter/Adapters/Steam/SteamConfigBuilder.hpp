#pragma once

#include "Interfaces/IGameConfigBuilder.hpp"

class SteamConfigBuilder final : public IGameConfigBuilder
{
public:
    std::string generar(
        const JuegoLocal& juego
    ) const override;
};
