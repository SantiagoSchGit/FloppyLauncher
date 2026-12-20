#include "Interfaces/IPlatformAdapter.hpp"
#include <windows.h>

namespace
{
    std::wstring volumen(const ExternalStorage& memoria)
    {
        wchar_t nombre[64]{};
        return GetVolumeNameForVolumeMountPointW(memoria.ruta.c_str(), nombre, 64)
            ? nombre : L"";
    }
}

ResultadoCreacion IPlatformAdapter::crear(const JuegoLocal& juego, const ExternalStorage& memoria,
    bool instalarJuego, const wchar_t* respuesta, SolicitudInstalacion& solicitud) const
{
    using R = ResultadoCreacion;
    if (instalarJuego)
    {
        if (!puedeInstalar(juego)) return R::NoDisponible;
        const auto actual = volumen(memoria);
        if (actual.empty()) return R::MemoriaNoDisponible;
        if (!respuesta)
        {
            solicitud = solicitar(juego, memoria);
            solicitud.volumen = actual;
            return R::SolicitarDatos;
        }
        if (actual != solicitud.volumen) return R::MemoriaNoDisponible;
        const auto resultado = instalar(juego, memoria, respuesta);
        if (resultado != R::Exito) return resultado;
        if (actual != volumen(memoria)) return R::MemoriaNoDisponible;
    }

    return writer_.escribir(memoria, instalarJuego ? generarConfigUsb(juego) : generarConfig(juego));
}
