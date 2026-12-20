#pragma once

#include <filesystem>
#include <optional>
#include <cmath>
#include <regex>
#include <string>
#include <vector>
#ifndef _SILENCE_EXPERIMENTAL_COROUTINE_DEPRECATION_WARNINGS
#define _SILENCE_EXPERIMENTAL_COROUTINE_DEPRECATION_WARNINGS
#endif
#include <winrt/base.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include "ApiSaver/Settings.hpp"
#include "ConsoleProcess.hpp"

// Cliente compartido por las DLL de catálogo y creación.
namespace Legendary
{
    namespace fs = std::filesystem;
    using namespace winrt::Windows::Data::Json;

    inline bool valid(const fs::path& exe)
    {
        std::error_code error;
        const auto name = exe.filename().wstring();
        const bool supported = !_wcsicmp(name.c_str(), L"legendary.exe") ||
            !_wcsicmp(name.c_str(), L"legendary_windows_x64.exe");
        return exe.is_absolute() && supported
            && fs::is_regular_file(exe, error);
    }

    inline fs::path configured()
    {
        fs::path exe = Settings::read(L"EPIC", L"LegendaryPath");
        return valid(exe) ? exe : fs::path{};
    }

    inline bool run(const fs::path& exe, const std::wstring& args, std::string* output = nullptr)
    {
        return valid(exe) && ConsoleProcess::run(exe, args, output);
    }

    inline bool validId(const std::wstring& id)
    {
        static const std::wregex pattern(L"[A-Za-z0-9_][A-Za-z0-9_.-]{0,159}");
        return std::regex_match(id, pattern) && id.back() != L'.';
    }

    inline int installSpaceMb(const fs::path& exe, const std::wstring& id)
    {
        if (!validId(id)) return 0;
        std::string json;
        if (!run(exe, L"info " + id + L" --json", &json)) return 0;
        JsonObject info{nullptr};
        if (!JsonObject::TryParse(winrt::to_hstring(json), info) || !info.HasKey(L"manifest"))
            return 0;
        const auto manifest = info.GetNamedValue(L"manifest");
        if (manifest.ValueType() != JsonValueType::Object) return 0;
        const auto bytes = info.GetNamedObject(L"manifest").GetNamedNumber(L"disk_size", 0);
        const auto mb = std::ceil(bytes / 1000000.0);
        return mb > 0 && mb <= INT32_MAX ? static_cast<int>(mb) : 0;
    }

    struct Game
    {
        std::string id, title;
        fs::path path, executable;
        int sizeMb = 0;
        bool dlc = false;
    };

    inline std::optional<std::vector<Game>> list(const fs::path& exe, bool installed)
    {
        try
        {
            std::string json;
            if (!run(exe, installed ? L"list-installed --json" : L"list-games --json", &json))
                return std::nullopt;
            auto array = JsonArray::Parse(winrt::to_hstring(json));
            std::vector<Game> games;
            for (uint32_t i = 0; i < array.Size(); ++i)
            {
                auto item = array.GetObjectAt(i);
                Game game;
                game.id = winrt::to_string(item.GetNamedString(L"app_name"));
                game.title = winrt::to_string(item.GetNamedString(installed ? L"title" : L"app_title", L""));
                if (installed)
                {
                    game.path = item.GetNamedString(L"install_path").c_str();
                    game.executable = item.GetNamedString(L"executable", L"").c_str();
                    game.dlc = item.GetNamedBoolean(L"is_dlc", false);
                    const auto bytes = item.GetNamedNumber(L"install_size", 0);
                    if (bytes > 0 && bytes < 1048576.0 * INT32_MAX)
                        game.sizeMb = static_cast<int>((static_cast<uint64_t>(bytes) + 1048575) / 1048576);
                }
                games.push_back(std::move(game));
            }
            return games;
        }
        catch (...) { return std::nullopt; }
    }
}
