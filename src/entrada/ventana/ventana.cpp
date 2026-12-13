#include <windows.h>
#include <dbt.h>

#include "../../aplicacion/ApplicationController.hpp"
#include "../dispositivos/dispositivo.hpp"
#include "ventana.hpp"

#pragma comment(lib, "user32.lib")

namespace
{
    constexpr wchar_t NOMBRE_CLASE_VENTANA[] =
        L"FloppyLauncher.EventWindow";
    constexpr UINT_PTR ID_TEMPORIZADOR_DISPOSITIVOS = 1;
    constexpr UINT INTERVALO_ESCANEO_DISPOSITIVOS_MS = 1000;

    struct ContextoVentana
    {
        ApplicationController* aplicacion = nullptr;
        MonitorDispositivos monitor;
    };

    ContextoVentana* obtenerContexto(HWND ventana)
    {
        return reinterpret_cast<ContextoVentana*>(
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
            ContextoVentana* contexto = obtenerContexto(ventana);

            if (contexto != nullptr && contexto->aplicacion != nullptr)
            {
                contexto->monitor.actualizar(*contexto->aplicacion);
            }

            return TRUE;
        }

        case WM_TIMER:
        {
            if (wParam == ID_TEMPORIZADOR_DISPOSITIVOS)
            {
                ContextoVentana* contexto = obtenerContexto(ventana);
                if (contexto != nullptr && contexto->aplicacion != nullptr)
                {
                    contexto->monitor.actualizar(*contexto->aplicacion);
                }
            }

            return 0;
        }

        case WM_DESTROY:
            KillTimer(ventana, ID_TEMPORIZADOR_DISPOSITIVOS);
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
    ContextoVentana contexto{ &aplicacion };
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
        &contexto
    );

    if (ventana == nullptr)
    {
        return 1;
    }

    SetTimer(
        ventana,
        ID_TEMPORIZADOR_DISPOSITIVOS,
        INTERVALO_ESCANEO_DISPOSITIVOS_MS,
        nullptr
    );
    contexto.monitor.actualizar(aplicacion);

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
