#pragma once
#include "Core/FloppyWriter.hpp"
#include "JuegoLocal.hpp"

struct SolicitudInstalacion
{
    std::wstring destino, instrucciones, campo, volumen;
};

class IPlatformAdapter
{
public:
    virtual ~IPlatformAdapter() = default;
    virtual bool puedeInstalar(const JuegoLocal&) const { return false; }

    // Sin respuesta, devuelve los datos del diálogo sin modificar la memoria.
    ResultadoCreacion crear(const JuegoLocal&, const ExternalStorage&, bool instalarJuego,
                            const wchar_t* respuesta, SolicitudInstalacion&) const;

private:
    virtual std::string generarConfig(const JuegoLocal&) const = 0;
    virtual std::string generarConfigUsb(const JuegoLocal& juego) const { return generarConfig(juego); }
    virtual SolicitudInstalacion solicitar(const JuegoLocal&, const ExternalStorage&) const
    {
        return {};
    }
    virtual ResultadoCreacion instalar(const JuegoLocal&, const ExternalStorage&,
                                        const std::wstring&) const
    {
        return ResultadoCreacion::NoDisponible;
    }
    FloppyWriter writer_;
};
