#pragma once

#include <memory>
#include <vector>

#include "IGameCatalogProvider.hpp"

class GameCatalog
{
public:
    GameCatalog();

    std::vector<JuegoLocal> obtenerJuegos() const;

private:
    std::vector<std::unique_ptr<IGameCatalogProvider>> proveedores_;
};
