#pragma once

#include <optional>

#include "../catalogo/GameCatalog.hpp"
#include "../entrada/catalogo/CatalogoConsola.hpp"

class CatalogController
{
public:
    std::optional<JuegoLocal> seleccionar();

private:
    GameCatalog catalogo_;
    CatalogoConsola ventana_;
};
