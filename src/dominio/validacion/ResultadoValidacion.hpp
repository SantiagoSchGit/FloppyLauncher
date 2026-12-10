#pragma once

enum class ResultadoValidacion
{
    Valido,
    ArchivoFaltante,
    IdentificadorInvalido,
    VersionNoSoportada,
    JsonInvalido,
    CampoFaltante
};

const char* descripcionValidacion(
    ResultadoValidacion resultado
);
