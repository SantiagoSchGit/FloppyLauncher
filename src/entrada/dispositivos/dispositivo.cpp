#include <iostream>

#include <windows.h>
#include <dbt.h>

#include "../../aplicacion/ApplicationController.hpp"
#include "../../infraestructura/logger/Logger.hpp"
#include "dispositivo.hpp"

void manejarCambioDispositivo(
    WPARAM evento,
    LPARAM datos,
    ApplicationController& aplicacion
)
{
    if (evento != DBT_DEVICEARRIVAL &&
        evento != DBT_DEVICEREMOVECOMPLETE)
    {
        return;
    }

    if (datos == 0)
    {
        return;
    }

    auto* cabecera =
        reinterpret_cast<PDEV_BROADCAST_HDR>(datos);

    if (cabecera->dbch_devicetype != DBT_DEVTYP_VOLUME)
    {
        return;
    }

    auto* volumen =
        reinterpret_cast<PDEV_BROADCAST_VOLUME>(datos);

    for (int unidad = 0; unidad < 26; ++unidad)
    {
        if ((volumen->dbcv_unitmask & (1u << unidad)) == 0)
        {
            continue;
        }

        wchar_t ruta[] = {
            static_cast<wchar_t>(L'A' + unidad),
            L':',
            L'\\',
            L'\0'
        };

        if (evento == DBT_DEVICEARRIVAL)
        {
            std::wcout
                << L"Unidad conectada: "
                << ruta
                << std::endl;

            Logger::info("Unidad conectada.");

            aplicacion.procesarUnidad(ruta);
        }
        else
        {
            std::wcout
                << L"Unidad desconectada: "
                << ruta
                << std::endl;

            Logger::info("Unidad desconectada.");
        }
    }
}
