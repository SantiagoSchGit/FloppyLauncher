#include "EpicGameProvider.hpp"


#include <cmath>
#include <mutex>
#include <unordered_map>

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <windows.h>
#include <objbase.h>

#define _SILENCE_EXPERIMENTAL_COROUTINE_DEPRECATION_WARNINGS
#include <winrt/base.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include "../../../Common/Legendary.hpp"

namespace
{
    namespace fs = std::filesystem;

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

    std::vector<fs::path> encontrarDirectoriosManifiestos()
    {
        std::vector<fs::path> directorios;

        for (const wchar_t* variable : { L"PROGRAMDATA", L"LOCALAPPDATA" })
        {
            std::wstring base(32768, L'\0');
            const DWORD longitud = GetEnvironmentVariableW(
                variable,
                base.data(),
                static_cast<DWORD>(base.size())
            );

            if (longitud == 0 || longitud >= base.size())
            {
                continue;
            }

            base.resize(longitud);
            fs::path directorio = fs::path(base);

            if (std::wstring(variable) == L"PROGRAMDATA")
            {
                directorio /= L"Epic";
            }
            else
            {
                directorio /= L"EpicGamesLauncher";
            }

            directorio /= L"Data";
            directorio /= L"Manifests";

            std::error_code error;
            if (fs::is_directory(directorio, error))
            {
                directorios.push_back(std::move(directorio));
            }
        }

        return directorios;
    }

    std::optional<std::string> leerArchivo(const fs::path& ruta)
    {
        std::ifstream archivo(ruta, std::ios::binary);
        if (!archivo)
        {
            return std::nullopt;
        }

        return std::string(
            std::istreambuf_iterator<char>(archivo),
            std::istreambuf_iterator<char>()
        );
    }

    std::string obtenerCadena(
        const winrt::Windows::Data::Json::JsonObject& objeto,
        const wchar_t* clave
    )
    {
        if (!objeto.HasKey(clave))
        {
            return {};
        }

        const auto valor = objeto.GetNamedValue(clave);
        if (valor.ValueType() !=
            winrt::Windows::Data::Json::JsonValueType::String)
        {
            return {};
        }

        return winrt::to_string(valor.GetString());
    }

    bool esInstalacionCompleta(
        const winrt::Windows::Data::Json::JsonObject& objeto
    )
    {
        if (!objeto.HasKey(L"bIsIncompleteInstall"))
        {
            return true;
        }

        const auto valor = objeto.GetNamedValue(L"bIsIncompleteInstall");
        return valor.ValueType() !=
                winrt::Windows::Data::Json::JsonValueType::Boolean ||
            !valor.GetBoolean();
    }

    bool esJuego(const winrt::Windows::Data::Json::JsonObject& objeto)
    {
        if (!objeto.HasKey(L"AppCategories"))
        {
            return true;
        }

        const auto valor = objeto.GetNamedValue(L"AppCategories");
        if (valor.ValueType() !=
            winrt::Windows::Data::Json::JsonValueType::Array)
        {
            return true;
        }

        const auto categorias = valor.GetArray();
        for (std::uint32_t indice = 0; indice < categorias.Size(); ++indice)
        {
            const auto categoria = categorias.GetAt(indice);
            if (categoria.ValueType() ==
                    winrt::Windows::Data::Json::JsonValueType::String &&
                _stricmp(winrt::to_string(categoria.GetString()).c_str(), "games") == 0)
            {
                return true;
            }
        }

        return false;
    }

    std::optional<JuegoLocal> mapearManifiestoEpic(
        const fs::path& rutaManifiesto, bool& completo
    )
    {
        const auto contenido = leerArchivo(rutaManifiesto);
        if (!contenido)
        {
            completo = false;
            return std::nullopt;
        }

        try
        {
            WinrtApartmentScope apartment;
            const auto manifiesto =
                winrt::Windows::Data::Json::JsonObject::Parse(
                    winrt::to_hstring(*contenido)
                );

            if (!esInstalacionCompleta(manifiesto) || !esJuego(manifiesto))
            {
                return std::nullopt;
            }

            const std::string appName = obtenerCadena(manifiesto, L"AppName");
            const std::string nombre = obtenerCadena(manifiesto, L"DisplayName");
            const std::string rutaInstalacion =
                obtenerCadena(manifiesto, L"InstallLocation");

            if (appName.empty() || nombre.empty() || rutaInstalacion.empty())
            {
                completo = false;
                return std::nullopt;
            }

            std::error_code error;
            const fs::path instalacion = fs::u8path(rutaInstalacion);
            if (!fs::is_directory(instalacion, error))
            {
                if (error && error != std::errc::no_such_file_or_directory) completo = false;
                return std::nullopt;
            }

            JuegoLocal juego;
            juego.id = appName;
            juego.nombre = nombre;
            juego.origen = "epic";
            juego.rutaInstalacion = instalacion;
            juego.instalado = true;
            const double bytes = manifiesto.GetNamedNumber(L"InstallSize", 0.0);
            constexpr double mib = 1024.0 * 1024.0;
            if (bytes > 0 && bytes <= INT32_MAX * mib)
            {
                juego.sizeMb = static_cast<std::int32_t>(std::ceil(bytes / mib));
            }
            return juego;
        }
        catch (...)
        {
            completo = false;
            return std::nullopt;
        }
    }
}

