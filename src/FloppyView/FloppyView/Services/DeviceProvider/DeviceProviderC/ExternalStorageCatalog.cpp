#include "ExternalStorage.hpp"

#include <algorithm>
#include <vector>

namespace
{
    const std::vector<ExternalStorage>& obtenerMemoriasInterno()
    {
        static const std::vector<ExternalStorage> memorias{
            { L"F:\\", L"Memoria USB 1", 16ULL * 1024 * 1024 * 1024, 8ULL * 1024 * 1024 * 1024 },
            { L"G:\\", L"Memoria USB 2", 32ULL * 1024 * 1024 * 1024, 16ULL * 1024 * 1024 * 1024 },
            { L"H:\\", L"Memoria USB 3", 64ULL * 1024 * 1024 * 1024, 32ULL * 1024 * 1024 * 1024 }
        };

        return memorias;
    }
}

extern "C" __declspec(dllexport) int obtenerCantidadDispositivos()
{
    return static_cast<int>(obtenerMemoriasInterno().size());
}

extern "C" __declspec(dllexport) int copiarDispositivos(ExternalStorage* destino, int capacidad)
{
    if (destino == nullptr || capacidad <= 0)
    {
        return 0;
    }

    const auto& memorias = obtenerMemoriasInterno();
    const int cantidad = (std::min)(capacidad, static_cast<int>(memorias.size()));
    std::copy_n(memorias.begin(), cantidad, destino);
    return cantidad;
}



