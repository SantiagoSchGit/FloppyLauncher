#include "SteamGameProvider.hpp"
#include "ApiKeyReader.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <mutex>
#include <regex>
#include <cmath>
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

#include "../../../Common/logger/Logger.hpp"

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
        std::vector<std::string> steamIdsEncontrados;
        std::optional<std::string> steamIdMasReciente;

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

            if (esSteamId64(steamId))
            {
                steamIdsEncontrados.push_back(steamId);
                if (esReciente)
                {
                    steamIdMasReciente = steamId;
                }
            }
        }

        if (steamIdMasReciente)
        {
            return steamIdMasReciente;
        }

        if (steamIdsEncontrados.size() == 1)
        {
            Logger::info(
                "Steam: loginusers.vdf no marca MostRecent=1; "
                "se usará la única cuenta encontrada."
            );
            return steamIdsEncontrados.front();
        }

        if (steamIdsEncontrados.size() > 1)
        {
            Logger::error(
                "Steam: hay varias cuentas en loginusers.vdf y ninguna está "
                "marcada como MostRecent=1."
            );
        }
        else
        {
            Logger::error(
                "Steam: loginusers.vdf no contiene claves de cuenta SteamID64 válidas."
            );
        }

        return std::nullopt;
    }

    std::optional<std::string> obtenerSteamIdMasReciente()
    {
        const auto rutaSteam = encontrarSteam();
        if (!rutaSteam)
        {
            Logger::error("Steam: no se pudo detectar la carpeta de instalación.");
            return std::nullopt;
        }

        const auto contenido = leerArchivo(
            *rutaSteam / L"config" / L"loginusers.vdf"
        );

        if (!contenido)
        {
            Logger::error(
                "Steam: no se pudo leer la carpeta Steam\\config\\loginusers.vdf."
            );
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

    void registrarErrorWinHttp(const char* operacion)
    {
        const DWORD codigoError = GetLastError();
        Logger::error(
            std::string("Steam API: fallo en ") + operacion +
            " (WinHTTP " + std::to_string(codigoError) + ")"
        );
    }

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

    std::optional<std::string> solicitarSteam(const wchar_t* host, const std::wstring& ruta)
    {
        WinHttpHandle sesion(WinHttpOpen(
            L"FloppyView/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0
        ));

        if (!sesion.valor)
        {
            registrarErrorWinHttp("abrir la sesión HTTP");
            return std::nullopt;
        }

        WinHttpSetTimeouts(sesion.valor, 5000, 5000, 10000, 10000);

        WinHttpHandle conexion(WinHttpConnect(
            sesion.valor,
            host,
            INTERNET_DEFAULT_HTTPS_PORT,
            0
        ));

        if (!conexion.valor)
        {
            registrarErrorWinHttp("conectar con Steam");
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

        if (!solicitud.valor)
        {
            registrarErrorWinHttp("crear la solicitud");
            return std::nullopt;
        }

        if (!WinHttpSendRequest(
                solicitud.valor,
                WINHTTP_NO_ADDITIONAL_HEADERS,
                0,
                WINHTTP_NO_REQUEST_DATA,
                0,
                0,
                0
            ))
        {
            registrarErrorWinHttp("enviar la solicitud");
            return std::nullopt;
        }

        if (!WinHttpReceiveResponse(solicitud.valor, nullptr))
        {
            registrarErrorWinHttp("recibir la respuesta");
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
            ))
        {
            registrarErrorWinHttp("leer el código HTTP de respuesta");
            return std::nullopt;
        }

        if (codigoEstado != HTTP_STATUS_OK)
        {
            Logger::error(
                "Steam API: respuesta HTTP " + std::to_string(codigoEstado) + "."
            );
            return std::nullopt;
        }

        Logger::info("Steam API: estado HTTP 200.");

        constexpr std::size_t TAMANO_MAXIMO_RESPUESTA = 16 * 1024 * 1024;
        std::string respuesta;

        while (true)
        {
            DWORD disponibles = 0;
            if (!WinHttpQueryDataAvailable(solicitud.valor, &disponibles))
            {
                registrarErrorWinHttp("consultar el tamaño de la respuesta");
                return std::nullopt;
            }

            if (disponibles == 0)
            {
                break;
            }

            if (respuesta.size() + disponibles > TAMANO_MAXIMO_RESPUESTA)
            {
                Logger::error("Steam API: la respuesta excede el límite de tamaño.");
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
                registrarErrorWinHttp("leer el cuerpo de la respuesta");
                return std::nullopt;
            }

            respuesta.resize(inicio + leidos);
        }

        Logger::info(
            "Steam API: respuesta recibida (" +
            std::to_string(respuesta.size()) + " bytes)."
        );
        return respuesta;
    }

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
            Logger::error("Steam API: la key guardada no tiene el formato esperado.");
            return std::nullopt;
        }

        Logger::info("Steam API: iniciando consulta de juegos owned.");

        const std::wstring steamIdWide(steamId.begin(), steamId.end());
        const std::wstring ruta =
            L"/IPlayerService/GetOwnedGames/v1/?key=" + apiKey +
            L"&steamid=" + steamIdWide +
            L"&format=json&include_appinfo=true&include_played_free_games=true";

        return solicitarSteam(L"api.steampowered.com", ruta);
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
                Logger::error("Steam API: el JSON no contiene el objeto 'response'.");
                return juegos;
            }

            const auto response = raiz.GetNamedObject(L"response");
            if (!response.HasKey(L"games"))
            {
                if (response.HasKey(L"game_count"))
                {
                    const auto gameCount = response.GetNamedValue(L"game_count");
                    if (gameCount.ValueType() ==
                        winrt::Windows::Data::Json::JsonValueType::Number)
                    {
                        Logger::info(
                            "Steam API: game_count=" +
                            std::to_string(static_cast<int>(gameCount.GetNumber())) +
                            "; la API no incluyó la lista 'games'."
                        );
                    }
                }
                else
                {
                    Logger::error("Steam API: la respuesta no contiene 'games' ni 'game_count'.");
                }
                return juegos;
            }

            const auto juegosJson = response.GetNamedArray(L"games");
            if (response.HasKey(L"game_count"))
            {
                const auto gameCount = response.GetNamedValue(L"game_count");
                if (gameCount.ValueType() ==
                    winrt::Windows::Data::Json::JsonValueType::Number)
                {
                    Logger::info(
                        "Steam API: game_count=" +
                        std::to_string(static_cast<int>(gameCount.GetNumber())) +
                        "; entradas JSON=" + std::to_string(juegosJson.Size()) + "."
                    );
                }
            }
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
            Logger::error("Steam API: no se pudo interpretar el JSON de juegos.");
            return {};
        }

        Logger::info(
            "Steam API: juegos owned mapeados: " +
            std::to_string(juegos.size()) + "."
        );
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
        Logger::info("Steam local: no se encontró la instalación de Steam.");
        return juegos;
    }

    Logger::info("Steam local: instalación detectada; leyendo manifiestos de bibliotecas.");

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
    std::size_t manifiestosEncontrados = 0;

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

            ++manifiestosEncontrados;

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
            if (const auto size = obtenerClaveVdf(*contenido, "SizeOnDisk"))
            {
                std::uint64_t bytes = 0;
                const auto end = size->data() + size->size();
                const auto parsed = std::from_chars(size->data(), end, bytes);
                constexpr std::uint64_t mb = 1024 * 1024;
                if (parsed.ec == std::errc{} && parsed.ptr == end && bytes <= INT32_MAX * mb)
                {
                    juego.sizeMb = static_cast<std::int32_t>((bytes + mb - 1) / mb);
                }
            }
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

    Logger::info(
        "Steam local: manifiestos encontrados=" +
        std::to_string(manifiestosEncontrados) + ", juegos instalados=" +
        std::to_string(juegos.size()) + "."
    );

    return juegos;
}

