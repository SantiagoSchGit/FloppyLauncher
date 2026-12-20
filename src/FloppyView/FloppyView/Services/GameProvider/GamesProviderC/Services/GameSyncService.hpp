#pragma once

#include "../IGameCatalogProvider.hpp"
#include "../Repositories/IGameRepository.hpp"

#include <memory>
#include <vector>

class GameSyncService
{
public:
    GameSyncService(
        std::vector<std::unique_ptr<IGameCatalogProvider>> proveedores,
        std::unique_ptr<IGameRepository> repositorio);

    int sincronizar();

private:
    EstadoConsulta aplicar(IGameCatalogProvider& proveedor, bool instalados);

    std::vector<std::unique_ptr<IGameCatalogProvider>> proveedores_;
    std::unique_ptr<IGameRepository> repositorio_;
};