namespace
{
    ResultadoConsulta leerLegendary(bool installed)
    {
        std::vector<JuegoLocal> juegos;
        const auto exe = Legendary::configured();
        if (exe.empty()) return {EstadoConsulta::NoDisponible};
        WinrtApartmentScope apartment;
        const auto entries = Legendary::list(exe, installed);
        if (!entries) return {EstadoConsulta::Fallo};
        bool completo = true;
        for (const auto& entry : *entries)
        {
            std::error_code ec;
            if (entry.dlc) continue;
            if (entry.id.empty() || entry.title.empty())
            {
                completo = false;
                continue;
            }
            if (installed && !fs::is_directory(entry.path, ec))
            {
                if (ec && ec != std::errc::no_such_file_or_directory) completo = false;
                continue;
            }
            JuegoLocal juego;
            juego.origen = "epic";
            juego.id = entry.id;
            juego.nombre = entry.title;
            juego.rutaInstalacion = entry.path;
            juego.sizeMb = entry.sizeMb;
            juegos.push_back(std::move(juego));
        }
        return {completo ? EstadoConsulta::Exito : EstadoConsulta::Parcial, {}, std::move(juegos)};
    }
}
std::string EpicGameProvider::origen() const
{
    return "epic";
}

bool EpicGameProvider::estaDisponible() const
{
    return !encontrarDirectoriosManifiestos().empty() || !Legendary::configured().empty();
}

ResultadoConsulta EpicGameProvider::consultarInstalados() const
{
    std::vector<JuegoLocal> juegos;
    std::unordered_set<std::string> appNamesEncontrados;
    bool completo = true;

    try
    {
        for (const fs::path& directorio : encontrarDirectoriosManifiestos())
        {
            std::error_code error;
            for (fs::directory_iterator it(directorio, error), fin;
                 !error && it != fin;
                 it.increment(error))
            {
                if (!it->is_regular_file(error) ||
                    it->path().extension() != L".item")
                {
                    continue;
                }

                auto juego = mapearManifiestoEpic(it->path(), completo);
                if (!juego ||
                    !appNamesEncontrados.insert(juego->id).second)
                {
                    continue;
                }

                juegos.push_back(std::move(*juego));
            }
            if (error) completo = false;
        }
    }
    catch (...)
    {
        completo = false;
        // Si un directorio no se puede enumerar, conserva los juegos leídos.
    }

    auto installed = leerLegendary(true);
    if (installed.estado == EstadoConsulta::Fallo || installed.estado == EstadoConsulta::Parcial) completo = false;
    for (auto& game : installed.juegos)
        if (appNamesEncontrados.insert(game.id).second) juegos.push_back(std::move(game));
    return {completo ? EstadoConsulta::Exito : EstadoConsulta::Parcial, {}, std::move(juegos)};
}

ResultadoConsulta EpicGameProvider::consultarBiblioteca() const
{
    return leerLegendary(false);
}
int EpicGameProvider::espacioTiendaMb(const std::wstring& id) const
{
    if (!Legendary::validId(id)) return 0;
    const auto exe = Legendary::configured();
    if (exe.empty()) return 0;

    // Evitar abrir varias instancias de Legendary a la vez al recorrer el catálogo.

    static std::mutex mutex;
    static std::unordered_map<std::wstring, int> cache;
    std::lock_guard<std::mutex> lock(mutex);
    if (auto it = cache.find(id); it != cache.end()) return it->second;
    WinrtApartmentScope apartment;
    const int mb = Legendary::installSpaceMb(exe, id);
    if (mb > 0) cache.emplace(id, mb);
    return mb;
}
