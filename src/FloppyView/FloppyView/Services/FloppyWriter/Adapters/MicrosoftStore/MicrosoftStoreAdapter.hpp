#pragma once
#include "Interfaces/IPlatformAdapter.hpp"
#include "MicrosoftStoreConfigBuilder.hpp"

class MicrosoftStoreAdapter final : public IPlatformAdapter
{
private:
    std::string generarConfig(const JuegoLocal&) const override;
    MicrosoftStoreConfigBuilder config_;
};
