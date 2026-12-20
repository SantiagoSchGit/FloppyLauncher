#pragma once

#include "LibraryGameProvider.hpp"

class SteamGameProvider final : public LibraryGameProvider
{
public:
    std::string origen() const override;
    bool estaDisponible() const override;
    int espacioTiendaMb(const std::wstring& id) const override;


private:
    ResultadoConsulta consultarInstalados() const override;
    ResultadoConsulta consultarBiblioteca() const override;
};
