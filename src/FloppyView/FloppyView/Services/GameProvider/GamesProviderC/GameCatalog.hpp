#pragma once

#include "IGameCatalogProvider.hpp"
#include <memory>

class GameCatalog
{
public:
    static std::vector<std::unique_ptr<IGameCatalogProvider>> crearProveedores();
};
