#include "SteamLibrary.hpp"
#include <fstream>
#include <regex>
#include <windows.h>

namespace fs = std::filesystem;
using R = ResultadoCreacion;

namespace
{
    bool directory(const fs::path& path)
    {
        const DWORD flags = GetFileAttributesW(path.c_str());
        return flags != INVALID_FILE_ATTRIBUTES && (flags & FILE_ATTRIBUTE_DIRECTORY)
            && !(flags & FILE_ATTRIBUTE_REPARSE_POINT);
    }

    // El nombre publicado por Steam debe ser un único componente de ruta Windows.
    fs::path installDir(const fs::path& manifest, const std::string& id)
    {
        std::ifstream file(manifest);
        const std::regex field(R"acf(^\s*"(appid|StateFlags|installdir)"\s+"([^"]+)"\s*$)acf",
                               std::regex::icase);
        std::string name;
        bool matches = false, complete = false;
        for (std::string line; std::getline(file, line); )
        {
            std::smatch m;
            if (!std::regex_match(line, m, field)) continue;
            if (!_stricmp(m[1].str().c_str(), "appid")) matches = m[2].str() == id;
            else if (!_stricmp(m[1].str().c_str(), "StateFlags")) complete = m[2].str() == "4";
            else name = m[2].str();
        }
        if (!matches || !complete || name.empty() || name.back() == '.' || name.back() == ' ' ||
            name.find_first_of("\\/:*?\"<>|") != std::string::npos ||
            name.find_first_of("\r\n\t\0", 0, 4) != std::string::npos) return {};
        return fs::u8path(name);
    }
}

SteamLibrary::SteamLibrary(const fs::path& root, const std::string& id)
    : id_(id), apps_(root / L"SteamLibrary" / L"steamapps"),
      staging_(library() / L".floppy" / id), manifest_("appmanifest_" + id + ".acf")
{
}

R SteamLibrary::prepare(int sizeMb) const
{
    for (const auto& path : {library(), apps_, apps_ / L"common", staging_.parent_path(), staging_})
    {
        std::error_code ec;
        fs::create_directory(path, ec);
        if (ec || !directory(path)) return R::ErrorEscritura;
    }
    if (fs::exists(apps_ / manifest_)) return R::ConflictoBiblioteca;
    if (fs::exists(staging_ / L"steamapps") && !directory(staging_ / L"steamapps"))
        return R::ErrorInstalacion;
    if (sizeMb > 0 && fs::is_empty(staging_) &&
        fs::space(staging_).available < sizeMb * 1048576ULL) return R::EspacioInsuficiente;
    return R::Exito;
}

R SteamLibrary::publish() const
{
    const auto metadata = staging_ / L"steamapps";
    if (!directory(staging_) || !directory(metadata) || !directory(apps_) ||
        !directory(apps_ / L"common")) return R::InstalacionIncompleta;
    const auto source = metadata / manifest_;
    if (GetFileAttributesW(source.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)
        return R::InstalacionIncompleta;
    const auto name = installDir(source, id_);
    if (name.empty()) return R::InstalacionIncompleta;
    bool payload = false;
    for (const auto& item : fs::directory_iterator(staging_))
        if (_wcsicmp(item.path().filename().c_str(), L"steamapps")) payload = true;
    if (!payload) return R::InstalacionIncompleta;

    const auto target = apps_ / L"common" / name;
    const auto manifest = apps_ / manifest_;
    if (fs::exists(target) || fs::exists(manifest)) return R::ConflictoBiblioteca;

    // Movimientos en el mismo volumen sin reemplazo. Steam ve el manifiesto al final.
    // Conservamos los metadatos auxiliares de SteamCMD fuera de common.
    auto cache = staging_.parent_path() / (id_ + ".metadata");
    for (unsigned i = 1; fs::exists(cache); ++i)
        cache = staging_.parent_path() / (id_ + ".metadata." + std::to_string(i));
    if (!MoveFileW(metadata.c_str(), cache.c_str())) return R::ErrorEscritura;
    if (MoveFileW(staging_.c_str(), target.c_str()))
    {
        if (MoveFileW((cache / manifest_).c_str(), manifest.c_str())) return R::Exito;
        if (!MoveFileW(target.c_str(), staging_.c_str())) return R::ErrorReemplazo;
    }
    if (!MoveFileW(cache.c_str(), metadata.c_str())) return R::ErrorReemplazo;
    return R::ErrorEscritura;
}
