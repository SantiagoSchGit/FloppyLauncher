#pragma once
#include <filesystem>
#include <string>
#include <windows.h>

namespace Settings
{
    inline std::wstring environment(const wchar_t* name)
    {
        std::wstring value(32768, L'\0');
        auto n = GetEnvironmentVariableW(name, value.data(), static_cast<DWORD>(value.size()));
        return n < value.size() ? value.substr(0, n) : L"";
    }

    inline std::filesystem::path file()
    {
        auto base = environment(L"LOCALAPPDATA");
        if (base.empty()) return {};
        return std::filesystem::path(base) / L"FloppyView" / L"config.ini";
    }

    inline std::wstring read(const wchar_t* section, const wchar_t* key)
    {
        auto path = file();
        if (path.empty()) return {};
        std::wstring value(32768, L'\0');
        auto n = GetPrivateProfileStringW(section, key, L"", value.data(),
            static_cast<DWORD>(value.size()), path.c_str());
        value.resize(n);
        return value;
    }
}
