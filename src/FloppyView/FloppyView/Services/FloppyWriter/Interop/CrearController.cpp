#include "CrearController.hpp"

#include <string>
#include <windows.h>

#include "Factories/PlatformAdapterFactory.hpp"
#include "Core/FloppyWriter.hpp"
#include "ExternalStorage.hpp"
#include "JuegoLocal.hpp"

namespace
{
    std::string convertirUtf8(const wchar_t* valor)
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

    JuegoLocal convertirJuego(const JuegoLocalRequestNative& entrada)
    {
        JuegoLocal juego;
        juego.id = convertirUtf8(entrada.id);
        juego.nombre = convertirUtf8(entrada.nombre);
        juego.origen = convertirUtf8(entrada.origen);
        juego.microsoftPackageFamilyName =
            convertirUtf8(entrada.microsoftPackageFamilyName);
        juego.microsoftApplicationId =
            convertirUtf8(entrada.microsoftApplicationId);
        juego.instalado = entrada.instalado != 0;
        juego.sizeMb = entrada.sizeMb;
        return juego;
    }
}

extern "C" __declspec(dllexport) int __cdecl floppyCanInstall(JuegoLocalRequestNative entrada)
{
    try
    {
        const auto juego = convertirJuego(entrada);
        const auto adapter = PlatformAdapterFactory{}.crear(juego);
        return adapter && adapter->puedeInstalar(juego);
    }
    catch (...) { return 0; }
}

extern "C" __declspec(dllexport) int __cdecl floppyCreate(
    JuegoLocalRequestNative entrada, ExternalStorageRequestNative dispositivo,
    int instalar, const wchar_t* respuesta, wchar_t* volumen,
    wchar_t* destino, wchar_t* instrucciones, wchar_t* campo)
{
    try
    {
        const auto juego = convertirJuego(entrada);
        const auto adapter = PlatformAdapterFactory{}.crear(juego);
        if (!adapter) return -1;
        if (!dispositivo.ruta || !*dispositivo.ruta) return 1;
        ExternalStorage memoria{dispositivo.ruta, dispositivo.nombre ? dispositivo.nombre : L"",
            dispositivo.capacidadTotalBytes, dispositivo.espacioLibreBytes};
        SolicitudInstalacion solicitud;
        if (respuesta) solicitud.volumen = volumen;
        const auto result = adapter->crear(juego, memoria, instalar != 0, respuesta, solicitud);
        if (result == ResultadoCreacion::SolicitarDatos)
        {
            // Capacidades UTF-16 compartidas con FloppyWriterC.cs.
            if (solicitud.volumen.size() >= 64 || solicitud.destino.size() >= 1024 ||
                solicitud.instrucciones.size() >= 1024 || solicitud.campo.size() >= 256) return -2;
            wcscpy_s(volumen, 64, solicitud.volumen.c_str());
            wcscpy_s(destino, 1024, solicitud.destino.c_str());
            wcscpy_s(instrucciones, 1024, solicitud.instrucciones.c_str());
            wcscpy_s(campo, 256, solicitud.campo.c_str());
        }
        return static_cast<int>(result);
    }
    catch (...) { return -2; }
}