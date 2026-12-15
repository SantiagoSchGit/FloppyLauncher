#pragma once

#include "IGameCatalogProvider.hpp"

class SteamGameProvider final : public IGameCatalogProvider
{
public:
    std::string origen() const override;
    bool estaDisponible() const override;
    std::vector<JuegoLocal> obtenerJuegos() const override;

private:
    std::vector<JuegoLocal> obtenerJuegosDescargados() const;
    std::vector<JuegoLocal> obtenerJuegosOwned() const;
};
