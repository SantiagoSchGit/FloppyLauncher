#include "EpicGameProvider.hpp"

#include <cmath>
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
        const fs::path& rutaManifiesto
    )
    {
        const auto contenido = leerArchivo(rutaManifiesto);
        if (!contenido)
        {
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
                return std::nullopt;
            }

            std::error_code error;
            const fs::path instalacion = fs::u8path(rutaInstalacion);
            if (!fs::is_directory(instalacion, error))
            {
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
            return std::nullopt;
        }
    }
}

std::string EpicGameProvider::origen() const
{
    return "epic";
}

bool EpicGameProvider::estaDisponible() const
{
    return !encontrarDirectoriosManifiestos().empty();
}

std::vector<JuegoLocal> EpicGameProvider::obtenerJuegos() const
{
    std::vector<JuegoLocal> juegos;
    std::unordered_set<std::string> appNamesEncontrados;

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

                auto juego = mapearManifiestoEpic(it->path());
                if (!juego ||
                    !appNamesEncontrados.insert(juego->id).second)
                {
                    continue;
                }

                juegos.push_back(std::move(*juego));
            }
        }
    }
    catch (...)
    {
        // Si un directorio no se puede enumerar, conserva los juegos leídos.
    }

    return juegos;
}
