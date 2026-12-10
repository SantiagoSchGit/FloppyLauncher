#include "MemoriasConsola.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

namespace
{
    constexpr std::size_t ANCHO_NUMERO = 3;
    constexpr std::size_t ANCHO_NOMBRE = 24;
    constexpr std::size_t ANCHO_UNIDAD = 8;
    constexpr std::size_t ANCHO_CAPACIDAD = 12;
    constexpr std::size_t ANCHO_LIBRE = 12;

    std::wstring recortar(
        const std::wstring& valor,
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

        return valor.substr(0, ancho - 3) + L"...";
    }

    std::wstring formatearGigabytes(std::uint64_t bytes)
    {
        constexpr double BYTES_POR_GIGABYTE =
            1024.0 * 1024.0 * 1024.0;
        std::wostringstream resultado;

        resultado
            << std::fixed
            << std::setprecision(2)
            << static_cast<double>(bytes) /
                BYTES_POR_GIGABYTE
            << L" GB";

        return resultado.str();
    }

    std::wstring crearSeparador()
    {
        return L"+" +
            std::wstring(ANCHO_NUMERO + 2, L'-') + L"+" +
            std::wstring(ANCHO_NOMBRE + 2, L'-') + L"+" +
            std::wstring(ANCHO_UNIDAD + 2, L'-') + L"+" +
            std::wstring(ANCHO_CAPACIDAD + 2, L'-') + L"+" +
            std::wstring(ANCHO_LIBRE + 2, L'-') + L"+";
    }

    void mostrarFila(const std::vector<std::wstring>& columnas)
    {
        const std::size_t anchos[] = {
            ANCHO_NUMERO,
            ANCHO_NOMBRE,
            ANCHO_UNIDAD,
            ANCHO_CAPACIDAD,
            ANCHO_LIBRE
        };

        std::wcout << L"|";

        for (std::size_t indice = 0;
             indice < columnas.size();
             ++indice)
        {
            std::wcout
                << L" "
                << std::left
                << std::setw(static_cast<int>(anchos[indice]))
                << recortar(columnas[indice], anchos[indice])
                << L" |";
        }

        std::wcout << std::endl;
    }
}

void MemoriasConsola::mostrarMemorias(
    const std::vector<ExternalStorage>& memorias
) const
{
    std::wcout
        << L"Memorias externas encontradas: "
        << memorias.size()
        << std::endl;

    if (memorias.empty())
    {
        return;
    }

    const std::wstring separador = crearSeparador();

    std::wcout << separador << std::endl;
    mostrarFila({
        L"#",
        L"Nombre",
        L"Unidad",
        L"Capacidad",
        L"Libre"
    });
    std::wcout << separador << std::endl;

    for (std::size_t indice = 0;
         indice < memorias.size();
         ++indice)
    {
        const auto& memoria = memorias[indice];
        const std::wstring nombre = memoria.nombre.empty()
            ? L"Sin etiqueta"
            : memoria.nombre;

        mostrarFila({
            std::to_wstring(indice + 1),
            nombre,
            memoria.ruta,
            formatearGigabytes(memoria.capacidadTotalBytes),
            formatearGigabytes(memoria.espacioLibreBytes)
        });
    }

    std::wcout << separador << std::endl;
}

std::optional<std::size_t> MemoriasConsola::obtenerEntrada(
    std::size_t cantidadMemorias
) const
{
    if (cantidadMemorias == 0)
    {
        std::wcout
            << L"No hay memorias externas disponibles."
            << std::endl;
        return std::nullopt;
    }

    std::size_t seleccion = 0;

    std::wcout
        << std::endl
        << L"Selecciona una memoria por numero: ";

    if (!(std::cin >> seleccion) ||
        seleccion == 0 ||
        seleccion > cantidadMemorias)
    {
        std::wcout
            << L"Seleccion invalida."
            << std::endl;
        return std::nullopt;
    }

    return seleccion;
}
