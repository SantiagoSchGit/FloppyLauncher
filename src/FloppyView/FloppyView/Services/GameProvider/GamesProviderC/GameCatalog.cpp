#include "GameCatalog.hpp"
#include "CatalogSyncCodes.hpp"
#include "EpicGameProvider.hpp"
#include "MicrosoftStoreGameProvider.hpp"
#include "SteamGameProvider.hpp"
#include "Repositories/SQLiteGameRepository.hpp"
#include "Services/GameSyncService.hpp"
#include "Database/Utf8.hpp"
#include <mutex>

std::vector<std::unique_ptr<IGameCatalogProvider>> GameCatalog::crearProveedores()
{
    std::vector<std::unique_ptr<IGameCatalogProvider>> proveedores;
    proveedores.push_back(std::make_unique<SteamGameProvider>());
    proveedores.push_back(std::make_unique<EpicGameProvider>());
    proveedores.push_back(std::make_unique<MicrosoftStoreGameProvider>());
    return proveedores;
}

extern "C" __declspec(dllexport) int __cdecl sincronizarCatalogo() noexcept
{
    try
    {
        static std::mutex mutex;
        std::unique_lock lock(mutex, std::try_to_lock);
        if (!lock) return SincronizacionEnCurso;
        auto repo = std::make_unique<SQLiteGameRepository>();
        GameSyncService servicio(GameCatalog::crearProveedores(), std::move(repo));
        return servicio.sincronizar();
    }
    catch (const SqliteException&) { return ErrorBaseDeDatos; }
    catch (...) { return ErrorInicializacion; }
}

extern "C" __declspec(dllexport) int __cdecl actualizarEspacioTienda(
    const wchar_t* origen, const wchar_t* appId) noexcept
{
    try
    {
        if (!origen || !appId || !*appId) return 0;
        for (const auto& proveedor : GameCatalog::crearProveedores())
        {
            if (proveedor->origen() != wideToUtf8(origen)) continue;
            const int mb = proveedor->espacioTiendaMb(appId);
            if (mb <= 0) return 0;
            SQLiteGameRepository().actualizarEspacioTienda(proveedor->origen(), wideToUtf8(appId), mb);
            return 1;
        }
    }
    catch (...) { return 0; }
    return 0;
}
