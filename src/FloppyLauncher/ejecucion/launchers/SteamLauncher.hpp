#pragma once

#include "ILauncher.hpp"

class SteamLauncher final : public ILauncher
{
public:
    ResultadoEjecucion ejecutar(const Juego& juego) override;
};
