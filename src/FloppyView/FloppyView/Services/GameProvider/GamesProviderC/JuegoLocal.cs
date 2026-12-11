using System.Runtime.InteropServices;

namespace FloppyView.Services.GameProvider
{
    // Debe coincidir con el struct nativo: int y dos punteros, en ese orden.
    // IntPtr mantiene la estructura blittable para el retorno de P/Invoke.
    [StructLayout(LayoutKind.Sequential)]
    public struct JuegoLocal
    {
        public int id;
        public IntPtr nombre;
        public IntPtr origen;
    }
}
