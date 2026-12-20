#pragma once
#include "Core/FloppyWriter.hpp"
#include <filesystem>

class SteamLibrary
{
public:
    SteamLibrary(const std::filesystem::path& root, const std::string& id);
    std::filesystem::path library() const { return apps_.parent_path(); }
    const std::filesystem::path& staging() const { return staging_; }
    ResultadoCreacion prepare(int sizeMb) const;
    ResultadoCreacion publish() const;

private:
    std::string id_;
    std::filesystem::path apps_, staging_, manifest_;
};
