using FloppyView.Services.DeviceProvider;
using FloppyView.Services.GameProvider;
using System.Runtime.InteropServices;

namespace FloppyView.Services.FloppyWriter.FloppyWriterC
{
    internal class FloppyWriterC : IFloppyWriter
    {
        [DllImport("ExternalStorageCatalog.dll", EntryPoint = "floppyCreateDll", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
        private static extern int floppyCreateDll(JuegoLocal juego, ExternalStorage memoria);

        public int writeFloppy(GameViewModel juego, DeviceViewModel memoria)
        {
            using JuegoLocal juegoLocal = new JuegoLocal(juego);
            using ExternalStorage externalStorage = new ExternalStorage(memoria);
            int resultado = floppyCreateDll(juegoLocal, externalStorage);
            System.Diagnostics.Debug.WriteLine($"Resultado de creación: {resultado}");
            return resultado;
        }
    }
}
