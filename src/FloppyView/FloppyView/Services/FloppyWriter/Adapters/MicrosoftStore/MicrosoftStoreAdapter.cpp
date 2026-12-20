#include "MicrosoftStoreAdapter.hpp"

std::string MicrosoftStoreAdapter::generarConfig(const JuegoLocal& juego) const
{
    return config_.generar(juego);
}
