#include "PlatformAdapterFactory.hpp"

#include "Adapters/Epic/EpicAdapter.hpp"
#include "Adapters/MicrosoftStore/MicrosoftStoreAdapter.hpp"
#include "Adapters/Steam/SteamAdapter.hpp"

std::unique_ptr<IPlatformAdapter> PlatformAdapterFactory::crear(
    const JuegoLocal& juego
) const
{
    if (juego.origen == "steam")
    {
        return std::make_unique<SteamAdapter>();
    }
    else if (juego.origen == "epic")
    {
        return std::make_unique<EpicAdapter>();
    }
    else if (juego.origen == "microsoft_store" ||
             juego.origen == "microsoft")
    {
        return std::make_unique<MicrosoftStoreAdapter>();
    }

    return nullptr;
}
