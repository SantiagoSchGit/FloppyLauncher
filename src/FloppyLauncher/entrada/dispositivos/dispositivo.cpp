#include "dispositivo.hpp"

#include <string>
#include <utility>
#include <vector>

#include "../../aplicacion/ApplicationController.hpp"
#include "../../infraestructura/logger/Logger.hpp"

namespace
{
    std::string etiquetaUnidad(const std::wstring& ruta)
    {
        if (ruta.empty())
        {
            return "unidad desconocida";
        }

        return std::string(1, static_cast<char>(ruta[0])) + ":\\";
    }

    std::string describirUnidad(const UnidadDetectada& unidad)
    {
        return etiquetaUnidad(unidad.ruta) + " (" +
            std::to_string(unidad.capacidadTotalBytes) + " bytes)";
    }
}

void MonitorDispositivos::actualizar(ApplicationController& aplicacion)
{
    std::map<std::wstring, UnidadDetectada> unidadesNuevas;
    std::vector<std::wstring> pendientes;

    for (UnidadDetectada& unidad : escaner_.obtenerUnidades())
    {
        const auto anterior = unidadesActuales_.find(unidad.ruta);

        if (anterior == unidadesActuales_.end())
        {
            Logger::info("Unidad conectada: " + describirUnidad(unidad));
            pendientes.push_back(unidad.ruta);
        }
        else if (anterior->second.capacidadTotalBytes != unidad.capacidadTotalBytes ||
                 (anterior->second.numeroSerie != 0 && unidad.numeroSerie != 0 &&
                  anterior->second.numeroSerie != unidad.numeroSerie))
        {
            Logger::info(
                "Cambio de medio o capacidad en " + etiquetaUnidad(unidad.ruta) +
                ". Antes: " +
                std::to_string(anterior->second.capacidadTotalBytes) +
                " bytes; ahora: " +
                std::to_string(unidad.capacidadTotalBytes) + " bytes."
            );
            pendientes.push_back(unidad.ruta);
        }

        const std::wstring ruta = unidad.ruta;
        unidadesNuevas.emplace(ruta, std::move(unidad));
    }

    for (const auto& [ruta, unidadAnterior] : unidadesActuales_)
    {
        if (unidadesNuevas.find(ruta) == unidadesNuevas.end())
        {
            Logger::info("Unidad desconectada: " + describirUnidad(unidadAnterior));
        }
    }

    // ShellExecute y los diálogos pueden despachar otro WM_DEVICECHANGE.
    unidadesActuales_ = std::move(unidadesNuevas);
    for (const auto& ruta : pendientes) aplicacion.procesarUnidad(ruta);
}
