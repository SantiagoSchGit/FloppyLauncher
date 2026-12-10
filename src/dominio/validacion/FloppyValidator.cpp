#include "FloppyValidator.hpp"

namespace
{
    constexpr char IDENTIFICADOR_ESPERADO[] =
        "FLOPPY_LAUNCHER_IDENTIFIER";

    constexpr unsigned int VERSION_ACTUAL = 1;
}

ResultadoValidacion FloppyValidator::validar(
    const Disquete& disquete
) const
{
    if (disquete.identificador != IDENTIFICADOR_ESPERADO)
    {
        return ResultadoValidacion::IdentificadorInvalido;
    }

    if (disquete.versionFloppy != VERSION_ACTUAL)
    {
        return ResultadoValidacion::VersionNoSoportada;
    }

    return ResultadoValidacion::Valido;
}
