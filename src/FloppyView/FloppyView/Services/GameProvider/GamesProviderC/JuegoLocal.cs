using System.Runtime.InteropServices;

namespace FloppyView.Services.GameProvider
{
    // Layout compartido con C++: cinco punteros wchar_t y dos enteros de 32 bits.
    [StructLayout(LayoutKind.Sequential)]
    public struct JuegoLocal : IDisposable
    {
        public IntPtr id;
        public IntPtr nombre;
        public IntPtr origen;
        public IntPtr microsoftPackageFamilyName;
        public IntPtr microsoftApplicationId;
        public int instalado;
        public int sizeMb;

        public JuegoLocal(GameViewModel juego)
        {
            id = Marshal.StringToHGlobalUni(juego.GameId ?? string.Empty);
            nombre = Marshal.StringToHGlobalUni(juego.GameName ?? string.Empty);
            origen = Marshal.StringToHGlobalUni(juego.Launcher ?? string.Empty);
            microsoftPackageFamilyName = Marshal.StringToHGlobalUni(
                juego.MicrosoftPackageFamilyName ?? string.Empty);
            microsoftApplicationId = Marshal.StringToHGlobalUni(
                juego.MicrosoftApplicationId ?? string.Empty);
            instalado = juego.Installed ? 1 : 0;
            sizeMb = checked((int)(juego.EstimatedInstallSizeMb ?? 0));
        }

        public void Dispose()
        {
            Free(ref id);
            Free(ref nombre);
            Free(ref origen);
            Free(ref microsoftPackageFamilyName);
            Free(ref microsoftApplicationId);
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
