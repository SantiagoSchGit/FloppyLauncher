#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>

#include "../ThirdParty/SQLite/sqlite3.h"

class SqliteException : public std::runtime_error
{
public:
    explicit SqliteException(const std::string& mensaje);
};

class SQLiteStatement
{
public:
    SQLiteStatement(sqlite3* db, const char* sql);
    ~SQLiteStatement();

    SQLiteStatement(const SQLiteStatement&) = delete;
    SQLiteStatement& operator=(const SQLiteStatement&) = delete;

    void bindInt(int indice, int valor);
    void bindInt64(int indice, long long valor);
    void bindText(int indice, const std::string& valor);
    void bindNull(int indice);
    bool step();
    void reset();
    bool columnNull(int indice) const;
    int columnInt(int indice) const;
    long long columnInt64(int indice) const;
    std::string columnText(int indice) const;

private:
    void comprobar(int codigo) const;

    sqlite3* db_;
    sqlite3_stmt* stmt_ = nullptr;
};

class SQLiteTransaction
{
public:
    explicit SQLiteTransaction(sqlite3* db);
    ~SQLiteTransaction();

    SQLiteTransaction(const SQLiteTransaction&) = delete;
    SQLiteTransaction& operator=(const SQLiteTransaction&) = delete;

    void commit();

private:
    sqlite3* db_;
    bool committed_ = false;
};

class SQLiteDatabase
{
public:
    // FLOPPY_CATALOG_DB permite apuntar las pruebas a un archivo temporal.
    static std::filesystem::path rutaCatalogo();

    explicit SQLiteDatabase(const std::filesystem::path& ruta);
    ~SQLiteDatabase();

    SQLiteDatabase(const SQLiteDatabase&) = delete;
    SQLiteDatabase& operator=(const SQLiteDatabase&) = delete;

    void migrar();
    sqlite3* handle() const;
    int versionUsuario() const;

private:
    sqlite3* db_ = nullptr;
};
