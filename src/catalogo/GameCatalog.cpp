#include "GameCatalog.hpp"

#include "MicrosoftStoreGameProvider.hpp"
#include "SteamGameProvider.hpp"

GameCatalog::GameCatalog()
{
    proveedores_.push_back(
        std::make_unique<SteamGameProvider>()
    );

    proveedores_.push_back(
        std::make_unique<MicrosoftStoreGameProvider>()
    );
}

std::vector<JuegoLocal> GameCatalog::obtenerJuegos() const
{
    std::vector<JuegoLocal> juegos;

    for (const auto& proveedor : proveedores_)
    {
        if (!proveedor->estaDisponible())
        {
            continue;
        }

        const auto encontrados = proveedor->obtenerJuegos();

        juegos.insert(
            juegos.end(),
            encontrados.begin(),
            encontrados.end()
        );
    }

    return juegos;
}
