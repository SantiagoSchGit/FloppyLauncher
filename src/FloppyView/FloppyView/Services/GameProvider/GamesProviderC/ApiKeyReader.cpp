#include "ApiKeyReader.hpp"
#include "../../../Common/ApiSaver/Settings.hpp"

std::optional<std::wstring> ApiKeyReader::leerApiKey(const std::wstring& nombre)
{
    auto value = Settings::read(L"API_KEYS", nombre.c_str());
    if (value.empty()) return std::nullopt;
    return value;
}
