#include "FloppyWriter.hpp"

#include <filesystem>
#include <fstream>

namespace
{
    constexpr char CONTENIDO_FLOPPY[] =
        "FLOPPY_LAUNCHER_IDENTIFIER\n"
        "version=1\n"
        "This file is only an identifier for Floppy Launcher.\n";

    bool escribirArchivo(
        const std::filesystem::path& ruta,
        const std::string& contenido
    )
    {
        std::ofstream archivo(ruta, std::ios::binary);

        if (!archivo)
        {
            return false;
        }

        archivo << contenido;
        return archivo.good();
    }
}

ResultadoCreacion FloppyWriter::escribir(
    const ExternalStorage& memoria,
    const std::string& json
) const
{
    namespace fs = std::filesystem;

    const fs::path raiz(memoria.ruta);

    if (!fs::is_directory(raiz))
    {
        return ResultadoCreacion::MemoriaNoDisponible;
    }

    const fs::path archivoFloppy = raiz / L"game.floppy";
    const fs::path archivoJson = raiz / L"game.json";
    const fs::path temporalFloppy =
        raiz / L".floppy_launcher_game.floppy.tmp";
    const fs::path temporalJson =
        raiz / L".floppy_launcher_game.json.tmp";

    // Primero se preparan los nuevos archivos. Si esto falla,
    // los archivos actuales todavía permanecen intactos.
    if (!escribirArchivo(temporalFloppy, CONTENIDO_FLOPPY) ||
        !escribirArchivo(temporalJson, json))
    {
        std::error_code error;
        fs::remove(temporalFloppy, error);
        fs::remove(temporalJson, error);
        return ResultadoCreacion::ErrorEscritura;
    }

    std::error_code error;

    // Solo se reemplazan los dos archivos propios del launcher.
    fs::remove(archivoFloppy, error);

    if (error)
    {
        fs::remove(temporalFloppy, error);
        fs::remove(temporalJson, error);
        return ResultadoCreacion::ErrorReemplazo;
    }

    error.clear();
    fs::remove(archivoJson, error);

    if (error)
    {
        fs::remove(temporalFloppy, error);
        fs::remove(temporalJson, error);
        return ResultadoCreacion::ErrorReemplazo;
    }

    error.clear();
    fs::rename(temporalFloppy, archivoFloppy, error);

    if (error)
    {
        fs::remove(temporalFloppy, error);
        fs::remove(temporalJson, error);
        return ResultadoCreacion::ErrorEscritura;
    }

    error.clear();
    fs::rename(temporalJson, archivoJson, error);

    if (error)
    {
        fs::remove(archivoFloppy, error);
        fs::remove(temporalJson, error);
        return ResultadoCreacion::ErrorEscritura;
    }

    return ResultadoCreacion::Exito;
}
