#pragma once

#include <string>

class Logger
{
public:
    static void info(const std::string& mensaje);
    static void error(const std::string& mensaje);

private:
    static void escribir(
        const std::string& nivel,
        const std::string& mensaje
    );
};
