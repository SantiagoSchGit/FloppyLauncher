#include "CrearConsola.hpp"

#include <iostream>

void CrearConsola::mostrarCreacion(
    const JuegoLocal& juego,
    const ExternalStorage& memoria
) const
{
    std::cout
        << "Creacion solicitada para: "
        << juego.nombre
        << std::endl;
    std::cout
        << "Origen: "
        << juego.origen
        << std::endl;
    std::cout
        << "ID: "
        << juego.id
        << std::endl;
    std::wcout
        << L"Memoria: "
        << memoria.ruta
        << L" ("
        << (memoria.nombre.empty()
            ? L"Sin etiqueta"
            : memoria.nombre)
        << L")"
        << std::endl;
}

void CrearConsola::mostrarError(const std::string& mensaje) const
{
    std::cout << "Error: " << mensaje << std::endl;
}

void CrearConsola::mostrarResultado(
    ResultadoCreacion resultado,
    const ExternalStorage& memoria
) const
{
    switch (resultado)
    {
    case ResultadoCreacion::Exito:
        std::wcout
            << L"Archivos creados correctamente en "
            << memoria.ruta
            << L"."
            << std::endl;
        break;
    case ResultadoCreacion::MemoriaNoDisponible:
        mostrarError(
            "La memoria seleccionada ya no esta disponible."
        );
        break;
    case ResultadoCreacion::ErrorReemplazo:
        mostrarError(
            "No se pudieron reemplazar los archivos anteriores."
        );
        break;
    case ResultadoCreacion::ErrorEscritura:
        mostrarError(
            "No se pudieron escribir los archivos."
        );
        break;
    }
}
