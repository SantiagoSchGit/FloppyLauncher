#pragma once
#include "Interfaces/IPlatformAdapter.hpp"
#include "EpicConfigBuilder.hpp"

class EpicAdapter final : public IPlatformAdapter
{
private:
    std::string generarConfig(const JuegoLocal&) const override;
    EpicConfigBuilder config_;
};
