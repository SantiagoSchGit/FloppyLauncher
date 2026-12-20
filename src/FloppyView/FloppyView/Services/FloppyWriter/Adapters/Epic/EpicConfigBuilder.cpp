#include "EpicConfigBuilder.hpp"

#include "Utils/GameConfigBuilderUtils.hpp"

static std::string configEpic(const JuegoLocal& juego, bool usb)
{
    return
        "{\n"
        "  \"name\": \"" + escaparJson(juego.nombre) + "\",\n"
        "  \"epic_app_id\": \"" +
        escaparJson(juego.id) + "\",\n"
        "  \"launcher\": \"epic\",\n"
        "  \"version\": 1,\n" +
        (usb ? "  \"epic_client\": \"legendary\",\n"
               "  \"game_storage\": {\"type\": \"external\", \"relative_path\": \"EpicGames/" +
               escaparJson(juego.id) + "\"}" : bloqueAlmacenamientoInstalado()) +
        "\n}\n";
}

std::string EpicConfigBuilder::generar(const JuegoLocal& juego) const
{
    return configEpic(juego, false);
}

std::string EpicConfigBuilder::generarUsb(const JuegoLocal& juego) const
{
    return configEpic(juego, true);
}