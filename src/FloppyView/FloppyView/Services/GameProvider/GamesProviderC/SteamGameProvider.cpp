#include "SteamGameProvider.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <unordered_set>

#include <windows.h>

namespace
{
    namespace fs = std::filesystem;

    std::optional<fs::path> leerRutaRegistro(
        HKEY raiz,
        const wchar_t* subclave,
        REGSAM vista
    )
    {
        HKEY clave = nullptr;

        if (RegOpenKeyExW(
                raiz,
                subclave,
                0,
                KEY_READ | vista,
                &clave
            ) != ERROR_SUCCESS)
        {
            return std::nullopt;
        }

        const wchar_t* nombresValor[] = {
            L"SteamPath",
            L"InstallPath"
        };

        for (const wchar_t* nombreValor : nombresValor)
        {
            DWORD tipo = 0;
            DWORD bytes = 0;

            if (RegQueryValueExW(
                    clave,
                    nombreValor,
                    nullptr,
                    &tipo,
                    nullptr,
                    &bytes
                ) != ERROR_SUCCESS ||
                tipo != REG_SZ)
            {
                continue;
            }

            std::wstring valor(bytes / sizeof(wchar_t), L'\0');

            if (RegQueryValueExW(
                    clave,
                    nombreValor,
                    nullptr,
                    &tipo,
                    reinterpret_cast<LPBYTE>(valor.data()),
                    &bytes
                ) != ERROR_SUCCESS)
            {
                continue;
            }

            RegCloseKey(clave);

            if (!valor.empty() && valor.back() == L'\0')
            {
                valor.pop_back();
            }

            return fs::path(valor);
        }

        RegCloseKey(clave);
        return std::nullopt;
    }

    std::optional<fs::path> encontrarSteam()
    {
        const wchar_t* subclaves[] = {
            L"Software\\Valve\\Steam",
            L"Software\\WOW6432Node\\Valve\\Steam"
        };

        const HKEY raices[] = {
            HKEY_CURRENT_USER,
            HKEY_LOCAL_MACHINE
        };

        const REGSAM vistas[] = {
            KEY_WOW64_64KEY,
            KEY_WOW64_32KEY
        };

        for (HKEY raiz : raices)
        {
            for (const wchar_t* subclave : subclaves)
            {
                for (REGSAM vista : vistas)
                {
                    auto ruta = leerRutaRegistro(
                        raiz,
                        subclave,
                        vista
                    );

                    if (ruta.has_value() &&
                        fs::exists(*ruta))
                    {
                        return ruta;
                    }
                }
            }
        }

        std::vector<fs::path> rutasHabituales;
        for (const wchar_t* variable : {
                 L"ProgramFiles(x86)",
                 L"ProgramFiles",
                 L"LOCALAPPDATA"})
        {
            std::wstring valor(32768, L'\0');
            const DWORD longitud = GetEnvironmentVariableW(
                variable,
                valor.data(),
                static_cast<DWORD>(valor.size())
            );

            if (longitud == 0 || longitud >= valor.size())
            {
                continue;
            }

            valor.resize(longitud);
            const fs::path base(valor);
            rutasHabituales.push_back(
                variable == std::wstring(L"LOCALAPPDATA")
                    ? base / L"Programs" / L"Steam"
                    : base / L"Steam"
            );
        }

        for (const fs::path& ruta : rutasHabituales)
        {
            std::error_code error;
            if (fs::is_directory(ruta / L"steamapps", error))
            {
                return ruta;
            }
        }

        return std::nullopt;
    }

    std::string desescaparVdf(std::string valor)
    {
        std::string resultado;

        for (std::size_t i = 0; i < valor.size(); ++i)
        {
            if (valor[i] == '\\' &&
                i + 1 < valor.size() &&
                valor[i + 1] == '\\')
            {
                resultado += '\\';
                ++i;
            }
            else
            {
                resultado += valor[i];
            }
        }

        return resultado;
    }

