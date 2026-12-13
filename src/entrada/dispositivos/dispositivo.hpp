#pragma once

#include <map>
#include <string>

#include "../../memorias/ExternalStorageCatalog.hpp"

class ApplicationController;

class MonitorDispositivos
{
public:
    void actualizar(ApplicationController& aplicacion);

private:
    ExternalStorageCatalog catalogo_;
    std::map<std::wstring, ExternalStorage> unidadesActuales_;
};
