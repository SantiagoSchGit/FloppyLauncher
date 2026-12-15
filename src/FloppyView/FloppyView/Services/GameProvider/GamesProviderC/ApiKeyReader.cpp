#include "ApiKeyReader.hpp"

#include <filesystem>
#include <vector>

#include <windows.h>

namespace ApiKeyReader
{
    std::optional<std::wstring> leerApiKey(const std::wstring& nombre)
    {
        const DWORD longitudLocalAppData =
            GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);

        if (longitudLocalAppData == 0)
        {
            return std::nullopt;
        }

        std::wstring localAppData(longitudLocalAppData, L'\0');
        const DWORD caracteresCopiados = GetEnvironmentVariableW(
            L"LOCALAPPDATA",
            localAppData.data(),
            longitudLocalAppData
        );

        if (caracteresCopiados == 0 ||
            caracteresCopiados >= longitudLocalAppData)
        {
            return std::nullopt;
        }

        localAppData.resize(caracteresCopiados);

        const std::filesystem::path archivo =
            std::filesystem::path(localAppData) /
            L"FloppyView" /
            L"config.ini";

        std::vector<wchar_t> buffer(256);

        while (buffer.size() <= 32768)
        {
            const DWORD caracteresLeidos = GetPrivateProfileStringW(
                L"API_KEYS",
                nombre.c_str(),
                L"",
                buffer.data(),
                static_cast<DWORD>(buffer.size()),
                archivo.c_str()
            );

            if (caracteresLeidos == 0)
            {
                return std::nullopt;
            }

            if (caracteresLeidos < buffer.size() - 1)
            {
                return std::wstring(buffer.data(), caracteresLeidos);
            }

            buffer.resize(buffer.size() * 2);
        }

        return std::nullopt;
    }
}
