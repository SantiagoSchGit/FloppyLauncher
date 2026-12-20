#include <iostream>
#include <roapi.h>

#include "../aplicacion/ApplicationController.hpp"
#include "../entrada/ventana/ventana.hpp"
#include "../infraestructura/logger/Logger.hpp"

int main()
{
    std::cout
        << "FloppyLauncher iniciado. Esperando eventos..."
        << std::endl;

    Logger::info("FloppyLauncher iniciado.");

    ApplicationController aplicacion;

    const auto hr = RoInitialize(RO_INIT_SINGLETHREADED);
    const int result = ejecutarBucleMensajes(aplicacion);
    if (SUCCEEDED(hr)) RoUninitialize();
    return result;
}
