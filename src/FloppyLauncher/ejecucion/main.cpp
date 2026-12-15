#include <iostream>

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

    return ejecutarBucleMensajes(aplicacion);
}
