#pragma once

#include <cstdint>
#include <string>

struct ExternalStorage
{
    std::wstring ruta;
    std::wstring nombre;
    std::uint64_t capacidadTotalBytes = 0;
    std::uint64_t espacioLibreBytes = 0;
    std::uint32_t numeroSerie = 0;
};
