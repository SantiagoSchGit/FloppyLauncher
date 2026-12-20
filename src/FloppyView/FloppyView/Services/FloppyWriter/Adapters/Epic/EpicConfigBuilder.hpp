#pragma once

#include "Interfaces/IGameConfigBuilder.hpp"

class EpicConfigBuilder final : public IGameConfigBuilder
{
public:
    std::string generarUsb(const JuegoLocal& juego) const;
    std::string generar(
        const JuegoLocal& juego
    ) const override;
};
