#include "MicrosoftStoreConfigBuilder.hpp"

#include "Utils/GameConfigBuilderUtils.hpp"

std::string MicrosoftStoreConfigBuilder::generar(
    const JuegoLocal& juego
) const
{
    return
        "{\n"
        "  \"name\": \"" + escaparJson(juego.nombre) + "\",\n"
        "  \"microsoft_package_family_name\": \"" +
        escaparJson(juego.microsoftPackageFamilyName) + "\",\n"
        "  \"microsoft_application_id\": \"" +
        escaparJson(juego.microsoftApplicationId) + "\",\n"
        "  \"launcher\": \"microsoft_store\",\n"
        "  \"version\": 1,\n" +
        bloqueAlmacenamientoInstalado() +
        "\n}\n";
}
