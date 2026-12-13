using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace FloppyView.Services.DeviceProvider
{
    internal class DeviceProviderC : IDeviceProvider
    {
        private const ulong Megabyte = 1024UL * 1024UL;

        [DllImport("ExternalStorageCatalog.dll", EntryPoint = "obtenerCantidadDispositivos", CallingConvention = CallingConvention.Cdecl)]
        private static extern int ObtenerCantidadDispositivos();

        [DllImport("ExternalStorageCatalog.dll", EntryPoint = "copiarDispositivos", CallingConvention = CallingConvention.Cdecl)]
        private static extern int CopiarDispositivos([Out] ExternalStorage[] destino, int capacidad);

        public List<DeviceViewModel> GetDevices()
        {
            int cantidad = ObtenerCantidadDispositivos();
            if (cantidad <= 0)
            {
                return new List<DeviceViewModel>();
            }

            ExternalStorage[] dispositivosNativos = new ExternalStorage[cantidad];
            int copiados = CopiarDispositivos(dispositivosNativos, dispositivosNativos.Length);
            List<DeviceViewModel> dispositivos = new List<DeviceViewModel>(copiados);

            for (int i = 0; i < copiados; i++)
            {
                ExternalStorage dispositivo = dispositivosNativos[i];
                ulong espacioLibreMb = dispositivo.espacioLibreBytes / Megabyte;
                ulong espacioUsadoMb = dispositivo.capacidadTotalBytes >= dispositivo.espacioLibreBytes
                    ? (dispositivo.capacidadTotalBytes - dispositivo.espacioLibreBytes) / Megabyte
                    : 0;

                dispositivos.Add(new DeviceViewModel
                {
                    DeviceName = Marshal.PtrToStringUni(dispositivo.nombre) ?? string.Empty,
                    DevicePath = Marshal.PtrToStringUni(dispositivo.ruta) ?? string.Empty,
                    FreeSpace = (int)espacioLibreMb,
                    UsedSpace = (int)espacioUsadoMb
                });
            }

            return dispositivos;
        }
    }
}
