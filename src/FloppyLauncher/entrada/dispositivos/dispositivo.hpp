#pragma once

#include <map>
#include <string>

#include "RemovableDeviceScanner.hpp"

class ApplicationController;

class MonitorDispositivos
{
public:
    void actualizar(ApplicationController& aplicacion);

private:
    RemovableDeviceScanner escaner_;
    std::map<std::wstring, UnidadDetectada> unidadesActuales_;
};
