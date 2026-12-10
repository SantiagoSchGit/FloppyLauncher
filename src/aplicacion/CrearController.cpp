#include "CrearController.hpp"

void CrearController::ejecutar()
{
    const auto juego = catalogoJuegos_.seleccionar();

    if (!juego.has_value())
    {
        return;
    }

    const auto memoria = catalogoMemorias_.seleccionar();

    if (!memoria.has_value())
    {
        return;
    }

    crear(*juego, *memoria);
}

void CrearController::crear(
    const JuegoLocal& juego,
    const ExternalStorage& memoria
)
{
    ventana_.mostrarCreacion(juego, memoria);

    const auto builder = configFactory_.crear(juego);

    if (!builder)
    {
        ventana_.mostrarError(
            "No existe un builder para el origen: " +
            juego.origen
        );
        return;
    }

    const std::string json = builder->generar(juego);
    const ResultadoCreacion resultado =
        floppyWriter_.escribir(memoria, json);

    ventana_.mostrarResultado(resultado, memoria);
}
