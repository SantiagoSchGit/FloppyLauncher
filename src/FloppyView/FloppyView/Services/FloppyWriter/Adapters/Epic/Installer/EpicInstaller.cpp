#include "EpicInstaller.hpp"
#include "../../Common/EpicLibrary.hpp"


namespace
{
    namespace fs = std::filesystem;
    using R = ResultadoCreacion;

    fs::path destino(const JuegoLocal& juego, const ExternalStorage& memoria)
    {
        return fs::path(memoria.ruta) / L"EpicGames" / juego.id;
    }

    bool mismaRuta(const fs::path& path, const fs::path& target)
    {
        return path.is_absolute() &&
            !_wcsicmp(path.lexically_normal().c_str(), target.lexically_normal().c_str());
    }
}

bool EpicInstaller::disponible(const JuegoLocal& juego) const
{
    return Legendary::validId(fs::u8path(juego.id).wstring()) &&
        !Legendary::configured().empty();
}

SolicitudInstalacion EpicInstaller::solicitar(const JuegoLocal& juego, const ExternalStorage& memoria) const
{
    return {destino(juego, memoria).wstring(),
        L"Legendary usar\u00e1 tu sesi\u00f3n de Epic. Confirm\u00e1 la descarga en su consola. "
        L"Si Epic admite sincronizaci\u00f3n, se exportar\u00e1n todas las instalaciones pendientes una vez. Si no, se usar\u00e1 Legendary.", {}, {}};
}

ResultadoCreacion EpicInstaller::instalar(const JuegoLocal& juego, const ExternalStorage& memoria) const
{
    const auto exe = Legendary::configured();
    if (exe.empty()) return R::NoDisponible;
    const auto target = destino(juego, memoria);
    // Legendary puede ignorar --base-path si ya conoce otra instalación.
    const auto before = Legendary::list(exe, true);
    if (!before) return R::ErrorInstalacion;
    bool registered = false;
    for (const auto& entry : *before)
    {
        if (_stricmp(entry.id.c_str(), juego.id.c_str())) continue;
        if (entry.dlc || !mismaRuta(entry.path, target)) return R::OtraInstalacion;
        registered = true;
    }

    for (const auto& path : {target.parent_path(), target})
    {
        std::error_code ec;
        fs::create_directory(path, ec);
        if (ec || (GetFileAttributesW(path.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT))
            return R::ErrorEscritura;
    }
    const bool empty = fs::is_empty(target);
    if (!registered && !empty) return R::ConflictoBiblioteca;
    if (juego.sizeMb > 0 && empty &&
        fs::space(target).available < juego.sizeMb * 1048576ULL) return R::EspacioInsuficiente;

    const auto id = winrt::to_hstring(juego.id);
    const std::wstring args = std::wstring(L"install ") + id.c_str() +
        L" --base-path \"" + target.parent_path().wstring() + L"\" --game-folder " +
        id.c_str() + L" --skip-dlcs" + (registered && empty ? L" --force" : L"");
    if (!Legendary::run(exe, args)) return R::ErrorInstalacion;
    const auto after = Legendary::list(exe, true);
    if (after)
        for (const auto& entry : *after)
            if (entry.id == juego.id && !entry.dlc && mismaRuta(entry.path, target) &&
                !entry.executable.empty() && !entry.executable.is_absolute() &&
                fs::is_regular_file(target / entry.executable))
            {
                // La exportación es opcional. El booter verifica el registro en cada PC.
                EpicLibrary::exportOnce(exe, juego.id, target);
                return R::Exito;
            }
    return R::InstalacionIncompleta;
}
