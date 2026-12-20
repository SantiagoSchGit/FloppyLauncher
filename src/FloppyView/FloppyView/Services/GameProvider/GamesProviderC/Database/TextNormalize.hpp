#pragma once

#include <string>

// Minúsculas invariantes, sin marcas combinantes y con espacios compactados.
// C# repite la misma secuencia (NFKD, quitar Mn, ToLowerInvariant).
std::string normalizarNombre(const std::string& utf8);
