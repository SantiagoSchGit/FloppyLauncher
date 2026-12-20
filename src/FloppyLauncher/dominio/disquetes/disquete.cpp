#include "disquete.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "../../infraestructura/logger/Logger.hpp"

namespace
{
    bool leerArchivoTexto(
        const std::filesystem::path& ruta,
        std::string& contenido
    )
    {
        std::ifstream archivo(ruta);

        if (!archivo)
        {
            return false;
        }

        contenido.assign(
            std::istreambuf_iterator<char>(archivo),
            std::istreambuf_iterator<char>()
        );

        return true;
    }

    bool leerFloppy(
        const std::filesystem::path& ruta,
        std::string& identificador,
        unsigned int& version
    )
    {
        std::ifstream archivo(ruta);

        if (!archivo)
        {
            return false;
        }

        std::string lineaVersion;
        std::getline(archivo, identificador);
        std::getline(archivo, lineaVersion);

        constexpr char PREFIJO_VERSION[] = "version=";

        if (lineaVersion.rfind(PREFIJO_VERSION, 0) != 0)
        {
            version = 0;
            return true;
        }

        try
        {
            version = static_cast<unsigned int>(
                std::stoul(
                    lineaVersion.substr(
                        sizeof(PREFIJO_VERSION) - 1
                    )
                )
            );
        }
        catch (...)
        {
            version = 0;
        }

        return true;
    }

    bool obtenerTextoJson(
        const std::string& contenido,
        const std::string& clave,
        std::string& valor
    )
    {
        const std::string claveJson = "\"" + clave + "\"";
        const std::size_t posicionClave = contenido.find(claveJson);

        if (posicionClave == std::string::npos)
        {
            return false;
        }

        const std::size_t dosPuntos =
            contenido.find(':', posicionClave + claveJson.size());

        if (dosPuntos == std::string::npos)
        {
            return false;
        }

        const std::size_t comillaInicial =
            contenido.find('"', dosPuntos + 1);

        if (comillaInicial == std::string::npos)
        {
            return false;
        }

        const std::size_t comillaFinal =
            contenido.find('"', comillaInicial + 1);

        if (comillaFinal == std::string::npos)
        {
            return false;
        }

        valor = contenido.substr(
            comillaInicial + 1,
            comillaFinal - comillaInicial - 1
        );

        return true;
    }

    bool obtenerNumeroJson(
        const std::string& contenido,
        const std::string& clave,
        unsigned int& valor
    )
    {
        const std::string claveJson = "\"" + clave + "\"";
        const std::size_t posicionClave = contenido.find(claveJson);

        if (posicionClave == std::string::npos)
        {
            return false;
        }

        const std::size_t dosPuntos =
            contenido.find(':', posicionClave + claveJson.size());

        if (dosPuntos == std::string::npos)
        {
            return false;
        }

        const std::size_t primerDigito =
            contenido.find_first_of("0123456789", dosPuntos + 1);

        if (primerDigito == std::string::npos)
        {
            return false;
        }

        const std::size_t finalNumero =
            contenido.find_first_not_of(
                "0123456789",
                primerDigito
            );

        try
        {
            valor = static_cast<unsigned int>(
                std::stoul(
                    contenido.substr(
                        primerDigito,
                        finalNumero - primerDigito
                    )
                )
            );
        }
        catch (...)
        {
            return false;
        }

        return true;
    }

    void mostrarJson(const std::string& contenido)
    {
        std::cout << "Contenido de game.json:\n";

        std::cout << contenido;

        if (!contenido.empty() && contenido.back() != '\n')
        {
            std::cout << '\n';
        }
    }
}

std::optional<Disquete> DisqueteReader::leer(
    const std::wstring& rutaUnidad
) const
{
    namespace fs = std::filesystem;

    const fs::path raiz(rutaUnidad);
    const fs::path archivoFloppy = raiz / L"game.floppy";
    const fs::path archivoJson = raiz / L"game.json";

    std::error_code error;

    if (!fs::is_regular_file(archivoFloppy, error) ||
        !fs::is_regular_file(archivoJson, error))
    {
        Logger::error(
            "No se encontraron game.floppy y game.json."
        );

        return std::nullopt;
    }

    Disquete disquete;
    disquete.ruta = rutaUnidad;
    disquete.juego.unidad = rutaUnidad;

    if (!leerFloppy(
            archivoFloppy,
            disquete.identificador,
            disquete.versionFloppy
        ))
    {
        Logger::error("No se pudo leer game.floppy.");
        return std::nullopt;
    }

    std::string contenidoJson;

    if (!leerArchivoTexto(archivoJson, contenidoJson))
    {
        Logger::error("No se pudo leer game.json.");
        return std::nullopt;
    }

    mostrarJson(contenidoJson);
    obtenerTextoJson(contenidoJson, "epic_client", disquete.juego.epicClient);

    obtenerTextoJson(
        contenidoJson,
        "name",
        disquete.juego.nombre
    );

    obtenerTextoJson(
        contenidoJson,
        "launcher",
        disquete.juego.launcher
    );

    obtenerNumeroJson(
        contenidoJson,
        "steam_appid",
        disquete.juego.steamAppId
    );

    obtenerTextoJson(
        contenidoJson,
        "epic_app_id",
        disquete.juego.epicAppId
    );

    obtenerTextoJson(
        contenidoJson,
        "microsoft_package_family_name",
        disquete.juego.microsoftPackageFamilyName
    );

    obtenerTextoJson(
        contenidoJson,
        "microsoft_application_id",
        disquete.juego.microsoftApplicationId
    );

    return disquete;
}
