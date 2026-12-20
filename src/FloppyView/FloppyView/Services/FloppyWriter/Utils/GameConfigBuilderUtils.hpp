#pragma once

#include <string>

inline std::string escaparJson(const std::string& valor)
{
    std::string resultado;

    for (const char caracter : valor)
    {
        switch (caracter)
        {
        case '\\':
            resultado += "\\\\";
            break;
        case '"':
            resultado += "\\\"";
            break;
        case '\n':
            resultado += "\\n";
            break;
        case '\r':
            resultado += "\\r";
            break;
        case '\t':
            resultado += "\\t";
            break;
        default:
            resultado += caracter;
            break;
        }
    }

    return resultado;
}

inline std::string bloqueAlmacenamientoInstalado()
{
    return
        "  \"game_storage\": {\n"
        "    \"type\": \"installed\",\n"
        "    \"relative_path\": null\n"
        "  }";
}
