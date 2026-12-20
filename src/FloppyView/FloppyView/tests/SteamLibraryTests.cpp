#include "Adapters/Steam/Installer/SteamLibrary.hpp"
#include <cassert>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;
using R = ResultadoCreacion;

int main(int argc, char** argv)
{
    if (argc != 2 || !fs::create_directory(argv[1])) return 1;
    const SteamLibrary library(argv[1], "504230");
    const auto apps = library.library() / "steamapps";
    const auto target = apps / "common" / "Celeste";
    const auto manifest = "appmanifest_504230.acf";
    const auto metadata = library.staging() / "steamapps";
    assert(library.prepare(0) == R::Exito);
    fs::create_directory(metadata);
    auto write = [&](const char* name, int state) {
        std::ofstream(metadata / manifest) << "\"AppState\"\n{\n\"appid\" \"504230\"\n"
            << "\"installdir\" \"" << name << "\"\n\"StateFlags\" \"" << state << "\"\n}\n";
    };
    write("Celeste", 4);
    assert(library.publish() == R::InstalacionIncompleta);
    std::ofstream(library.staging() / "game.test") << "payload";
    write("Celeste", 2);
    assert(library.publish() == R::InstalacionIncompleta);
    write("../outside", 4);
    assert(library.publish() == R::InstalacionIncompleta);
    fs::create_directory(apps / "common" / "Existing");
    write("Existing", 4);
    assert(library.publish() == R::ConflictoBiblioteca);
    assert(!fs::exists(apps / manifest));
    write("Celeste", 4);
    assert(library.publish() == R::Exito);
    assert(fs::exists(target / "game.test") && fs::exists(apps / manifest));
    assert(!fs::exists(target / "steamapps"));
    assert(library.prepare(0) == R::ConflictoBiblioteca);
    std::cout << "SteamLibrary tests passed\n";
}
