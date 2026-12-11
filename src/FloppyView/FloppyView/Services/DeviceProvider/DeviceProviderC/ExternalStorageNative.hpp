#pragma once

#include <cstdint>

// Layout C compatible que consume C# mediante P/Invoke.
struct ExternalStorageNative
{
    const wchar_t* ruta;
    const wchar_t* nombre;
    std::uint64_t capacidadTotalBytes;
    std::uint64_t espacioLibreBytes;
};
