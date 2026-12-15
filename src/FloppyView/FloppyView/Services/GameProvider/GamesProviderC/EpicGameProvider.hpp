#pragma once

#include "IGameCatalogProvider.hpp"

class EpicGameProvider final : public IGameCatalogProvider
{
public:
    std::string origen() const override;
    bool estaDisponible() const override;
    std::vector<JuegoLocal> obtenerJuegos() const override;
};
