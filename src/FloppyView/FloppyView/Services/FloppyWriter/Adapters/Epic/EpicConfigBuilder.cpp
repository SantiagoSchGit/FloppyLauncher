#include "EpicConfigBuilder.hpp"

#include "Utils/GameConfigBuilderUtils.hpp"

std::string EpicConfigBuilder::generar(
    const JuegoLocal& juego
) const
{
    return
        "{\n"
        "  \"name\": \"" + escaparJson(juego.nombre) + "\",\n"
        "  \"epic_app_id\": \"" +
        escaparJson(juego.id) + "\",\n"
        "  \"launcher\": \"epic\",\n"
        "  \"version\": 1,\n" +
        bloqueAlmacenamientoInstalado() +
        "\n}\n";
}
