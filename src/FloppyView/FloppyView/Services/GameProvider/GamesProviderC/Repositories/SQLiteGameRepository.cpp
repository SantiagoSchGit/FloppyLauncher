#include "SQLiteGameRepository.hpp"
#include "../Database/TextNormalize.hpp"
#include "../Database/Utf8.hpp"
#include <ctime>

namespace
{
    long long ahora() { return std::time(nullptr); }

    int resolverPlataforma(sqlite3* db, const std::string& codigo)
    {
        SQLiteStatement consulta(db, "SELECT id FROM platforms WHERE code=?");
        consulta.bindText(1, codigo);
        if (!consulta.step()) throw SqliteException("Plataforma sin registrar: " + codigo);
        return consulta.columnInt(0);
    }

    // Las instalaciones pertenecen al equipo. La propiedad pertenece a la cuenta.
    void reconciliar(sqlite3* db, const std::string& plataforma, const std::string& cuenta,
        const std::vector<JuegoLocal>& juegos, bool completa, bool local)
    {
        SQLiteTransaction tx(db);
        const int plataformaId = resolverPlataforma(db, plataforma);
        SQLiteStatement crear(db, "CREATE TEMP TABLE sync_seen(game_id TEXT PRIMARY KEY)");
        crear.step();
        SQLiteStatement visto(db, "INSERT OR IGNORE INTO sync_seen VALUES (?)");
        SQLiteStatement guardar(db, R"SQL(
            INSERT INTO games(platform_id, account_id, game_id, name, normalized_name,
                installed, owned, install_path, image_path, installed_size_mb,
                microsoft_package_family_name, microsoft_application_id, updated_at)
            VALUES (?, ?, ?, ?, ?, ?, ?, NULLIF(?,''), NULLIF(?,''), ?,
                    NULLIF(?,''), NULLIF(?,''), ?)
            ON CONFLICT(platform_id,account_id,game_id) DO UPDATE SET
                name = CASE WHEN excluded.installed OR NOT games.installed
                       THEN excluded.name ELSE games.name END,
                normalized_name = CASE WHEN excluded.installed OR NOT games.installed
                       THEN excluded.normalized_name ELSE games.normalized_name END,
                installed = MAX(games.installed, excluded.installed),
                owned = COALESCE(excluded.owned, games.owned),
                install_path = COALESCE(excluded.install_path,games.install_path),
                image_path = COALESCE(excluded.image_path,games.image_path),
                installed_size_mb = COALESCE(excluded.installed_size_mb,games.installed_size_mb),
                microsoft_package_family_name = COALESCE(excluded.microsoft_package_family_name,games.microsoft_package_family_name),
                microsoft_application_id = COALESCE(excluded.microsoft_application_id,games.microsoft_application_id),
                updated_at = excluded.updated_at
        )SQL");
        const auto marca = ahora();
        for (const auto& juego : juegos)
        {
            if (juego.id.empty() || juego.nombre.empty()) { completa = false; continue; }
            visto.reset();
            visto.bindText(1, juego.id);
            visto.step();
            guardar.reset();
            guardar.bindInt(1, plataformaId);
            guardar.bindText(2, cuenta);
            guardar.bindText(3, juego.id);
            guardar.bindText(4, juego.nombre);
            guardar.bindText(5, normalizarNombre(juego.nombre));
            guardar.bindInt(6, local);
            if (local) guardar.bindNull(7); else guardar.bindInt(7, 1);
            guardar.bindText(8, pathToUtf8(juego.rutaInstalacion));
            guardar.bindText(9, pathToUtf8(juego.rutaImagen));
            if (juego.sizeMb > 0) guardar.bindInt(10, juego.sizeMb); else guardar.bindNull(10);
            guardar.bindText(11, juego.microsoftPackageFamilyName);
            guardar.bindText(12, juego.microsoftApplicationId);
            guardar.bindInt64(13, marca);
            guardar.step();
        }
        if (completa)
        {
            SQLiteStatement retirar(db, local ?
                "UPDATE games SET installed=0, install_path=NULL, installed_size_mb=NULL, updated_at=? "
                "WHERE platform_id=? AND account_id=? AND installed=1 AND game_id NOT IN (SELECT game_id FROM sync_seen)" :
                "UPDATE games SET owned=0, updated_at=? WHERE platform_id=? AND account_id=? "
                "AND owned=1 AND game_id NOT IN (SELECT game_id FROM sync_seen)");
            retirar.bindInt64(1, marca);
            retirar.bindInt(2, plataformaId);
            retirar.bindText(3, cuenta);
            retirar.step();
            SQLiteStatement limpiar(db, "DELETE FROM games WHERE platform_id=? AND account_id=? "
                "AND installed=0 AND COALESCE(owned,0)=0");
            limpiar.bindInt(1, plataformaId);
            limpiar.bindText(2, cuenta);
            limpiar.step();
        }
        SQLiteStatement borrar(db, "DROP TABLE sync_seen");
        borrar.step();
        tx.commit();
    }
}

