#include "SteamInstaller.hpp"
#include "SteamCmdLocator.hpp"
#include <charconv>
#include "SteamLibrary.hpp"
#include <regex>
#include <windows.h>

namespace
{
    namespace fs = std::filesystem;
    using R = ResultadoCreacion;

    bool ejecutar(const fs::path& exe, const fs::path& carpeta,
                  const std::wstring& cuenta, const std::string& id)
    {
        std::wstring args = L"\"" + exe.wstring() + L"\" +force_install_dir \"" +
            carpeta.wstring() + L"\" +login " + cuenta + L" +app_update " +
            std::wstring(id.begin(), id.end()) + L" validate +quit";
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        // La consola de SteamCMD recibe la contraseña y Steam Guard directamente.
        if (!CreateProcessW(exe.c_str(), args.data(), nullptr, nullptr, FALSE,
                CREATE_NEW_CONSOLE, nullptr, exe.parent_path().c_str(), &startup, &process))
            return false;

        CloseHandle(process.hThread);
        DWORD code = 1;
        const bool ok = WaitForSingleObject(process.hProcess, INFINITE) == WAIT_OBJECT_0
            && GetExitCodeProcess(process.hProcess, &code) && code == 0;
        CloseHandle(process.hProcess);
        return ok;
    }

}

bool SteamInstaller::disponible(const JuegoLocal& juego) const
{
    unsigned id{};
    const auto& text = juego.id;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), id);
    return parsed.ec == std::errc{} && id && std::to_string(id) == text
        && !SteamCmdLocator::configured().empty();
}

SolicitudInstalacion SteamInstaller::solicitar(const JuegoLocal& juego, const ExternalStorage& memoria) const
{
    return {SteamLibrary(memoria.ruta, juego.id).library().wstring(),
        L"Ingres\u00e1 la contrase\u00f1a y Steam Guard en SteamCMD. Al terminar, agreg\u00e1 esta biblioteca en Steam > Configuraci\u00f3n > Almacenamiento si no figura all\u00ed.",
        L"Nombre de cuenta de Steam", {}};
}

ResultadoCreacion SteamInstaller::instalar(const JuegoLocal& juego, const ExternalStorage& memoria,
                                          const std::wstring& cuenta) const
{
    if (cuenta.empty() || cuenta.size() > 128 ||
        !std::regex_match(cuenta, std::wregex(L"[a-zA-Z0-9_.@-]+"))) return R::DatosInvalidos;
    const auto exe = SteamCmdLocator::configured();
    if (exe.empty()) return R::NoDisponible;
    const SteamLibrary library(memoria.ruta, juego.id);
    wchar_t before[64]{}, after[64]{};
    if (!GetVolumeNameForVolumeMountPointW(memoria.ruta.c_str(), before, 64))
        return R::MemoriaNoDisponible;
    const auto status = library.prepare(juego.sizeMb);
    if (status != R::Exito) return status;
    if (!ejecutar(exe, library.staging(), cuenta, juego.id)) return R::ErrorInstalacion;
    if (!GetVolumeNameForVolumeMountPointW(memoria.ruta.c_str(), after, 64) || wcscmp(before, after))
        return R::MemoriaNoDisponible;
    return library.publish();
}