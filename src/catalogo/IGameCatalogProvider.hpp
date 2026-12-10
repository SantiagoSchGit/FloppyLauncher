#pragma once

#include <string>
#include <vector>

#include "JuegoLocal.hpp"

class IGameCatalogProvider
{
public:
    virtual ~IGameCatalogProvider() = default;

    virtual std::string origen() const = 0;
    virtual bool estaDisponible() const = 0;
    virtual std::vector<JuegoLocal> obtenerJuegos() const = 0;
};
