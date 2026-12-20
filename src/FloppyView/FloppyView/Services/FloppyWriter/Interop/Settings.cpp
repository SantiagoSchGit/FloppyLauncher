#include "Adapters/Steam/Installer/SteamCmdLocator.hpp"
#include "../../Common/Legendary.hpp"

extern "C" __declspec(dllexport) int __cdecl loadSettings(
    wchar_t* key, wchar_t* saved, wchar_t* detected, wchar_t* legendary, unsigned capacity)
{
    try
    {
        return !wcscpy_s(legendary, capacity, Settings::read(L"EPIC", L"LegendaryPath").c_str())
            && !wcscpy_s(key, capacity, Settings::read(L"API_KEYS", L"Steam").c_str())
            && !wcscpy_s(saved, capacity, Settings::read(L"STEAMCMD", L"ExecutablePath").c_str())
            && !wcscpy_s(detected, capacity, SteamCmdLocator::detect().c_str());
    }
    catch (...) { return 0; }
}

extern "C" __declspec(dllexport) int __cdecl saveSettings(const wchar_t* key, const wchar_t* exe, const wchar_t* legendary)
{
    try
    {
        const auto file = Settings::file();
        if (!legendary || (*legendary && !Legendary::valid(legendary))) return 0;
        if (file.empty() || !key || !exe || (*exe && !SteamCmdLocator::valid(exe))) return 0;
        std::filesystem::create_directories(file.parent_path());
        return WritePrivateProfileStringW(L"API_KEYS", L"Steam", key, file.c_str())
            && WritePrivateProfileStringW(L"STEAMCMD", L"ExecutablePath", exe, file.c_str())
            && WritePrivateProfileStringW(L"EPIC", L"LegendaryPath", legendary, file.c_str());
    }
    catch (...) { return 0; }
}

extern "C" __declspec(dllexport) int __cdecl legendaryAuth(const wchar_t* exe)
{
    try
    {
        if (!exe || !Legendary::valid(exe)) return -1;
        return Legendary::run(exe, L"auth") ? 1 : 0;
    }
    catch (...) { return 0; }
}