#pragma once

#include "CatalogController.hpp"
#include "MemoriaController.hpp"
#include "../catalogo/JuegoLocal.hpp"
#include "../creacion/FloppyWriter.hpp"
#include "../creacion/GameConfigFactory.hpp"
#include "../entrada/crear/CrearConsola.hpp"

class CrearController
{
public:
    void ejecutar();

private:
    void crear(
        const JuegoLocal& juego,
        const ExternalStorage& memoria
    );

    CatalogController catalogoJuegos_;
    MemoriaController catalogoMemorias_;
    GameConfigFactory configFactory_;
    FloppyWriter floppyWriter_;
    CrearConsola ventana_;
};
