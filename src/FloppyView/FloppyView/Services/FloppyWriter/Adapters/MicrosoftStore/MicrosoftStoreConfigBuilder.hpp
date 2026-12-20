#pragma once

#include "Interfaces/IGameConfigBuilder.hpp"

class MicrosoftStoreConfigBuilder final
    : public IGameConfigBuilder
{
public:
    std::string generar(
        const JuegoLocal& juego
    ) const override;
};