    std::optional<std::string> obtenerClaveVdf(
        const std::string& contenido,
        const std::string& clave
    )
    {
        const std::string claveVdf = "\"" + clave + "\"";
        const std::size_t posicionClave = contenido.find(claveVdf);

        if (posicionClave == std::string::npos)
        {
            return std::nullopt;
        }

        const std::size_t comillaInicial =
            contenido.find('"', posicionClave + claveVdf.size());

        if (comillaInicial == std::string::npos)
        {
            return std::nullopt;
        }

        const std::size_t comillaFinal =
            contenido.find('"', comillaInicial + 1);

        if (comillaFinal == std::string::npos)
        {
            return std::nullopt;
        }

        return desescaparVdf(
            contenido.substr(
                comillaInicial + 1,
                comillaFinal - comillaInicial - 1
            )
        );
    }

    std::optional<std::string> leerArchivo(
        const fs::path& ruta
    )
    {
        std::ifstream archivo(ruta);

        if (!archivo)
        {
            return std::nullopt;
        }

        return std::string(
            std::istreambuf_iterator<char>(archivo),
            std::istreambuf_iterator<char>()
        );
    }

    fs::path encontrarImagen(
        const fs::path& steam,
        const std::string& appId
    )
    {
        const fs::path cache =
            steam / L"appcache" / L"librarycache";

        const fs::path candidatos[] = {
            cache / appId / L"library_600x900.jpg",
            cache / appId / L"header.jpg",
            cache / appId / L"library_capsule.jpg",
            cache / appId / L"logo.png"
        };

        for (const fs::path& candidato : candidatos)
        {
            if (fs::is_regular_file(candidato))
            {
                return candidato;
            }
        }

        return {};
    }
}

std::string SteamGameProvider::origen() const
{
    return "steam";
}

bool SteamGameProvider::estaDisponible() const
{
    return encontrarSteam().has_value();
}

std::vector<JuegoLocal> SteamGameProvider::obtenerJuegos() const
{
    std::vector<JuegoLocal> juegos;
    const auto rutaSteam = encontrarSteam();

    if (!rutaSteam.has_value())
    {
        return juegos;
    }

    std::vector<fs::path> bibliotecas = {
        *rutaSteam
    };

    const fs::path archivoBibliotecas =
        *rutaSteam / L"steamapps" / L"libraryfolders.vdf";

    if (const auto contenido = leerArchivo(archivoBibliotecas))
    {
        std::size_t posicion = 0;

        while ((posicion = contenido->find("\"path\"", posicion))
               != std::string::npos)
        {
            const std::size_t comillaInicial =
                contenido->find('"', posicion + 6);

            const std::size_t comillaFinal =
                contenido->find('"', comillaInicial + 1);

            if (comillaInicial != std::string::npos &&
                comillaFinal != std::string::npos)
            {
                bibliotecas.emplace_back(
                    desescaparVdf(
                        contenido->substr(
                            comillaInicial + 1,
                            comillaFinal - comillaInicial - 1
                        )
                    )
                );
            }

            posicion = comillaFinal == std::string::npos
                ? contenido->size()
                : comillaFinal + 1;
        }
    }

    std::unordered_set<std::string> idsEncontrados;

    for (const fs::path& biblioteca : bibliotecas)
    {
        const fs::path steamapps = biblioteca / L"steamapps";

        std::error_code error;
        fs::directory_iterator archivos(steamapps, error);

        for (const auto& entrada : archivos)
        {
            const std::string nombreArchivo =
                entrada.path().filename().string();

            if (nombreArchivo.rfind("appmanifest_", 0) != 0 ||
                entrada.path().extension() != ".acf")
            {
                continue;
            }

            const auto contenido = leerArchivo(entrada.path());

            if (!contenido)
            {
                continue;
            }

            const auto appId = obtenerClaveVdf(*contenido, "appid");
            const auto nombre = obtenerClaveVdf(*contenido, "name");
            const auto carpeta = obtenerClaveVdf(*contenido, "installdir");

            if (!appId || !nombre || !carpeta ||
                !idsEncontrados.insert(*appId).second)
            {
                continue;
            }

            JuegoLocal juego;
            juego.id = *appId;
            juego.nombre = *nombre;
            juego.origen = "steam";
            juego.rutaInstalacion =
                steamapps / L"common" / fs::path(*carpeta);
            juego.rutaImagen = encontrarImagen(
                *rutaSteam,
                *appId
            );

            juegos.push_back(std::move(juego));
        }
    }

    return juegos;
}
