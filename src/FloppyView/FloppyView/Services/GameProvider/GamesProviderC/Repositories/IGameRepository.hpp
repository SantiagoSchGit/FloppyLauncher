#pragma once

#include "../CatalogResult.hpp"

#include <string>
#include <vector>

class IGameRepository
{
public:
    virtual ~IGameRepository() = default;

    // marcaAusentes solo cuando la consulta de instalaciones está completa.
    virtual void reconciliarInstalados(
        const std::string& plataforma,
        const std::string& cuenta,
        const std::vector<JuegoLocal>& juegos,
        bool marcaAusentes) = 0;

    // bibliotecaCompleta retira la propiedad de los juegos que ya no aparecen.
    virtual void reconciliarBiblioteca(
        const std::string& plataforma,
        const std::string& cuenta,
        const std::vector<JuegoLocal>& juegos,
        bool bibliotecaCompleta) = 0;

    virtual void actualizarEspacioTienda(
        const std::string& plataforma,
        const std::string& id,
        int storeSizeMb) = 0;

    virtual void registrarSincronizacion(
        const std::string& plataforma,
        const std::string& cuenta,
        const std::string& fuente,
        EstadoConsulta estado,
        bool vacia) = 0;
};
