#pragma once

#include <string>

#include "ExternalStorage.hpp"

enum class ResultadoCreacion
{
    Exito,
    MemoriaNoDisponible,
    ErrorReemplazo,
    ErrorEscritura,
    NoDisponible,
    DatosInvalidos,
    EspacioInsuficiente,
    ErrorInstalacion,
    InstalacionIncompleta,
    SolicitarDatos = 9,
    ConflictoBiblioteca = 10,
    OtraInstalacion = 11
};

class FloppyWriter
{
public:
    ResultadoCreacion escribir(
        const ExternalStorage& memoria,
        const std::string& json
    ) const;
};
