#include <algorithm>
#include <vector>

#include "JuegoLocal.cpp"

const std::vector<JuegoLocal>& obtenerJuegosInterno()
{
    static const std::vector<JuegoLocal> juegos{
        { 1, L"Juego 1", L"steam" },
        { 2, L"Juego 2", L"epic" },
        { 3, L"celeste", L"epic" }
    };

    return juegos;
}

extern "C" __declspec(dllexport) int obtenerCantidadJuegos()
{
    return static_cast<int>(obtenerJuegosInterno().size());
}

extern "C" __declspec(dllexport) int copiarJuegos(JuegoLocal* destino, int capacidad)
{
    if (destino == nullptr || capacidad <= 0)
    {
        return 0;
    }

    const auto& juegos = obtenerJuegosInterno();
    const int cantidad = (std::min)(capacidad, static_cast<int>(juegos.size()));
    std::copy_n(juegos.begin(), cantidad, destino);
    return cantidad;
}
