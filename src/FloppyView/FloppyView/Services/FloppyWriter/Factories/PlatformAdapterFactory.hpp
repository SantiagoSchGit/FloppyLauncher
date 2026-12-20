#pragma once

#include <memory>

#include "Interfaces/IPlatformAdapter.hpp"

class PlatformAdapterFactory
{
public:
    std::unique_ptr<IPlatformAdapter> crear(
        const JuegoLocal& juego
    ) const;
};
