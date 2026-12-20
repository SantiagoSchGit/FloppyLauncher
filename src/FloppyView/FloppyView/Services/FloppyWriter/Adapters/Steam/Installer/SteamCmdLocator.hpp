#pragma once
#include <filesystem>

namespace SteamCmdLocator
{
    bool valid(const std::filesystem::path&);
    std::filesystem::path configured();
    std::filesystem::path detect();
}
