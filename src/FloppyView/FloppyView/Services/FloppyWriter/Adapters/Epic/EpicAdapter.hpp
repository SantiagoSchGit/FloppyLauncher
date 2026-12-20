#pragma once
#include "Interfaces/IPlatformAdapter.hpp"
#include "EpicConfigBuilder.hpp"
#include "Installer/EpicInstaller.hpp"
class EpicAdapter final : public IPlatformAdapter
{
public:
    bool puedeInstalar(const JuegoLocal&) const override;

private:
    SolicitudInstalacion solicitar(const JuegoLocal&, const ExternalStorage&) const override;
    ResultadoCreacion instalar(const JuegoLocal&, const ExternalStorage&, const std::wstring&) const override;
    EpicInstaller installer_;
    std::string generarConfig(const JuegoLocal&) const override;
    std::string generarConfigUsb(const JuegoLocal& juego) const override { return config_.generarUsb(juego); }
    EpicConfigBuilder config_;
};
