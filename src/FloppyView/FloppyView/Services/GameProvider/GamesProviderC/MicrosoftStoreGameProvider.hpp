#pragma once

#include "IGameCatalogProvider.hpp"

class MicrosoftStoreGameProvider final
    : public IGameCatalogProvider
{
public:
    std::string origen() const override;
    bool estaDisponible() const override;
    std::vector<JuegoLocal> obtenerJuegos() const override;
};
