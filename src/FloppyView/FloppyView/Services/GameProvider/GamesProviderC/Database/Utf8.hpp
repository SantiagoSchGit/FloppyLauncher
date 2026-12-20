#pragma once

#include <filesystem>
#include <string>
#include <windows.h>

inline std::wstring utf8ToWide(const std::string& valor)
{
    if (valor.empty())
    {
        return {};
    }

    const int longitud = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, valor.c_str(), -1, nullptr, 0);
    if (longitud <= 1)
    {
        const int fallback = MultiByteToWideChar(
            CP_UTF8, 0, valor.c_str(), -1, nullptr, 0);
        if (fallback <= 1)
        {
            return {};
        }

        std::wstring resultado(static_cast<std::size_t>(fallback), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, valor.c_str(), -1, resultado.data(), fallback);
        resultado.resize(static_cast<std::size_t>(fallback - 1));
        return resultado;
    }

    std::wstring resultado(static_cast<std::size_t>(longitud), L'\0');
    MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, valor.c_str(), -1, resultado.data(), longitud);
    resultado.resize(static_cast<std::size_t>(longitud - 1));
    return resultado;
}

inline std::string wideToUtf8(const std::wstring& valor)
{
    if (valor.empty())
    {
        return {};
    }

    const int longitud = WideCharToMultiByte(
        CP_UTF8, 0, valor.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (longitud <= 1)
    {
        return {};
    }

    std::string resultado(static_cast<std::size_t>(longitud), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, valor.c_str(), -1, resultado.data(), longitud, nullptr, nullptr);
    resultado.resize(static_cast<std::size_t>(longitud - 1));
    return resultado;
}

inline std::string pathToUtf8(const std::filesystem::path& ruta)
{
    return wideToUtf8(ruta.wstring());
}
