#pragma once

#include "ILauncher.hpp"

class MicrosoftStoreLauncher final : public ILauncher
{
public:
    ResultadoEjecucion ejecutar(const Juego& juego) override;
};
