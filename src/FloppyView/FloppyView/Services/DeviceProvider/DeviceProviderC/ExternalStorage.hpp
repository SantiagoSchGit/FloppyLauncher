#pragma once

#include <cstdint>
#include <string>

// Modelo interno del catálogo nativo. No cruza directamente P/Invoke.
struct ExternalStorage
{
    std::wstring ruta;
    std::wstring nombre;
    std::uint64_t capacidadTotalBytes = 0;
    std::uint64_t espacioLibreBytes = 0;
};
