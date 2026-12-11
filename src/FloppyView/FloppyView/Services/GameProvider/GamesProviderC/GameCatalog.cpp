#include "GameCatalog.hpp"

#include <algorithm>

#include "MicrosoftStoreGameProvider.hpp"
#include "SteamGameProvider.hpp"

namespace
{
    struct JuegosNativos
    {
        std::vector<std::wstring> nombres;
        std::vector<std::wstring> origenes;
        std::vector<JuegoLocalNative> juegos;
    };

    std::vector<JuegoLocal> obtenerJuegosCatalogados()
    {
        static const GameCatalog catalogo;
        return catalogo.obtenerJuegos();
    }
}

GameCatalog::GameCatalog()
{
    proveedores_.push_back(
        std::make_unique<SteamGameProvider>()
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
    return static_cast<int>(obtenerJuegosCatalogados().size());
}

extern "C" __declspec(dllexport) int copiarJuegos(JuegoLocalNative* destino, int capacidad)
{
    if (destino == nullptr || capacidad <= 0)
    {
        return 0;
    }

    const auto juegos = obtenerJuegosCatalogados();
    const int cantidad = (std::min)(capacidad, static_cast<int>(juegos.size()));
    thread_local JuegosNativos datos;
    datos.nombres.clear();
    datos.origenes.clear();
    datos.juegos.clear();
    datos.nombres.reserve(cantidad);
    datos.origenes.reserve(cantidad);
    datos.juegos.reserve(cantidad);

    for (int i = 0; i < cantidad; ++i)
    {
        datos.nombres.push_back(std::wstring(juegos[i].nombre.begin(), juegos[i].nombre.end()));
        datos.origenes.push_back(std::wstring(juegos[i].origen.begin(), juegos[i].origen.end()));
    }

    for (int i = 0; i < cantidad; ++i)
    {
        datos.juegos.push_back({i, datos.nombres[i].c_str(), datos.origenes[i].c_str()});
    }

    std::copy_n(datos.juegos.begin(), cantidad, destino);
    return cantidad;
}

