#pragma once
#include "Interfaces/IPlatformAdapter.hpp"

class EpicInstaller
{
public:
    bool disponible(const JuegoLocal&) const;
    SolicitudInstalacion solicitar(const JuegoLocal&, const ExternalStorage&) const;
    ResultadoCreacion instalar(const JuegoLocal&, const ExternalStorage&) const;
};
