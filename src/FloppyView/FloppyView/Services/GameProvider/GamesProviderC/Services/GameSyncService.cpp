#include "GameSyncService.hpp"
#include "../CatalogSyncCodes.hpp"

GameSyncService::GameSyncService(std::vector<std::unique_ptr<IGameCatalogProvider>> proveedores,
    std::unique_ptr<IGameRepository> repositorio)
    : proveedores_(std::move(proveedores)), repositorio_(std::move(repositorio)) {}

EstadoConsulta GameSyncService::aplicar(IGameCatalogProvider& proveedor, bool instalados)
{
    ResultadoConsulta resultado;
    try
    {
        if (!proveedor.estaDisponible()) resultado.estado = EstadoConsulta::NoDisponible;
        else resultado = instalados ? proveedor.consultarInstalados() : proveedor.consultarBiblioteca();
    }
    catch (...) { resultado.estado = EstadoConsulta::Fallo; }

    if (resultado.estado == EstadoConsulta::Exito)
    {
        for (const auto& juego : resultado.juegos)
            if (juego.id.empty() || juego.nombre.empty()) resultado.estado = EstadoConsulta::Parcial;
    }
    const auto origen = proveedor.origen();
    const bool completa = resultado.estado == EstadoConsulta::Exito;
    if (completa || resultado.estado == EstadoConsulta::Parcial)
    {
        if (instalados)
            repositorio_->reconciliarInstalados(origen, resultado.cuenta, resultado.juegos, completa);
        else
            repositorio_->reconciliarBiblioteca(origen, resultado.cuenta, resultado.juegos, completa);
    }
    repositorio_->registrarSincronizacion(origen, resultado.cuenta,
        instalados ? "installed" : "library", resultado.estado, resultado.juegos.empty());
    return resultado.estado;
}

int GameSyncService::sincronizar()
{
    bool datos = false, incompleto = false;
    for (bool local : {true, false})
    {
        for (const auto& proveedor : proveedores_)
        {
            const auto estado = aplicar(*proveedor, local);
            datos |= estado == EstadoConsulta::Exito || estado == EstadoConsulta::Parcial;
            incompleto |= estado == EstadoConsulta::Fallo || estado == EstadoConsulta::Parcial;
        }
    }
    if (!datos) return ErrorProveedores;
    return incompleto ? SincronizacionParcial : SincronizacionExitosa;
}
