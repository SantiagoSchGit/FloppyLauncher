#pragma once
#include <fstream>
#include "Legendary.hpp"

namespace EpicLibrary
{
    namespace fs = std::filesystem;

    inline fs::path manifests()
    {
        const auto base = Settings::environment(L"PROGRAMDATA");
        if (base.empty()) return {};
        return fs::path(base) / L"Epic/EpicGamesLauncher/Data/Manifests";
    }

    // Un exit code correcto de egl-sync no garantiza que se haya exportado este juego.
    inline bool registered(const std::string& id, const fs::path& target)
    {
        try
        {
            using namespace winrt::Windows::Data::Json;
            const auto folder = manifests();
            if (!fs::is_directory(folder) || !fs::is_directory(target)) return false;
            for (const auto& item : fs::directory_iterator(folder))
            {
                if (item.path().extension() != L".item" || !item.is_regular_file()) continue;
                try
                {
                    std::ifstream input(item.path(), std::ios::binary);
                    std::string data((std::istreambuf_iterator<char>(input)), {});
                    if (data.compare(0, 3, "\xef\xbb\xbf") == 0) data.erase(0, 3);
                    const auto json = JsonObject::Parse(winrt::to_hstring(data));
                    if (winrt::to_string(json.GetNamedString(L"AppName")) != id ||
                        json.GetNamedBoolean(L"bIsIncompleteInstall", false)) continue;
                    const fs::path location(json.GetNamedString(L"InstallLocation").c_str());
                    const fs::path executable(json.GetNamedString(L"LaunchExecutable").c_str());
                    if (location.is_absolute() && fs::equivalent(location, target) &&
                        !executable.empty() && !executable.has_root_path() &&
                        fs::is_regular_file(target / executable)) return true;
                }
                catch (...) { continue; }
            }
        }
        catch (...) { return false; }
        return false;
    }

    inline bool exportOnce(const fs::path& exe, const std::string& id, const fs::path& target)
    {
        try
        {
            std::error_code ec;
            if (!fs::is_directory(manifests(), ec)) return false;
            if (registered(id, target)) return true;
            std::string output;
            return Legendary::run(exe, L"-y egl-sync --export-only --one-shot", &output)
                && registered(id, target);
        }
        catch (...) { return false; }
    }
}
