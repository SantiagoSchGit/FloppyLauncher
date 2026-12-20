#pragma once
#include "Interfaces/IPlatformAdapter.hpp"
#include "SteamConfigBuilder.hpp"
#include "Installer/SteamInstaller.hpp"
class SteamAdapter final : public IPlatformAdapter
{
public:
    bool puedeInstalar(const JuegoLocal&) const override;

private:
    SolicitudInstalacion solicitar(const JuegoLocal&, const ExternalStorage&) const override;
    ResultadoCreacion instalar(const JuegoLocal&, const ExternalStorage&, const std::wstring&) const override;
    SteamInstaller installer_;
    std::string generarConfig(const JuegoLocal&) const override;
    SteamConfigBuilder config_;
};
