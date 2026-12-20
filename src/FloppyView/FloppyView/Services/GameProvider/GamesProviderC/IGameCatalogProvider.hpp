#pragma once

#include "CatalogResult.hpp"

#include <string>

class IGameCatalogProvider
{
public:
    virtual ~IGameCatalogProvider() = default;

    virtual std::string origen() const = 0;
    // Espacio de instalación remoto en MB decimales. Cero si se desconoce.
    virtual int espacioTiendaMb(const std::wstring&) const { return 0; }
    virtual bool estaDisponible() const = 0;

    virtual ResultadoConsulta consultarInstalados() const = 0;

    virtual ResultadoConsulta consultarBiblioteca() const
    {
        ResultadoConsulta resultado;
        resultado.estado = EstadoConsulta::NoDisponible;
        return resultado;
    }
};
