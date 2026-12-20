#pragma once

#include "JuegoLocal.hpp"

#include <string>
#include <vector>

// Separa una biblioteca vacía de un proveedor que no respondió.
enum class EstadoConsulta
{
    Exito,
    NoDisponible,
    Fallo,
    Parcial
};

struct ResultadoConsulta
{
    EstadoConsulta estado = EstadoConsulta::Fallo;
    // Vacío cuando el proveedor no puede identificar la cuenta.
    std::string cuenta;
    std::vector<JuegoLocal> juegos;
};
