#pragma once

#include <vector>

#include "UnidadDetectada.hpp"

class RemovableDeviceScanner
{
public:
    std::vector<UnidadDetectada> obtenerUnidades() const;
};
