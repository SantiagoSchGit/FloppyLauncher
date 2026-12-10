#include "CatalogController.hpp"

std::optional<JuegoLocal> CatalogController::seleccionar()
{
    const auto juegos = catalogo_.obtenerJuegos();

    ventana_.mostrarCatalogo(juegos);

    const auto entrada = ventana_.obtenerEntrada(juegos.size());

    if (!entrada.has_value())
    {
        return std::nullopt;
    }

    // La entrada es 1-based para el usuario; el vector es 0-based.
    return juegos[*entrada - 1];
}
