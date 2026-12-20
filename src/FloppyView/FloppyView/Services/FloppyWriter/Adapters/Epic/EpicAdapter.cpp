#include "EpicAdapter.hpp"

std::string EpicAdapter::generarConfig(const JuegoLocal& juego) const
{
    return config_.generar(juego);
}

bool EpicAdapter::puedeInstalar(const JuegoLocal& juego) const
{
    return installer_.disponible(juego);
}

SolicitudInstalacion EpicAdapter::solicitar(const JuegoLocal& juego, const ExternalStorage& memoria) const
{
    return installer_.solicitar(juego, memoria);
}

ResultadoCreacion EpicAdapter::instalar(const JuegoLocal& juego, const ExternalStorage& memoria,
                                         const std::wstring&) const
{
    return installer_.instalar(juego, memoria);
}
