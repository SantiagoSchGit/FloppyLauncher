#include "SteamGameProvider.hpp"
#include "ApiKeyReader.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <windows.h>
#include <winhttp.h>
#include <objbase.h>

#define _SILENCE_EXPERIMENTAL_COROUTINE_DEPRECATION_WARNINGS
#include <winrt/base.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>

namespace
{
    namespace fs = std::filesystem;

    std::optional<fs::path> leerRutaRegistro(HKEY raiz, const wchar_t* subclave, REGSAM vista)
    {
        HKEY clave = nullptr;

        if (RegOpenKeyExW( raiz, subclave, 0, KEY_READ | vista, &clave) != ERROR_SUCCESS)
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

            if (RegQueryValueExW(clave, nombreValor, nullptr, &tipo, nullptr, &bytes) != ERROR_SUCCESS || tipo != REG_SZ)
            {
                continue;
            }

            std::wstring valor(bytes / sizeof(wchar_t), L'\0');

            if (RegQueryValueExW( clave, nombreValor, nullptr, &tipo, reinterpret_cast<LPBYTE>(valor.data()), &bytes) != ERROR_SUCCESS)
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

    std::vector<std::string> tokenizarVdf(const std::string& contenido)
    {
        std::vector<std::string> tokens;
        std::size_t posicion = 0;

        while (posicion < contenido.size())
        {
            const unsigned char caracter =
                static_cast<unsigned char>(contenido[posicion]);

            if (std::isspace(caracter))
            {
                ++posicion;
                continue;
            }

            if (contenido[posicion] == '/' &&
                posicion + 1 < contenido.size() &&
                contenido[posicion + 1] == '/')
            {
                posicion = contenido.find('\n', posicion);
                if (posicion == std::string::npos)
                {
                    break;
                }
                continue;
            }

            if (contenido[posicion] == '{' || contenido[posicion] == '}')
            {
                tokens.emplace_back(1, contenido[posicion]);
                ++posicion;
                continue;
            }

            if (contenido[posicion] == '"')
            {
                ++posicion;
                std::string token;

                while (posicion < contenido.size())
                {
                    const char actual = contenido[posicion++];

                    if (actual == '"')
                    {
                        break;
                    }

                    if (actual == '\\' && posicion < contenido.size())
                    {
                        token.push_back(contenido[posicion++]);
                    }
                    else
                    {
                        token.push_back(actual);
                    }
                }

                tokens.push_back(std::move(token));
                continue;
            }

            const std::size_t inicio = posicion;
            while (posicion < contenido.size() &&
                   !std::isspace(static_cast<unsigned char>(contenido[posicion])) &&
                   contenido[posicion] != '{' &&
                   contenido[posicion] != '}')
            {
                ++posicion;
            }

            tokens.push_back(contenido.substr(inicio, posicion - inicio));
        }

        return tokens;
    }

    bool esSteamId64(const std::string& valor)
    {
        return valor.size() == 17 &&
            std::all_of(valor.begin(), valor.end(), [](unsigned char caracter)
            {
                return std::isdigit(caracter) != 0;
            });
    }

    std::optional<std::string> buscarSteamIdMasReciente(
        const std::string& contenido
    )
    {
        const std::vector<std::string> tokens = tokenizarVdf(contenido);
        std::size_t posicionUsuarios = 0;

        while (posicionUsuarios + 1 < tokens.size() &&
               !(tokens[posicionUsuarios] == "users" &&
                 tokens[posicionUsuarios + 1] == "{"))
        {
            ++posicionUsuarios;
        }

        if (posicionUsuarios + 1 >= tokens.size())
        {
            return std::nullopt;
        }

        std::size_t posicion = posicionUsuarios + 2;
        while (posicion < tokens.size() && tokens[posicion] != "}")
        {
            const std::string steamId = tokens[posicion++];
            if (posicion >= tokens.size() || tokens[posicion] != "{")
            {
                continue;
            }

            ++posicion;
            int profundidad = 1;
            bool esReciente = false;

            while (posicion < tokens.size() && profundidad > 0)
            {
                if (tokens[posicion] == "{")
                {
                    ++profundidad;
                }
                else if (tokens[posicion] == "}")
                {
                    --profundidad;
                }
                else if (profundidad == 1 &&
                         tokens[posicion] == "MostRecent" &&
                         posicion + 1 < tokens.size() &&
                         tokens[posicion + 1] == "1")
                {
                    esReciente = true;
                }

                ++posicion;
            }

            if (esReciente && esSteamId64(steamId))
            {
                return steamId;
            }
        }

        return std::nullopt;
    }

    std::optional<std::string> obtenerSteamIdMasReciente()
    {
        const auto rutaSteam = encontrarSteam();
        if (!rutaSteam)
        {
            return std::nullopt;
        }

        const auto contenido = leerArchivo(
            *rutaSteam / L"config" / L"loginusers.vdf"
        );

        if (!contenido)
        {
            return std::nullopt;
        }

        return buscarSteamIdMasReciente(*contenido);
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

    struct WinHttpHandle
    {
        HINTERNET valor = nullptr;

        explicit WinHttpHandle(HINTERNET handle) : valor(handle) {}
        ~WinHttpHandle()
        {
            if (valor)
            {
                WinHttpCloseHandle(valor);
            }
        }

        WinHttpHandle(const WinHttpHandle&) = delete;
        WinHttpHandle& operator=(const WinHttpHandle&) = delete;
    };

    class WinrtApartmentScope
    {
    public:
        WinrtApartmentScope()
        {
            APTTYPE tipo{};
            APTTYPEQUALIFIER calificador{};
            const HRESULT resultado = CoGetApartmentType(&tipo, &calificador);

            if (resultado == CO_E_NOTINITIALIZED)
            {
                winrt::init_apartment();
                inicializadoPorEsteScope_ = true;
            }
            else
            {
                winrt::check_hresult(resultado);
            }
        }

        ~WinrtApartmentScope()
        {
            if (inicializadoPorEsteScope_)
            {
                winrt::uninit_apartment();
            }
        }

    private:
        bool inicializadoPorEsteScope_ = false;
    };

    std::optional<std::string> solicitarJuegosOwned(
        const std::wstring& apiKey,
        const std::string& steamId
    )
    {
        // Las API keys de Steam son hexadecimales; validarlas evita insertar
        // caracteres de URL inesperados en la consulta.
        if (apiKey.size() != 32 ||
            !std::all_of(apiKey.begin(), apiKey.end(), [](wchar_t caracter)
            {
                return (caracter >= L'0' && caracter <= L'9') ||
                    (caracter >= L'a' && caracter <= L'f') ||
                    (caracter >= L'A' && caracter <= L'F');
            }))
        {
            return std::nullopt;
        }

        const std::wstring steamIdWide(steamId.begin(), steamId.end());
        const std::wstring ruta =
            L"/IPlayerService/GetOwnedGames/v1/?key=" + apiKey +
            L"&steamid=" + steamIdWide +
            L"&format=json&include_appinfo=true&include_played_free_games=true";

        WinHttpHandle sesion(WinHttpOpen(
            L"FloppyView/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0
        ));

        if (!sesion.valor)
        {
            return std::nullopt;
        }

        WinHttpSetTimeouts(sesion.valor, 5000, 5000, 10000, 10000);

        WinHttpHandle conexion(WinHttpConnect(
            sesion.valor,
            L"api.steampowered.com",
            INTERNET_DEFAULT_HTTPS_PORT,
            0
        ));

        if (!conexion.valor)
        {
            return std::nullopt;
        }

        WinHttpHandle solicitud(WinHttpOpenRequest(
            conexion.valor,
            L"GET",
            ruta.c_str(),
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE
        ));

        if (!solicitud.valor ||
            !WinHttpSendRequest(
                solicitud.valor,
                WINHTTP_NO_ADDITIONAL_HEADERS,
                0,
                WINHTTP_NO_REQUEST_DATA,
                0,
                0,
                0
            ) ||
            !WinHttpReceiveResponse(solicitud.valor, nullptr))
        {
            return std::nullopt;
        }

        DWORD codigoEstado = 0;
        DWORD tamanoCodigoEstado = sizeof(codigoEstado);
        if (!WinHttpQueryHeaders(
                solicitud.valor,
                WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &codigoEstado,
                &tamanoCodigoEstado,
                WINHTTP_NO_HEADER_INDEX
            ) || codigoEstado != HTTP_STATUS_OK)
        {
            return std::nullopt;
        }

        constexpr std::size_t TAMANO_MAXIMO_RESPUESTA = 16 * 1024 * 1024;
        std::string respuesta;

        while (true)
        {
            DWORD disponibles = 0;
            if (!WinHttpQueryDataAvailable(solicitud.valor, &disponibles))
            {
                return std::nullopt;
            }

            if (disponibles == 0)
            {
                break;
            }

            if (respuesta.size() + disponibles > TAMANO_MAXIMO_RESPUESTA)
            {
                return std::nullopt;
            }

            const std::size_t inicio = respuesta.size();
            respuesta.resize(inicio + disponibles);

            DWORD leidos = 0;
            if (!WinHttpReadData(
                    solicitud.valor,
                    respuesta.data() + inicio,
                    disponibles,
                    &leidos
                ))
            {
                return std::nullopt;
            }

            respuesta.resize(inicio + leidos);
        }

        return respuesta;
    }

    std::vector<JuegoLocal> mapearJuegosOwnedJson(
        const std::string& json
    )
    {
        std::vector<JuegoLocal> juegos;

        try
        {
            WinrtApartmentScope apartment;
            const auto raiz = winrt::Windows::Data::Json::JsonObject::Parse(
                winrt::to_hstring(json)
            );

            if (!raiz.HasKey(L"response"))
            {
                return juegos;
            }

            const auto response = raiz.GetNamedObject(L"response");
            if (!response.HasKey(L"games"))
            {
                return juegos;
            }

            const auto juegosJson = response.GetNamedArray(L"games");
            for (std::uint32_t indice = 0; indice < juegosJson.Size(); ++indice)
            {
                try
                {
                    const auto juegoJson = juegosJson.GetAt(indice).GetObject();
                    if (!juegoJson.HasKey(L"appid"))
                    {
                        continue;
                    }

                    const auto appIdJson = juegoJson.GetNamedValue(L"appid");
                    if (appIdJson.ValueType() !=
                        winrt::Windows::Data::Json::JsonValueType::Number)
                    {
                        continue;
                    }

                    const double appIdNumero = appIdJson.GetNumber();
                    if (appIdNumero <= 0 ||
                        appIdNumero > static_cast<double>(UINT32_MAX))
                    {
                        continue;
                    }

                    JuegoLocal juego;
                    juego.id = std::to_string(
                        static_cast<std::uint32_t>(appIdNumero)
                    );
                    juego.origen = "steam";
                    juego.instalado = false;

                    if (juegoJson.HasKey(L"name"))
                    {
                        const auto nombreJson = juegoJson.GetNamedValue(L"name");
                        if (nombreJson.ValueType() ==
                            winrt::Windows::Data::Json::JsonValueType::String)
                        {
                            juego.nombre = winrt::to_string(nombreJson.GetString());
                        }
                    }

                    if (juego.nombre.empty())
                    {
                        juego.nombre = "Steam app " + juego.id;
                    }

                    juegos.push_back(std::move(juego));
                }
                catch (...)
                {
                    // Ignora una entrada malformada y conserva el resto.
                }
            }
        }
        catch (...)
        {
            return {};
        }

        return juegos;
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

std::vector<JuegoLocal> SteamGameProvider::obtenerJuegosDescargados() const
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
            juego.instalado = true;

            juegos.push_back(std::move(juego));
        }
    }

    return juegos;
}

std::vector<JuegoLocal> SteamGameProvider::obtenerJuegosOwned() const
{
    const auto apiKey = ApiKeyReader::leerApiKey(L"Steam");
    const auto steamId = obtenerSteamIdMasReciente();

    if (!apiKey || apiKey->empty() || !steamId)
    {
        return {};
    }

    const auto respuesta = solicitarJuegosOwned(*apiKey, *steamId);
    if (!respuesta)
    {
        return {};
    }

    return mapearJuegosOwnedJson(*respuesta);
}

std::vector<JuegoLocal> SteamGameProvider::obtenerJuegos() const
{
    std::vector<JuegoLocal> juegos = obtenerJuegosDescargados();
    std::unordered_map<std::string, std::size_t> indicesPorAppId;

    for (std::size_t indice = 0; indice < juegos.size(); ++indice)
    {
        juegos[indice].instalado = true;
        indicesPorAppId.emplace(juegos[indice].id, indice);
    }

    for (JuegoLocal& juegoOwned : obtenerJuegosOwned())
    {
        const auto existente = indicesPorAppId.find(juegoOwned.id);
        if (existente != indicesPorAppId.end())
        {
            juegos[existente->second].instalado = true;
            continue;
        }

        juegoOwned.instalado = false;
        indicesPorAppId.emplace(juegoOwned.id, juegos.size());
        juegos.push_back(std::move(juegoOwned));
    }

    return juegos;
}
