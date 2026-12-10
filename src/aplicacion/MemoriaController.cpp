#include "MemoriaController.hpp"

std::optional<ExternalStorage> MemoriaController::seleccionar()
{
    const auto memorias = catalogo_.obtenerMemorias();

    ventana_.mostrarMemorias(memorias);

    const auto entrada = ventana_.obtenerEntrada(memorias.size());

    if (!entrada.has_value())
    {
        return std::nullopt;
    }

    // La entrada es 1-based para el usuario; el vector es 0-based.
    return memorias[*entrada - 1];
}
