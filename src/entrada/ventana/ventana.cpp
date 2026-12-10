#include <windows.h>

#include "../../aplicacion/ApplicationController.hpp"
#include "../dispositivos/dispositivo.hpp"
#include "ventana.hpp"

#pragma comment(lib, "user32.lib")

namespace
{
    constexpr wchar_t NOMBRE_CLASE_VENTANA[] =
        L"FloppyLauncher.EventWindow";

    ApplicationController* obtenerAplicacion(HWND ventana)
    {
        return reinterpret_cast<ApplicationController*>(
            GetWindowLongPtrW(ventana, GWLP_USERDATA)
        );
    }

    LRESULT CALLBACK WndProc(
        HWND ventana,
        UINT mensaje,
        WPARAM wParam,
        LPARAM lParam
    )
    {
        switch (mensaje)
        {
        case WM_NCCREATE:
        {
            auto* datosCreacion =
                reinterpret_cast<CREATESTRUCTW*>(lParam);

            SetWindowLongPtrW(
                ventana,
                GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(
                    datosCreacion->lpCreateParams
                )
            );

            return TRUE;
        }

        case WM_DEVICECHANGE:
        {
            ApplicationController* aplicacion =
                obtenerAplicacion(ventana);

            if (aplicacion != nullptr)
            {
                manejarCambioDispositivo(
                    wParam,
                    lParam,
                    *aplicacion
                );
            }

            return TRUE;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcW(
                ventana,
                mensaje,
                wParam,
                lParam
            );
        }
    }
}

int ejecutarBucleMensajes(ApplicationController& aplicacion)
{
    HINSTANCE instancia = GetModuleHandleW(nullptr);

    WNDCLASSW claseVentana{};
    claseVentana.lpfnWndProc = WndProc;
    claseVentana.hInstance = instancia;
    claseVentana.lpszClassName = NOMBRE_CLASE_VENTANA;

    if (!RegisterClassW(&claseVentana))
    {
        if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        {
            return 1;
        }
    }

    // No usamos WS_VISIBLE: la ventana permanece invisible.
    HWND ventana = CreateWindowExW(
        0,
        NOMBRE_CLASE_VENTANA,
        L"Floppy Launcher",
        WS_OVERLAPPED,
        0,
        0,
        0,
        0,
        nullptr,
        nullptr,
        instancia,
        &aplicacion
    );

    if (ventana == nullptr)
    {
        return 1;
    }

    MSG mensaje{};
    BOOL resultado;

    while ((resultado = GetMessageW(&mensaje, nullptr, 0, 0)) > 0)
    {
        TranslateMessage(&mensaje);
        DispatchMessageW(&mensaje);
    }

    if (resultado == -1)
    {
        return 1;
    }

    return static_cast<int>(mensaje.wParam);
}
