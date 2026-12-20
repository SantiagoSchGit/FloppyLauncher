#pragma once

#include "../Database/SQLiteDatabase.hpp"
#include "IGameRepository.hpp"

class SQLiteGameRepository final : public IGameRepository
{
public:
    explicit SQLiteGameRepository(std::filesystem::path ruta = {});

    void reconciliarInstalados(
        const std::string& plataforma,
        const std::string& cuenta,
        const std::vector<JuegoLocal>& juegos,
        bool marcaAusentes) override;

    void reconciliarBiblioteca(
        const std::string& plataforma,
        const std::string& cuenta,
        const std::vector<JuegoLocal>& juegos,
        bool bibliotecaCompleta) override;

    void actualizarEspacioTienda(
        const std::string& plataforma,
        const std::string& id,
        int storeSizeMb) override;

    void registrarSincronizacion(
        const std::string& plataforma,
        const std::string& cuenta,
        const std::string& fuente,
        EstadoConsulta estado,
        bool vacia) override;

private:
    SQLiteDatabase base_;
};
