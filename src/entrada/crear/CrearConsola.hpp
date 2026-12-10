#pragma once

#include "../../catalogo/JuegoLocal.hpp"
#include "../../creacion/FloppyWriter.hpp"
#include "../../memorias/ExternalStorage.hpp"

class CrearConsola
{
public:
    void mostrarCreacion(
        const JuegoLocal& juego,
        const ExternalStorage& memoria
    ) const;

    void mostrarError(const std::string& mensaje) const;

    void mostrarResultado(
        ResultadoCreacion resultado,
        const ExternalStorage& memoria
    ) const;
};
