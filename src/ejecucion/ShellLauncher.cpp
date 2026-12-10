#include "ShellLauncher.hpp"

#include <windows.h>
#include <shellapi.h>

#include "../infraestructura/logger/Logger.hpp"

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")

ResultadoEjecucion abrirConShell(
    const std::wstring& destino,
    const std::string& plataforma
)
{
    Logger::info(
        "Intentando ejecutar mediante " + plataforma + "."
    );

    HINSTANCE resultado = ShellExecuteW(
        nullptr,
        L"open",
        destino.c_str(),
        nullptr,
        nullptr,
        SW_SHOWNORMAL
    );

    if (reinterpret_cast<INT_PTR>(resultado) <= 32)
    {
        Logger::error(
            "No se pudo abrir el protocolo de " + plataforma + "."
        );

        MessageBoxW(
            nullptr,
            L"Windows no pudo abrir el launcher.",
            L"Floppy Launcher",
            MB_OK | MB_ICONERROR
        );

        return ResultadoEjecucion::ProtocoloNoDisponible;
    }

    Logger::info(
        "Windows acepto el lanzamiento mediante " + plataforma + "."
    );

    return ResultadoEjecucion::Exito;
}
