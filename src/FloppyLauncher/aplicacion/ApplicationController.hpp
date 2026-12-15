#pragma once

#include <string>

#include "../dominio/disquetes/disquete.hpp"
#include "../dominio/validacion/FloppyValidator.hpp"
#include "../dominio/validacion/GameConfigValidator.hpp"
#include "../ejecucion/ejecutar.hpp"
#include "../ejecucion/launchers/LauncherFactory.hpp"

class ApplicationController
{
public:
    ApplicationController();

    void procesarUnidad(const std::wstring& rutaUnidad);

private:
    DisqueteReader disqueteReader_;
    FloppyValidator floppyValidator_;
    GameConfigValidator gameConfigValidator_;
    LauncherFactory launcherFactory_;
    GameExecutor gameExecutor_;
};
