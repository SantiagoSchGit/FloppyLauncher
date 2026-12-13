#include "Logger.hpp"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <mutex>

#include <windows.h>

namespace
{
    std::mutex mutexLogger;

    std::filesystem::path obtenerRutaLog()
    {
        std::wstring buffer(32768, L'\0');

        const DWORD longitud = GetModuleFileNameW(
            nullptr,
            buffer.data(),
            static_cast<DWORD>(buffer.size())
        );

        if (longitud == 0)
        {
            return std::filesystem::path(L"floppy_launcher.log");
        }

        buffer.resize(longitud);

        return std::filesystem::path(buffer).parent_path()
            / L"floppy_launcher.log";
    }
}

void Logger::info(const std::string& mensaje)
{
    escribir("INFO", mensaje);
}

void Logger::error(const std::string& mensaje)
{
    escribir("ERROR", mensaje);
}

void Logger::escribir(
    const std::string& nivel,
    const std::string& mensaje
)
{
    std::lock_guard<std::mutex> bloqueo(mutexLogger);

    std::ofstream archivo(
        obtenerRutaLog(),
        std::ios::app
    );

    if (!archivo)
    {
        return;
    }

    const auto ahora = std::chrono::system_clock::now();
    const std::time_t tiempo =
        std::chrono::system_clock::to_time_t(ahora);

    std::tm horaLocal{};
    localtime_s(&horaLocal, &tiempo);

    archivo
        << std::put_time(&horaLocal, "%Y-%m-%d %H:%M:%S")
        << " ["
        << nivel
        << "] "
        << mensaje
        << '\n';
}
