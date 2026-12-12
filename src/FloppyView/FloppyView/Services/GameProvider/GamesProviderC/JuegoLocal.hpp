#pragma once

#include <filesystem>
#include <string>

struct JuegoLocal
{
    std::string id;
    std::string nombre;
    std::string origen;
    std::string microsoftPackageFamilyName;
    std::string microsoftApplicationId;
    std::filesystem::path rutaInstalacion;
    std::filesystem::path rutaImagen;
};

struct JuegoLocalNative
{
    const wchar_t* id;
    const wchar_t* nombre;
    const wchar_t* origen;
    const wchar_t* microsoftPackageFamilyName;
    const wchar_t* microsoftApplicationId;
};
