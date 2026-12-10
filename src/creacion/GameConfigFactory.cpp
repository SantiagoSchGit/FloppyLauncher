#include "GameConfigFactory.hpp"

#include "EpicConfigBuilder.hpp"
#include "MicrosoftStoreConfigBuilder.hpp"
#include "SteamConfigBuilder.hpp"

std::unique_ptr<IGameConfigBuilder> GameConfigFactory::crear(
    const JuegoLocal& juego
) const
{
    if (juego.origen == "steam")
    {
        return std::make_unique<SteamConfigBuilder>();
    }

    if (juego.origen == "epic")
    {
        return std::make_unique<EpicConfigBuilder>();
    }

    if (juego.origen == "microsoft_store" ||
        juego.origen == "microsoft")
    {
        return std::make_unique<MicrosoftStoreConfigBuilder>();
    }

    return nullptr;
}
