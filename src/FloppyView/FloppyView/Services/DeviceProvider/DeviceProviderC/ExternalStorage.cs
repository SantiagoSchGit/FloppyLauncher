using System;
using System.Runtime.InteropServices;

namespace FloppyView.Services.DeviceProvider
{
    // Debe mantener el orden y los tipos del struct ExternalStorage nativo.
    [StructLayout(LayoutKind.Sequential)]
    internal struct ExternalStorage : IDisposable
    {
        public IntPtr ruta;
        public IntPtr nombre;
        public ulong capacidadTotalBytes;
        public ulong espacioLibreBytes;

        public ExternalStorage(DeviceViewModel memoria)
        {
            ruta = Marshal.StringToHGlobalUni(memoria.DevicePath ?? string.Empty);
            nombre = Marshal.StringToHGlobalUni(memoria.DeviceName ?? string.Empty);
            capacidadTotalBytes = (ulong)Math.Max(0, memoria.FreeSpace + memoria.UsedSpace) * 1024UL * 1024UL;
            espacioLibreBytes = (ulong)Math.Max(0, memoria.FreeSpace) * 1024UL * 1024UL;
        }

        public void Dispose()
        {
            Free(ref ruta);
            Free(ref nombre);
        }

        private static void Free(ref IntPtr value)
        {
            if (value != IntPtr.Zero)
            {
                Marshal.FreeHGlobal(value);
                value = IntPtr.Zero;
            }
        }
    }
}
