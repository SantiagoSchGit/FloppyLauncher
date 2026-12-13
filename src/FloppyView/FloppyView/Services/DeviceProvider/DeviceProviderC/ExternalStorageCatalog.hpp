#pragma once

#include <vector>

#include "ExternalStorage.hpp"

class ExternalStorageCatalog
{
public:
    std::vector<ExternalStorage> obtenerMemorias() const;
};
