#pragma once

#include "IGameConfigBuilder.hpp"

class EpicConfigBuilder final : public IGameConfigBuilder
{
public:
    std::string generar(
        const JuegoLocal& juego
    ) const override;
};