std::vector<JuegoLocal> SteamGameProvider::obtenerJuegosOwned() const
{
    const auto apiKey = ApiKeyReader::leerApiKey(L"Steam");
    if (!apiKey || apiKey->empty())
    {
        Logger::info("Steam API: no hay una key guardada; se omite la consulta owned.");
        return {};
    }
    Logger::info(
        "Steam API: key encontrada (" + std::to_string(apiKey->size()) +
        " caracteres); contenido oculto."
    );

    const auto steamId = obtenerSteamIdMasReciente();
    if (!steamId)
    {
        Logger::error(
            "Steam API: no se encontró un SteamID64 reciente en "
            "config\\loginusers.vdf."
        );
        return {};
    }

    Logger::info(
        "Steam API: SteamID64 encontrado (termina en " +
        steamId->substr(steamId->size() - 4) + "); consultando GetOwnedGames."
    );
    const auto respuesta = solicitarJuegosOwned(*apiKey, *steamId);
    if (!respuesta)
    {
        Logger::error("Steam API: la consulta GetOwnedGames no devolvió una respuesta válida.");
        return {};
    }

    const auto juegosOwned = mapearJuegosOwnedJson(*respuesta);
    if (juegosOwned.empty())
    {
        Logger::info(
            "Steam API: la respuesta no contiene juegos owned visibles "
            "o la biblioteca está vacía."
        );
    }
    return juegosOwned;
}

