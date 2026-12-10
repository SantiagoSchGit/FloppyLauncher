#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "../../catalogo/JuegoLocal.hpp"

class CatalogoConsola
{
public:
    void mostrarCatalogo(
        const std::vector<JuegoLocal>& juegos
    ) const;

    std::optional<std::size_t> obtenerEntrada(
        std::size_t cantidadJuegos
    ) const;
};
