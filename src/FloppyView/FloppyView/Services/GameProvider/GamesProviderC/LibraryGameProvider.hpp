#pragma once
#include "IGameCatalogProvider.hpp"
#include <unordered_set>

// Cada plataforma obtiene sus dos fuentes. El catálogo local tiene prioridad por ID.
class LibraryGameProvider : public IGameCatalogProvider
{
public:
    std::vector<JuegoLocal> obtenerJuegos() const final
    {
        std::vector<JuegoLocal> juegos;
        std::unordered_set<std::string> ids;
        auto agregar = [&](std::vector<JuegoLocal> origen, bool instalado)
        {
            for (auto& juego : origen)
            {
                if (juego.id.empty() || !ids.insert(juego.id).second) continue;
                juego.instalado = instalado;
                juegos.push_back(std::move(juego));
            }
        };
        agregar(obtenerJuegosDescargados(), true);
        agregar(obtenerJuegosOwned(), false);
        return juegos;
    }

private:
    virtual std::vector<JuegoLocal> obtenerJuegosDescargados() const = 0;
    virtual std::vector<JuegoLocal> obtenerJuegosOwned() const = 0;
};
