#include "EpicAdapter.hpp"

std::string EpicAdapter::generarConfig(const JuegoLocal& juego) const
{
    return config_.generar(juego);
}
