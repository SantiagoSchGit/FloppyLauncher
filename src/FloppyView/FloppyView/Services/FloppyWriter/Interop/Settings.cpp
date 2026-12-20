#include "Adapters/Steam/Installer/SteamCmdLocator.hpp"
#include "../../Common/ApiSaver/Settings.hpp"

extern "C" __declspec(dllexport) int __cdecl loadSettings(
    wchar_t* key, wchar_t* saved, wchar_t* detected, unsigned capacity)
{
    try
    {
        return !wcscpy_s(key, capacity, Settings::read(L"API_KEYS", L"Steam").c_str())
            && !wcscpy_s(saved, capacity, Settings::read(L"STEAMCMD", L"ExecutablePath").c_str())
            && !wcscpy_s(detected, capacity, SteamCmdLocator::detect().c_str());
    }
    catch (...) { return 0; }
}

extern "C" __declspec(dllexport) int __cdecl saveSettings(const wchar_t* key, const wchar_t* exe)
{
    try
    {
        const auto file = Settings::file();
        if (file.empty() || !key || !exe || (*exe && !SteamCmdLocator::valid(exe))) return 0;
        std::filesystem::create_directories(file.parent_path());
        return WritePrivateProfileStringW(L"API_KEYS", L"Steam", key, file.c_str())
            && WritePrivateProfileStringW(L"STEAMCMD", L"ExecutablePath", exe, file.c_str());
    }
    catch (...) { return 0; }
}
