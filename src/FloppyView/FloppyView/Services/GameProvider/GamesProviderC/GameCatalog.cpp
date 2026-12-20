#include "GameCatalog.hpp"

#include <algorithm>
#include <windows.h>

#include "EpicGameProvider.hpp"
#include "MicrosoftStoreGameProvider.hpp"
#include "SteamGameProvider.hpp"

namespace
{
    thread_local std::vector<JuegoLocal> captura;

    struct JuegosNativos
    {
        std::vector<std::wstring> ids;
        std::vector<std::wstring> nombres;
        std::vector<std::wstring> origenes;
        std::vector<std::wstring> familias;
        std::vector<std::wstring> aplicaciones;
        std::vector<JuegoLocalNative> juegos;
    };

    std::wstring convertirUtf8AWide(const std::string& valor)
    {
        if (valor.empty())
        {
            return {};
        }

        const int longitud = MultiByteToWideChar(
            CP_UTF8, 0, valor.c_str(), -1, nullptr, 0);
        if (longitud <= 1)
        {
            return {};
        }

        std::wstring resultado(static_cast<std::size_t>(longitud), L'\0');
        MultiByteToWideChar(
            CP_UTF8, 0, valor.c_str(), -1, resultado.data(), longitud);
        resultado.resize(static_cast<std::size_t>(longitud - 1));
        return resultado;
    }

    const GameCatalog& catalogoActual()
    {
        static const GameCatalog catalogo;
        return catalogo;
    }
}

GameCatalog::GameCatalog()
{
    proveedores_.push_back(
        std::make_unique<SteamGameProvider>()
    );

    proveedores_.push_back(
        std::make_unique<EpicGameProvider>()
    );

    proveedores_.push_back(
        std::make_unique<MicrosoftStoreGameProvider>()
    );
}

std::vector<JuegoLocal> GameCatalog::obtenerJuegos() const
{
    std::vector<JuegoLocal> juegos;

    for (const auto& proveedor : proveedores_)
    {
        if (!proveedor->estaDisponible())
        {
            continue;
        }

        const auto encontrados = proveedor->obtenerJuegos();

        juegos.insert(
            juegos.end(),
            encontrados.begin(),
            encontrados.end()
        );
    }

    return juegos;
}

extern "C" __declspec(dllexport) int obtenerCantidadJuegos()
{
    try
    {
        captura = catalogoActual().obtenerJuegos();
        return static_cast<int>(captura.size());
    }
    catch (...) { captura.clear(); return 0; }
}

extern "C" __declspec(dllexport) int copiarJuegos(JuegoLocalNative* destino, int capacidad)
{
    if (destino == nullptr || capacidad <= 0)
    {
        return 0;
    }

    // Conteo y copia se ejecutan en el mismo hilo de la llamada administrada.
    const auto juegos = std::move(captura);
    const int cantidad = (std::min)(capacidad, static_cast<int>(juegos.size()));
    thread_local JuegosNativos datos;
    datos.ids.clear();
    datos.nombres.clear();
    datos.origenes.clear();
    datos.familias.clear();
    datos.aplicaciones.clear();
    datos.juegos.clear();
    datos.ids.reserve(cantidad);
    datos.nombres.reserve(cantidad);
    datos.origenes.reserve(cantidad);
    datos.familias.reserve(cantidad);
    datos.aplicaciones.reserve(cantidad);
    datos.juegos.reserve(cantidad);

    for (int i = 0; i < cantidad; ++i)
    {
        datos.ids.push_back(convertirUtf8AWide(juegos[i].id));
        datos.nombres.push_back(convertirUtf8AWide(juegos[i].nombre));
        datos.origenes.push_back(convertirUtf8AWide(juegos[i].origen));
        datos.familias.push_back(convertirUtf8AWide(juegos[i].microsoftPackageFamilyName));
        datos.aplicaciones.push_back(convertirUtf8AWide(juegos[i].microsoftApplicationId));
    }

    for (int i = 0; i < cantidad; ++i)
    {
        datos.juegos.push_back({
            datos.ids[i].c_str(),
            datos.nombres[i].c_str(),
            datos.origenes[i].c_str(),
            datos.familias[i].c_str(),
                datos.aplicaciones[i].c_str(),
                juegos[i].instalado ? 1 : 0,
                juegos[i].sizeMb
        });
    }

    std::copy_n(datos.juegos.begin(), cantidad, destino);
    return cantidad;
}


int GameCatalog::espacioTiendaMb(const std::wstring& origen, const std::wstring& id) const
{
    for (const auto& proveedor : proveedores_)
        if (convertirUtf8AWide(proveedor->origen()) == origen) return proveedor->espacioTiendaMb(id);
    return 0;
}

extern "C" __declspec(dllexport) int __cdecl obtenerEspacioTiendaMb(
    const wchar_t* origen, const wchar_t* appId) noexcept
{
    try
    {
        if (!origen || !appId || !*appId) return 0;
        return catalogoActual().espacioTiendaMb(origen, appId);
    }
    catch (...) { return 0; }
}