#include "ExternalStorageCatalog.hpp"
#include "ExternalStorageNative.hpp"

#include <algorithm>
#include <utility>
#include <vector>
#include <windows.h>

namespace
{
    constexpr wchar_t PRIMERA_LETRA_UNIDAD = L'A';
    constexpr DWORD CANTIDAD_LETRAS_UNIDAD = 26;

    // Mantiene vivas las cadenas hasta que C# termina de leer el buffer.
    thread_local std::vector<ExternalStorage> memoriasActuales;

    std::wstring crearRutaUnidad(DWORD indice)
    {
        std::wstring ruta;
        ruta.push_back(static_cast<wchar_t>(PRIMERA_LETRA_UNIDAD + indice));
        ruta += L":\\";
        return ruta;
    }
}

std::vector<ExternalStorage> ExternalStorageCatalog::obtenerMemorias() const
{
    std::vector<ExternalStorage> memorias;
    const DWORD unidades = GetLogicalDrives();

    if (unidades == 0)
    {
        return memorias;
    }

    for (DWORD indice = 0; indice < CANTIDAD_LETRAS_UNIDAD; ++indice)
    {
        const DWORD mascara = 1u << indice;
        if ((unidades & mascara) == 0)
        {
            continue;
        }

        const std::wstring ruta = crearRutaUnidad(indice);
        if (GetDriveTypeW(ruta.c_str()) != DRIVE_REMOVABLE)
        {
            continue;
        }

        wchar_t nombre[MAX_PATH]{};
        GetVolumeInformationW(
            ruta.c_str(), nombre, MAX_PATH,
            nullptr, nullptr, nullptr, nullptr, 0);

        ULARGE_INTEGER espacioLibreDisponible{};
        ULARGE_INTEGER capacidadTotal{};
        ULARGE_INTEGER espacioLibreTotal{};
        const BOOL tieneMedio = GetDiskFreeSpaceExW(
            ruta.c_str(),
            &espacioLibreDisponible,
            &capacidadTotal,
            &espacioLibreTotal);

        // Descarta lectores extraíbles vacíos o unidades no accesibles.
        if (!tieneMedio)
        {
            continue;
        }

        ExternalStorage memoria;
        memoria.ruta = ruta;
        memoria.nombre = nombre;
        memoria.capacidadTotalBytes = capacidadTotal.QuadPart;
        memoria.espacioLibreBytes = espacioLibreTotal.QuadPart;
        memorias.push_back(std::move(memoria));
    }

    return memorias;
}

extern "C" __declspec(dllexport) int obtenerCantidadDispositivos()
{
    const ExternalStorageCatalog catalogo;
    memoriasActuales = catalogo.obtenerMemorias();
    return static_cast<int>(memoriasActuales.size());
}

extern "C" __declspec(dllexport) int copiarDispositivos(
    ExternalStorageNative* destino,
    int capacidad)
{
    if (destino == nullptr || capacidad <= 0)
    {
        return 0;
    }

    const int cantidad = (std::min)(
        capacidad,
        static_cast<int>(memoriasActuales.size()));

    for (int indice = 0; indice < cantidad; ++indice)
    {
        const ExternalStorage& memoria = memoriasActuales[indice];
        destino[indice] = {
            memoria.ruta.c_str(),
            memoria.nombre.c_str(),
            memoria.capacidadTotalBytes,
            memoria.espacioLibreBytes
        };
    }

    return cantidad;
}
