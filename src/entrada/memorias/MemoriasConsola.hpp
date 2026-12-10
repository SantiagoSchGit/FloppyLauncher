#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "../../memorias/ExternalStorage.hpp"

class MemoriasConsola
{
public:
    void mostrarMemorias(
        const std::vector<ExternalStorage>& memorias
    ) const;

    std::optional<std::size_t> obtenerEntrada(
        std::size_t cantidadMemorias
    ) const;
};