SQLiteGameRepository::SQLiteGameRepository(std::filesystem::path ruta)
    : base_(ruta.empty() ? SQLiteDatabase::rutaCatalogo() : std::move(ruta))
{
    base_.migrar();
}

void SQLiteGameRepository::reconciliarInstalados(
    const std::string& plataforma,
    const std::string& cuenta,
    const std::vector<JuegoLocal>& juegos,
    bool marcaAusentes)
{
    reconciliar(base_.handle(), plataforma, cuenta, juegos, marcaAusentes, true);
}

void SQLiteGameRepository::reconciliarBiblioteca(const std::string& plataforma,
    const std::string& cuenta, const std::vector<JuegoLocal>& juegos, bool completa)
{
    reconciliar(base_.handle(), plataforma, cuenta, juegos, completa, false);
}

void SQLiteGameRepository::actualizarEspacioTienda(
    const std::string& plataforma,
    const std::string& id,
    int storeSizeMb)
{
    if (storeSizeMb <= 0 || id.empty())
    {
        return;
    }

    SQLiteTransaction transaccion(base_.handle());
    const int plataformaId = resolverPlataforma(base_.handle(), plataforma);
    SQLiteStatement actualizar(base_.handle(), R"SQL(
        UPDATE games
        SET store_size_mb = ?, updated_at = ?
        WHERE platform_id = ? AND game_id = ?
    )SQL");
    actualizar.bindInt(1, storeSizeMb);
    actualizar.bindInt64(2, ahora());
    actualizar.bindInt(3, plataformaId);
    actualizar.bindText(4, id);
    actualizar.step();
    transaccion.commit();
}

void SQLiteGameRepository::registrarSincronizacion(
    const std::string& plataforma,
    const std::string& cuenta,
    const std::string& fuente,
    EstadoConsulta estado,
    bool vacia)
{
    const char* status = "failed";
    const bool exitosa = estado == EstadoConsulta::Exito;
    if (exitosa)
    {
        status = vacia ? "empty" : "success";
    }
    else if (estado == EstadoConsulta::Parcial)
    {
        status = "partial";
    }
    else if (estado == EstadoConsulta::NoDisponible)
    {
        status = "unavailable";
    }

    SQLiteTransaction transaccion(base_.handle());
    const int plataformaId = resolverPlataforma(base_.handle(), plataforma);
    SQLiteStatement upsert(base_.handle(), R"SQL(
        INSERT INTO sync_state (
            platform_id, account_id, source, last_success_at, last_attempt_at, last_status)
        VALUES (?, ?, ?, ?, ?, ?)
        ON CONFLICT(platform_id, account_id, source) DO UPDATE SET
            last_attempt_at = excluded.last_attempt_at,
            last_status = excluded.last_status,
            last_success_at = COALESCE(excluded.last_success_at, sync_state.last_success_at)
    )SQL");
    const long long marca = ahora();
    upsert.bindInt(1, plataformaId);
    upsert.bindText(2, cuenta);
    upsert.bindText(3, fuente);
    if (exitosa)
    {
        upsert.bindInt64(4, marca);
    }
    else
    {
        upsert.bindNull(4);
    }

    upsert.bindInt64(5, marca);
    upsert.bindText(6, status);
    upsert.step();
    if (fuente == "library" && (exitosa || estado == EstadoConsulta::Parcial || !cuenta.empty()))
    {
        SQLiteStatement activa(base_.handle(),
            "INSERT OR REPLACE INTO active_accounts(platform_id,account_id) VALUES (?,?)");
        activa.bindInt(1, plataformaId);
        activa.bindText(2, cuenta);
        activa.step();
    }
    transaccion.commit();
}
