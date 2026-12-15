#include "ResultadoValidacion.hpp"

const char* descripcionValidacion(
    ResultadoValidacion resultado
)
{
    switch (resultado)
    {
    case ResultadoValidacion::Valido:
        return "valido";

    case ResultadoValidacion::ArchivoFaltante:
        return "falta un archivo obligatorio";

    case ResultadoValidacion::IdentificadorInvalido:
        return "identificador invalido";

    case ResultadoValidacion::VersionNoSoportada:
        return "version no soportada";

    case ResultadoValidacion::JsonInvalido:
        return "JSON invalido";

    case ResultadoValidacion::CampoFaltante:
        return "falta un campo obligatorio";
    }

    return "error de validacion desconocido";
}
