#include "RemovableDeviceScanner.hpp"

#include <utility>
#include <windows.h>

namespace
{
    constexpr wchar_t PRIMERA_LETRA_UNIDAD = L'A';
    constexpr DWORD CANTIDAD_LETRAS_UNIDAD = 26;

    std::wstring crearRutaUnidad(DWORD indice)
    {
        return {
            static_cast<wchar_t>(
                PRIMERA_LETRA_UNIDAD + indice
            ),
            L':',
            L'\\'
        };
    }
}

std::vector<UnidadDetectada>
RemovableDeviceScanner::obtenerUnidades() const
{
    std::vector<UnidadDetectada> unidadesDetectadas;
    const DWORD unidades = GetLogicalDrives();

    if (unidades == 0)
    {
        return unidadesDetectadas;
    }

    for (DWORD indice = 0;
         indice < CANTIDAD_LETRAS_UNIDAD;
         ++indice)
    {
        const DWORD mascara = 1u << indice;

        if ((unidades & mascara) == 0)
        {
            continue;
        }

        const std::wstring ruta = crearRutaUnidad(indice);

        // DRIVE_REMOVABLE incluye memorias USB y otros medios extraibles.
        if (GetDriveTypeW(ruta.c_str()) != DRIVE_REMOVABLE)
        {
            continue;
        }

        wchar_t nombre[MAX_PATH]{};
        DWORD numeroSerie = 0;
        GetVolumeInformationW(
            ruta.c_str(),
            nombre,
            MAX_PATH,
            &numeroSerie,
            nullptr,
            nullptr,
            nullptr,
            0
        );

        ULARGE_INTEGER espacioLibre{};
        ULARGE_INTEGER capacidadTotal{};
        ULARGE_INTEGER espacioTotalDisponible{};

        const BOOL tieneMedio = GetDiskFreeSpaceExW(
            ruta.c_str(),
            &espacioTotalDisponible,
            &capacidadTotal,
            &espacioLibre
        );

        // Evita mostrar lectores de tarjetas o unidades extraibles
        // que existen, pero no tienen una memoria insertada.
        if (!tieneMedio)
        {
            continue;
        }

        UnidadDetectada memoria;
        memoria.ruta = ruta;
        memoria.nombre = nombre;
        memoria.capacidadTotalBytes = capacidadTotal.QuadPart;
        memoria.espacioLibreBytes = espacioLibre.QuadPart;
        memoria.numeroSerie = numeroSerie;

        unidadesDetectadas.push_back(std::move(memoria));
    }

    return unidadesDetectadas;
}
