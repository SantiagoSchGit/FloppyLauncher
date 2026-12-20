#pragma once

#include <string>

struct Juego
{
    std::string nombre;
    std::string launcher;
    unsigned int steamAppId = 0;
    std::string epicAppId;
    std::wstring unidad;
    std::string epicClient;
    std::string microsoftPackageFamilyName;
    std::string microsoftApplicationId;
};
