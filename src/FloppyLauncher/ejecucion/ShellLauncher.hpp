#pragma once

#include <string>

#include "ResultadoEjecucion.hpp"

ResultadoEjecucion abrirConShell(
    const std::wstring& destino,
    const std::string& plataforma
);
