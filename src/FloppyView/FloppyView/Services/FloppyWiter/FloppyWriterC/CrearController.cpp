#include "CrearController.hpp"

#include <string>
#include <windows.h>

#include "../../../../../../src/catalogo/JuegoLocal.hpp"
#include "../../../../../../src/creacion/GameConfigFactory.hpp"
#include "../../../../../../src/creacion/FloppyWriter.hpp"
#include "../../../../../../src/memorias/ExternalStorage.hpp"

namespace
{
    std::string convertirAWide(const wchar_t* valor)
    {
        if (valor == nullptr || *valor == L'\0')
        {
            return {};
        }

        const int longitud = WideCharToMultiByte(
            CP_UTF8, 0, valor, -1, nullptr, 0, nullptr, nullptr);
        if (longitud <= 1)
        {
            return {};
        }

        std::string resultado(static_cast<std::size_t>(longitud), '\0');
        WideCharToMultiByte(
            CP_UTF8, 0, valor, -1, resultado.data(), longitud, nullptr, nullptr);
        resultado.resize(static_cast<std::size_t>(longitud - 1));
        return resultado;
    }
}

extern "C" __declspec(dllexport) int __cdecl floppyCreateDll(
    JuegoLocalRequestNative juegoEntrada,
    ExternalStorageRequestNative memoriaEntrada)
{
    JuegoLocal juego;
    juego.id = convertirAWide(juegoEntrada.id);
    juego.nombre = convertirAWide(juegoEntrada.nombre);
    juego.origen = convertirAWide(juegoEntrada.origen);
    juego.microsoftPackageFamilyName =
        convertirAWide(juegoEntrada.microsoftPackageFamilyName);
    juego.microsoftApplicationId =
        convertirAWide(juegoEntrada.microsoftApplicationId);

    ExternalStorage memoria;
    memoria.ruta = memoriaEntrada.ruta != nullptr
        ? memoriaEntrada.ruta
        : L"";
    memoria.nombre = memoriaEntrada.nombre != nullptr
        ? memoriaEntrada.nombre
        : L"";
    memoria.capacidadTotalBytes = memoriaEntrada.capacidadTotalBytes;
    memoria.espacioLibreBytes = memoriaEntrada.espacioLibreBytes;

    const GameConfigFactory factory;
    const auto builder = factory.crear(juego);
    if (!builder)
    {
        return -1;
    }

    const std::string json = builder->generar(juego);
    const FloppyWriter writer;
    return static_cast<int>(writer.escribir(memoria, json));
}
