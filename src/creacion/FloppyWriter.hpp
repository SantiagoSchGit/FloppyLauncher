#pragma once

#include <string>

#include "../memorias/ExternalStorage.hpp"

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
