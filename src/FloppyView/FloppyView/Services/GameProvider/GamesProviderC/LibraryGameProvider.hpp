#pragma once

#include "IGameCatalogProvider.hpp"

// Los proveedores con biblioteca remota deben distinguirla del inventario local.
class LibraryGameProvider : public IGameCatalogProvider
{
public:
    ResultadoConsulta consultarBiblioteca() const override = 0;
};
