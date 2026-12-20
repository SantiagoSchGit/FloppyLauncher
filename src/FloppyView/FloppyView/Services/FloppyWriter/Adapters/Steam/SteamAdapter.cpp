#include "SteamAdapter.hpp"

std::string SteamAdapter::generarConfig(const JuegoLocal& juego) const
{
    return config_.generar(juego);
}

bool SteamAdapter::puedeInstalar(const JuegoLocal& juego) const
{
    return installer_.disponible(juego);
}

SolicitudInstalacion SteamAdapter::solicitar(const JuegoLocal& juego, const ExternalStorage& memoria) const
{
    return installer_.solicitar(juego, memoria);
}

ResultadoCreacion SteamAdapter::instalar(const JuegoLocal& juego, const ExternalStorage& memoria,
                                         const std::wstring& respuesta) const
{
    return installer_.instalar(juego, memoria, respuesta);
}
