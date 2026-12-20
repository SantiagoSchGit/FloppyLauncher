#include "SteamConfigBuilder.hpp"

#include "Utils/GameConfigBuilderUtils.hpp"

std::string SteamConfigBuilder::generar(
    const JuegoLocal& juego
) const
{
    return
        "{\n"
        "  \"name\": \"" + escaparJson(juego.nombre) + "\",\n"
        "  \"steam_appid\": " + juego.id + ",\n"
        "  \"launcher\": \"steam\",\n"
        "  \"version\": 1,\n" +
        bloqueAlmacenamientoInstalado() +
        "\n}\n";
}
