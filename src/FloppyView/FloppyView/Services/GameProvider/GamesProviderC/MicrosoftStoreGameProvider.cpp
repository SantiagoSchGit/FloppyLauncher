#include "MicrosoftStoreGameProvider.hpp"

#include <filesystem>
#include <string>

#include <objbase.h>

#define _SILENCE_EXPERIMENTAL_COROUTINE_DEPRECATION_WARNINGS
#include <winrt/base.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Management.Deployment.h>

#include "../../../Common/logger/Logger.hpp"

#pragma comment(lib, "runtimeobject.lib")

namespace
{
    namespace fs = std::filesystem;

    fs::path encontrarImagen(const fs::path& instalacion)
    {
        const fs::path candidatos[] = {
            instalacion / L"Assets" / L"StoreLogo.png",
            instalacion / L"Assets" / L"Square150x150Logo.png",
            instalacion / L"Assets" / L"Square44x44Logo.png",
            instalacion / L"Assets" / L"Logo.png"
        };

        for (const fs::path& candidato : candidatos)
        {
            if (fs::is_regular_file(candidato))
            {
                return candidato;
            }
        }

        return {};
    }
}

std::string MicrosoftStoreGameProvider::origen() const
{
    return "microsoft_store";
}

bool MicrosoftStoreGameProvider::estaDisponible() const
{
    return true;
}

ResultadoConsulta MicrosoftStoreGameProvider::consultarInstalados() const
{
    bool completo = true;
    std::vector<JuegoLocal> juegos;
    bool inicializadoPorProveedor = false;

    try
    {
        APTTYPE tipoApartamento{};
        APTTYPEQUALIFIER calificadorApartamento{};
        const HRESULT estadoApartamento = CoGetApartmentType(
            &tipoApartamento,
            &calificadorApartamento
        );

        if (estadoApartamento == CO_E_NOTINITIALIZED)
        {
            winrt::init_apartment();
            inicializadoPorProveedor = true;
        }
        else
        {
            winrt::check_hresult(estadoApartamento);
        }

        winrt::Windows::Management::Deployment::PackageManager
            packageManager;

        for (const auto& paquete :
             packageManager.FindPackagesForUser(L""))
        {
            if (paquete.IsFramework())
            {
                continue;
            }

            // Algunos paquetes instalados son recursos o componentes
            // internos y no exponen ninguna aplicación ejecutable.
            const auto aplicaciones = paquete.GetAppListEntries();

            if (aplicaciones.Size() == 0)
            {
                continue;
            }

            const auto id = paquete.Id();
            const fs::path instalacion(
                paquete.InstalledLocation().Path().c_str()
            );

            const auto aplicacion = aplicaciones.GetAt(0);
            const auto informacionAplicacion =
                aplicacion.AppInfo();

            JuegoLocal juego;
            juego.microsoftPackageFamilyName =
                winrt::to_string(id.FamilyName());
            juego.microsoftApplicationId =
                winrt::to_string(informacionAplicacion.Id());
            juego.id =
                juego.microsoftPackageFamilyName +
                "!" +
                juego.microsoftApplicationId;
            juego.nombre = winrt::to_string(
                aplicacion.DisplayInfo().DisplayName()
            );

            if (juego.nombre.empty())
            {
                juego.nombre = winrt::to_string(id.Name());
            }

            juego.origen = "microsoft_store";
            juego.rutaInstalacion = instalacion;
            juego.rutaImagen = encontrarImagen(instalacion);
            juego.instalado = true;

            juegos.push_back(std::move(juego));
        }

    }
    catch (const winrt::hresult_error& error)
    {
        completo = false;
        Logger::error(
            "No se pudo enumerar Microsoft Store: " +
            winrt::to_string(error.message())
        );
    }

    if (inicializadoPorProveedor)
    {
        winrt::uninit_apartment();
    }

    return {completo ? EstadoConsulta::Exito : EstadoConsulta::Parcial, {}, std::move(juegos)};
}
