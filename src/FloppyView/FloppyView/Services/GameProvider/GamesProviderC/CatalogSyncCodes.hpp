#pragma once

// Códigos de sincronizarCatalogo(). No cruzan excepciones por P/Invoke.
constexpr int SincronizacionExitosa = 0;
constexpr int SincronizacionParcial = 1;
constexpr int ErrorInicializacion = 2;
constexpr int ErrorBaseDeDatos = 3;
constexpr int ErrorProveedores = 4;
constexpr int SincronizacionEnCurso = 5;
