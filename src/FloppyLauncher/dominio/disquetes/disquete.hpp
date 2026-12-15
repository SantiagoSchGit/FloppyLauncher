#pragma once

#include <string>

#include <optional>

#include "../juego/juego.hpp"

struct Disquete
{
    std::wstring ruta;
    std::string identificador;
    unsigned int versionFloppy = 0;
    Juego juego;
};

class DisqueteReader
{
public:
    std::optional<Disquete> leer(
        const std::wstring& rutaUnidad
    ) const;
};
