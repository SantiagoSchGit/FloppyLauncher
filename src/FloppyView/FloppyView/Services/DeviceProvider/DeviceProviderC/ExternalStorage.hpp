#pragma once

#include <cstdint>

struct ExternalStorage
{
    const wchar_t* ruta;
    const wchar_t* nombre;
    std::uint64_t capacidadTotalBytes;
    std::uint64_t espacioLibreBytes;
};
