#include "SQLiteDatabase.hpp"

#include "Migrations/MigrationV1.hpp"
#include "Migrations/MigrationV3.hpp"

#include <cstdlib>
#include <utility>

#include <windows.h>
#include <knownfolders.h>
#include <shlobj.h>

namespace
{
    void ejecutar(sqlite3* db, const char* sql)
    {
        char* error = nullptr;
        if (sqlite3_exec(db, sql, nullptr, nullptr, &error) != SQLITE_OK)
        {
            const std::string mensaje = error ? error : "Error de SQLite";
            sqlite3_free(error);
            throw SqliteException(mensaje);
        }
    }
}

SqliteException::SqliteException(const std::string& mensaje)
    : std::runtime_error(mensaje)
{
}

SQLiteStatement::SQLiteStatement(sqlite3* db, const char* sql)
    : db_(db)
{
    if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK)
    {
        throw SqliteException(sqlite3_errmsg(db));
    }
}

SQLiteStatement::~SQLiteStatement()
{
    sqlite3_finalize(stmt_);
}

void SQLiteStatement::comprobar(int codigo) const
{
    if (codigo != SQLITE_OK)
    {
        throw SqliteException(sqlite3_errmsg(db_));
    }
}

void SQLiteStatement::bindInt(int indice, int valor)
{
    comprobar(sqlite3_bind_int(stmt_, indice, valor));
}

void SQLiteStatement::bindInt64(int indice, long long valor)
{
    comprobar(sqlite3_bind_int64(stmt_, indice, valor));
}

void SQLiteStatement::bindText(int indice, const std::string& valor)
{
    comprobar(sqlite3_bind_text(
        stmt_, indice, valor.data(), static_cast<int>(valor.size()), SQLITE_TRANSIENT));
}

void SQLiteStatement::bindNull(int indice)
{
    comprobar(sqlite3_bind_null(stmt_, indice));
}

bool SQLiteStatement::step()
{
    const int codigo = sqlite3_step(stmt_);
    if (codigo == SQLITE_ROW)
    {
        return true;
    }

    if (codigo == SQLITE_DONE)
    {
        return false;
    }

    throw SqliteException(sqlite3_errmsg(db_));
}

void SQLiteStatement::reset()
{
    comprobar(sqlite3_reset(stmt_));
    comprobar(sqlite3_clear_bindings(stmt_));
}

bool SQLiteStatement::columnNull(int indice) const
{
    return sqlite3_column_type(stmt_, indice) == SQLITE_NULL;
}

int SQLiteStatement::columnInt(int indice) const
{
    return sqlite3_column_int(stmt_, indice);
}

long long SQLiteStatement::columnInt64(int indice) const
{
    return sqlite3_column_int64(stmt_, indice);
}

std::string SQLiteStatement::columnText(int indice) const
{
    if (columnNull(indice))
    {
        return {};
    }

    const auto* texto = sqlite3_column_text(stmt_, indice);
    return texto ? reinterpret_cast<const char*>(texto) : std::string{};
}

SQLiteTransaction::SQLiteTransaction(sqlite3* db)
    : db_(db)
{
    ejecutar(db_, "BEGIN IMMEDIATE");
}

SQLiteTransaction::~SQLiteTransaction()
{
    if (!committed_ && db_ != nullptr)
    {
        sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, nullptr);
    }
}

void SQLiteTransaction::commit()
{
    ejecutar(db_, "COMMIT");
    committed_ = true;
}

std::filesystem::path SQLiteDatabase::rutaCatalogo()
{
    wchar_t* entorno = nullptr;
    if (_wdupenv_s(&entorno, nullptr, L"FLOPPY_CATALOG_DB") == 0 && entorno != nullptr)
    {
        std::filesystem::path ruta(entorno);
        std::free(entorno);
        if (!ruta.empty())
        {
            return ruta;
        }
    }

    PWSTR local = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)) ||
        local == nullptr)
    {
        throw SqliteException("No se pudo resolver %LOCALAPPDATA%");
    }

    std::filesystem::path ruta(local);
    CoTaskMemFree(local);
    return ruta / L"FloppyLauncher" / L"catalog.db";
}

SQLiteDatabase::SQLiteDatabase(const std::filesystem::path& ruta)
{
    std::error_code error;
    const auto directorio = ruta.parent_path();
    if (!directorio.empty())
    {
        std::filesystem::create_directories(directorio, error);
        if (error)
        {
            throw SqliteException("No se pudo crear el directorio del catálogo");
        }
    }

    if (sqlite3_open16(ruta.c_str(), &db_) != SQLITE_OK)
    {
        const std::string mensaje = db_ ? sqlite3_errmsg(db_) : "No se pudo abrir el catálogo";
        sqlite3_close(db_);
        db_ = nullptr;
        throw SqliteException(mensaje);
    }

    try
    {
        ejecutar(db_, "PRAGMA busy_timeout = 5000");
        ejecutar(db_, "PRAGMA foreign_keys = ON");
        ejecutar(db_, "PRAGMA journal_mode = WAL");
        ejecutar(db_, "PRAGMA synchronous = NORMAL");
    }
    catch (...)
    {
        sqlite3_close(db_);
        throw;
    }
}

SQLiteDatabase::~SQLiteDatabase()
{
    sqlite3_close(db_);
}

sqlite3* SQLiteDatabase::handle() const
{
    return db_;
}

int SQLiteDatabase::versionUsuario() const
{
    SQLiteStatement consulta(db_, "PRAGMA user_version");
    if (!consulta.step())
    {
        throw SqliteException("SQLite no devolvió user_version");
    }

    return consulta.columnInt(0);
}

void SQLiteDatabase::migrar()
{
    constexpr int versionActual = 3;
    if (versionUsuario() == versionActual) return;

    SQLiteTransaction transaccion(db_);
    const int version = versionUsuario();
    if (version > versionActual) throw SqliteException("Esquema de catálogo incompatible");
    if (version < 1) ejecutar(db_, MigracionEsquemaV1);
    if (version < 3) ejecutar(db_, MigracionEsquemaV3);
    ejecutar(db_, "PRAGMA user_version = 3");
    transaccion.commit();
}
