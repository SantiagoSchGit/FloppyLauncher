#pragma once

#include <cstdint>

// Layouts planos compartidos con las estructuras C# de P/Invoke.
struct JuegoLocalRequestNative
{
    const wchar_t* id;
    const wchar_t* nombre;
    const wchar_t* origen;
    const wchar_t* microsoftPackageFamilyName;
    const wchar_t* microsoftApplicationId;
};

struct ExternalStorageRequestNative
{
    const wchar_t* ruta;
    const wchar_t* nombre;
    std::uint64_t capacidadTotalBytes;
    std::uint64_t espacioLibreBytes;
};

extern "C" __declspec(dllexport) int __cdecl floppyCreateDll(
    JuegoLocalRequestNative juego,
    ExternalStorageRequestNative memoria
);
