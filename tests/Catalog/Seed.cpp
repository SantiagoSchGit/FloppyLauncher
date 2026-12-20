#include "Services/GameSyncService.hpp"
#include "Repositories/SQLiteGameRepository.hpp"
#include "CatalogSyncCodes.hpp"
#include <stdexcept>

struct FakeProvider final : IGameCatalogProvider
{
    std::string origen() const override { return "steam"; }
    bool estaDisponible() const override { return true; }
    ResultadoConsulta consultarInstalados() const override
    {
        return {EstadoConsulta::Exito, {}, {{"1","Portal"}, {"2","Día 100%_O'Brien"}}};
    }
    ResultadoConsulta consultarBiblioteca() const override
    {
        return {EstadoConsulta::Exito, "A", {{"1","Portal"}, {"3","Portal 2"}}};
    }
};

struct UnavailableSteam final : IGameCatalogProvider
{
    std::string origen() const override { return "steam"; }
    bool estaDisponible() const override { return true; }
    ResultadoConsulta consultarInstalados() const override { return {EstadoConsulta::Parcial}; }
    ResultadoConsulta consultarBiblioteca() const override { throw std::runtime_error("offline"); }
};

struct EmptyStore final : IGameCatalogProvider
{
    std::string origen() const override { return "microsoft_store"; }
    bool estaDisponible() const override { return true; }
    ResultadoConsulta consultarInstalados() const override { return {EstadoConsulta::Exito}; }
};

int wmain(int argc, wchar_t** argv)
{
    if (argc != 2 || std::filesystem::exists(argv[1])) return 1;
    for (int i = 0; i < 2; ++i)
    {
        std::vector<std::unique_ptr<IGameCatalogProvider>> providers;
        providers.push_back(std::make_unique<FakeProvider>());
        GameSyncService service(std::move(providers), std::make_unique<SQLiteGameRepository>(argv[1]));
        if (service.sincronizar() != SincronizacionExitosa) return 2;
    }
    SQLiteGameRepository repo(argv[1]);
    repo.reconciliarBiblioteca("steam", "B", {{"4","Other account"}}, true);
    repo.registrarSincronizacion("steam","B","library",EstadoConsulta::Exito,false);
    repo.registrarSincronizacion("steam","A","library",EstadoConsulta::Fallo,true);
    repo.reconciliarInstalados("steam", "", {}, false);
    repo.reconciliarInstalados("epic", "", {{"1","Hades"}}, true);
    repo.reconciliarBiblioteca("epic", "", {{"1","Hades"}}, true);
    repo.reconciliarInstalados("epic", "", {}, true);
    repo.actualizarEspacioTienda("epic","1",777);
    repo.reconciliarInstalados("microsoft_store", "", {{"1","Game","microsoft_store","Family","App"}}, true);

    std::vector<std::unique_ptr<IGameCatalogProvider>> providers;
    providers.push_back(std::make_unique<UnavailableSteam>());
    providers.push_back(std::make_unique<EmptyStore>());
    GameSyncService service(std::move(providers), std::make_unique<SQLiteGameRepository>(argv[1]));
    if (service.sincronizar() != SincronizacionParcial) return 4;
    repo.reconciliarInstalados("microsoft_store", "", {{"1","Game","microsoft_store","Family","App"}}, true);

    SQLiteDatabase db(argv[1]);
    {
        SQLiteTransaction rollback(db.handle());
        SQLiteStatement drop(db.handle(),"DELETE FROM games");
        drop.step();
    }
    return db.versionUsuario() == 1 ? 0 : 3;
}
