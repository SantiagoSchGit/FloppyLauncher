using System;
using System.Runtime.InteropServices;

namespace FloppyView.Services.DeviceProvider
{
    // Debe mantener el orden y los tipos del struct ExternalStorage nativo.
    [StructLayout(LayoutKind.Sequential)]
    internal struct ExternalStorage
    {
        public IntPtr ruta;
        public IntPtr nombre;
        public ulong capacidadTotalBytes;
        public ulong espacioLibreBytes;
    }
}
