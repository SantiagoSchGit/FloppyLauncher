#pragma once

#include "LibraryGameProvider.hpp"

class SteamGameProvider final : public LibraryGameProvider
{
public:
    std::string origen() const override;
    bool estaDisponible() const override;
    int espacioTiendaMb(const std::wstring& id) const override;


private:
    std::vector<JuegoLocal> obtenerJuegosDescargados() const override;
    std::vector<JuegoLocal> obtenerJuegosOwned() const override;
};
