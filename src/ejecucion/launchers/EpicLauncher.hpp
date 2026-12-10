#pragma once

#include "ILauncher.hpp"

class EpicLauncher final : public ILauncher
{
public:
    ResultadoEjecucion ejecutar(const Juego& juego) override;
};
