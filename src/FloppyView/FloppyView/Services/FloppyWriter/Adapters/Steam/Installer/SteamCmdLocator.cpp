#include "SteamCmdLocator.hpp"
#include <sstream>
#include "../../Common/ApiSaver/Settings.hpp"

namespace fs = std::filesystem;

bool SteamCmdLocator::valid(const fs::path& path)
{
    std::error_code ec;
    return path.is_absolute() && !_wcsicmp(path.filename().c_str(), L"steamcmd.exe")
        && fs::is_regular_file(path, ec);
}

fs::path SteamCmdLocator::configured()
{
    fs::path path = Settings::read(L"STEAMCMD", L"ExecutablePath");
    return valid(path) ? path : fs::path{};
}

fs::path SteamCmdLocator::detect()
{
    auto path = configured();
    if (!path.empty()) return path;
    for (auto name : {L"SystemDrive", L"ProgramFiles", L"ProgramFiles(x86)", L"LOCALAPPDATA", L"USERPROFILE"})
    {
        auto base = Settings::environment(name);
        if (base.empty()) continue;
        if (base.back() == L':') base += L'\\';
        path = fs::path(base) / L"SteamCMD" / L"steamcmd.exe";
        if (valid(path)) return path;
    }
    path = fs::path(Settings::environment(L"USERPROFILE")) / L"Downloads/steamcmd/steamcmd.exe";
    if (valid(path)) return path;
    std::wistringstream paths(Settings::environment(L"PATH"));
    for (std::wstring dir; std::getline(paths, dir, L';'); )
    {
        path = fs::path(dir) / L"steamcmd.exe";
        if (valid(path)) return path;
    }
    return {};
}
