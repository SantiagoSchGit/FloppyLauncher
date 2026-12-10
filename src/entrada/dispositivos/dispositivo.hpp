#pragma once

#include <windows.h>

class ApplicationController;

void manejarCambioDispositivo(
    WPARAM evento,
    LPARAM datos,
    ApplicationController& aplicacion
);
