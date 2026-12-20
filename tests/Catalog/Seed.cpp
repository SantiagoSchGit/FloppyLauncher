#include "Services/GameSyncService.hpp"
#include "Repositories/SQLiteGameRepository.hpp"
#include "CatalogSyncCodes.hpp"
#include "Database/Migrations/MigrationV1.hpp"
#include "Database/Migrations/MigrationV2.hpp"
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
    if (argc != 4 || std::filesystem::exists(argv[1])) return 1;
    for (int i = 2; i <= 3; ++i)
    {
        if (std::filesystem::exists(argv[i])) return 1;
        SQLiteDatabase legacy(argv[i]);
        if (sqlite3_exec(legacy.handle(), MigracionEsquemaV1, nullptr, nullptr, nullptr) != SQLITE_OK) return 5;
        if (sqlite3_exec(legacy.handle(), R"SQL(
            PRAGMA user_version=1;
            INSERT INTO games(platform,account_id,game_id,name,normalized_name,owned,updated_at)
                VALUES('legacy','A','7','Anterior','anterior',TRUE,123);
            INSERT INTO sync_state VALUES('legacy','A','library',123,124,'success');
            INSERT INTO active_accounts VALUES('legacy','A');
        )SQL", nullptr, nullptr, nullptr) != SQLITE_OK) return 6;
        if (i == 3)
        {
            if (sqlite3_exec(legacy.handle(), MigracionEsquemaV2, nullptr, nullptr, nullptr) != SQLITE_OK) return 9;
            if (sqlite3_exec(legacy.handle(), "PRAGMA user_version=2; UPDATE platforms SET display_name='Anterior V2' WHERE id='legacy'", nullptr, nullptr, nullptr) != SQLITE_OK) return 10;
        }
        legacy.migrar();
        legacy.migrar();
        if (legacy.versionUsuario() != 3) return 7;
        SQLiteStatement fk(legacy.handle(), "PRAGMA foreign_key_check");
        if (fk.step()) return 8;
    }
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
    repo.actualizarEspacioTienda("EPIC","1",777);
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
    return db.versionUsuario() == 3 ? 0 : 3;
}
