#include "CatalogoConsola.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

namespace
{
    constexpr std::size_t ANCHO_NUMERO = 3;
    constexpr std::size_t ANCHO_NOMBRE = 32;
    constexpr std::size_t ANCHO_ORIGEN = 18;
    constexpr std::size_t ANCHO_ID = 36;

    std::string recortar(
        const std::string& valor,
        std::size_t ancho
    )
    {
        if (valor.size() <= ancho)
        {
            return valor;
        }

        if (ancho <= 3)
        {
            return valor.substr(0, ancho);
        }

        return valor.substr(0, ancho - 3) + "...";
    }

    std::string crearSeparador()
    {
        return "+" +
            std::string(ANCHO_NUMERO + 2, '-') + "+" +
            std::string(ANCHO_NOMBRE + 2, '-') + "+" +
            std::string(ANCHO_ORIGEN + 2, '-') + "+" +
            std::string(ANCHO_ID + 2, '-') + "+";
    }

    void mostrarFila(const std::vector<std::string>& columnas)
    {
        const std::size_t anchos[] = {
            ANCHO_NUMERO,
            ANCHO_NOMBRE,
            ANCHO_ORIGEN,
            ANCHO_ID
        };

        std::cout << "|";

        for (std::size_t indice = 0;
             indice < columnas.size();
             ++indice)
        {
            std::cout
                << " "
                << std::left
                << std::setw(static_cast<int>(anchos[indice]))
                << recortar(columnas[indice], anchos[indice])
                << " |";
        }

        std::cout << std::endl;
    }
}

void CatalogoConsola::mostrarCatalogo(
    const std::vector<JuegoLocal>& juegos
) const
{
    std::cout
        << "Juegos locales encontrados: "
        << juegos.size()
        << std::endl;

    if (juegos.empty())
    {
        return;
    }

    const std::string separador = crearSeparador();

    std::cout << separador << std::endl;
    mostrarFila({"#", "Nombre", "Origen", "ID"});
    std::cout << separador << std::endl;

    for (std::size_t indice = 0;
         indice < juegos.size();
         ++indice)
    {
        const auto& juego = juegos[indice];

        mostrarFila({
            std::to_string(indice + 1),
            juego.nombre,
            juego.origen,
            juego.id
        });
    }

    std::cout << separador << std::endl;
}

std::optional<std::size_t> CatalogoConsola::obtenerEntrada(
    std::size_t cantidadJuegos
) const
{
    if (cantidadJuegos == 0)
    {
        return std::nullopt;
    }

    std::size_t seleccion = 0;

    std::cout
        << std::endl
        << "Selecciona un juego por numero: ";

    if (!(std::cin >> seleccion) ||
        seleccion == 0 ||
        seleccion > cantidadJuegos)
    {
        std::cout << "Seleccion invalida." << std::endl;
        return std::nullopt;
    }

    // La interfaz trabaja con numeros desde 1. El controller
    // convertira este valor a un indice del vector cuando corresponda.
    return seleccion;
}
