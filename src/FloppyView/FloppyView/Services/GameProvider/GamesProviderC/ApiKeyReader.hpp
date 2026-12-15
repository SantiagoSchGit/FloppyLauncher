#pragma once

#include <optional>
#include <string>

namespace ApiKeyReader
{
    std::optional<std::wstring> leerApiKey(const std::wstring& nombre);
}
