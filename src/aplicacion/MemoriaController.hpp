#pragma once

#include <optional>

#include "../entrada/memorias/MemoriasConsola.hpp"
#include "../memorias/ExternalStorageCatalog.hpp"

class MemoriaController
{
public:
    std::optional<ExternalStorage> seleccionar();

private:
    ExternalStorageCatalog catalogo_;
    MemoriasConsola ventana_;
};
