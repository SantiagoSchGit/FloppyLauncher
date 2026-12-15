#pragma once

#include <string>

#include "ExternalStorage.hpp"

enum class ResultadoCreacion
{
    Exito,
    MemoriaNoDisponible,
    ErrorReemplazo,
    ErrorEscritura
};

class FloppyWriter
{
public:
    ResultadoCreacion escribir(
        const ExternalStorage& memoria,
        const std::string& json
    ) const;
};