std::vector<JuegoLocal> SteamGameProvider::obtenerJuegos() const
{
    std::vector<JuegoLocal> juegos = obtenerJuegosDescargados();
    const std::size_t cantidadInstalados = juegos.size();
    std::unordered_map<std::string, std::size_t> indicesPorAppId;

    for (std::size_t indice = 0; indice < juegos.size(); ++indice)
    {
        juegos[indice].instalado = true;
        indicesPorAppId.emplace(juegos[indice].id, indice);
    }

    const auto juegosOwned = obtenerJuegosOwned();
    for (JuegoLocal juegoOwned : juegosOwned)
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

    Logger::info(
        "Steam: instalados locales=" + std::to_string(cantidadInstalados) +
        ", owned API=" + std::to_string(juegosOwned.size()) +
        ", total combinado=" + std::to_string(juegos.size()) + "."
    );

    return juegos;
}

namespace
{
    // La tienda publica texto HTML, no un tamaño de descarga en bytes.
    int espacioTiendaMb(const std::string& html)
    {
        static const std::regex etiquetas("<[^>]*>|&nbsp;|&#160;", std::regex::icase);
        static const std::regex almacenamiento(
            R"(\b(?:Storage|Hard Disk Space|Hard Drive|Hard Disk)\s*:\s*([0-9]+(?:\.[0-9]+)?)\s*(MB|GB|TB)\b)",
            std::regex::icase);
        const auto texto = std::regex_replace(html, etiquetas, " ");
        std::smatch campo;
        if (!std::regex_search(texto, campo, almacenamiento)) return 0;
        const auto unidad = campo[2].str();
        const double factor = !_stricmp(unidad.c_str(), "GB") ? 1000.0 :
            !_stricmp(unidad.c_str(), "TB") ? 1000000.0 : 1.0;
        const auto mb = std::ceil(std::stod(campo[1].str()) * factor);
        return mb > 0 && mb <= INT32_MAX ? static_cast<int>(mb) : 0;
    }

    int consultarTienda(const std::wstring& id)
    {
        const auto respuesta = solicitarSteam(L"store.steampowered.com",
            L"/api/appdetails?appids=" + id + L"&l=english");
        if (!respuesta) return -1;
        WinrtApartmentScope apartment;
        const auto json = winrt::Windows::Data::Json::JsonObject::Parse(winrt::to_hstring(*respuesta));
        const auto app = json.GetNamedObject(id);
        if (!app.GetNamedBoolean(L"success", false)) return 0;
        const auto data = app.GetNamedObject(L"data");
        if (!data.HasKey(L"pc_requirements")) return 0;
        const auto value = data.GetNamedValue(L"pc_requirements");
        if (value.ValueType() != winrt::Windows::Data::Json::JsonValueType::Object) return 0;
        const auto pc = value.GetObject();
        for (auto key : {L"minimum", L"recommended"})
        {
            const int mb = espacioTiendaMb(winrt::to_string(pc.GetNamedString(key, L"")));
            if (mb) return mb;
        }
        return 0;
    }
}

extern "C" __declspec(dllexport) int __cdecl obtenerEspacioTiendaMb(
    const wchar_t* origen, const wchar_t* appId) noexcept
{
    try
    {
        if (!origen || wcscmp(origen, L"steam") || !appId) return 0;
        const std::wstring id(appId);
        if (id.empty() || id.size() > 10 || id.find_first_not_of(L"0123456789") != std::wstring::npos)
            return 0;

        // Una consulta por juego y sesión. Pausar tras un fallo de red o límite HTTP.
        using Clock = std::chrono::steady_clock;
        static std::mutex mutex;
        static std::unordered_map<std::wstring, int> cache;
        static Clock::time_point reintentar;
        std::lock_guard<std::mutex> lock(mutex);
        if (auto it = cache.find(id); it != cache.end()) return it->second;
        if (Clock::now() < reintentar) return 0;
        const auto mb = consultarTienda(id);
        if (mb < 0)
        {
            reintentar = Clock::now() + std::chrono::minutes(1);
            return 0;
        }
        cache.emplace(id, mb);
        return mb;
    }
    catch (...) { return 0; }
}