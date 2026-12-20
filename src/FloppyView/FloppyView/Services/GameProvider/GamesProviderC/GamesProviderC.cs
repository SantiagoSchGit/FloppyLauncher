using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;

namespace FloppyView.Services.GameProvider
{
    class GamesProviderC : IGamesProvider
    {
        [DllImport("prueba.dll", EntryPoint = "obtenerCantidadJuegos", CallingConvention = CallingConvention.Cdecl)]
        private static extern int ObtenerCantidadJuegos();

        [DllImport("prueba.dll", EntryPoint = "copiarJuegos", CallingConvention = CallingConvention.Cdecl)]
        private static extern int CopiarJuegos([Out] JuegoLocal[] destino, int capacidad);

        [DllImport("prueba.dll", EntryPoint = "obtenerEspacioTiendaMb", ExactSpelling = true,
            CharSet = CharSet.Unicode, CallingConvention = CallingConvention.Cdecl)]
        private static extern int GetStoreSpaceMb(string launcher, string id);

        public async Task LoadStorageAsync(GameViewModel game)
        {
            if (game.EstimatedInstallSizeMb.HasValue || game.StoreSpaceMb.HasValue) return;
            string launcher = game.Launcher, id = game.GameId;
            int mb = await Task.Run(() => GetStoreSpaceMb(launcher, id));
            if (mb > 0) game.StoreSpaceMb = mb;
        }

        public List<GameViewModel> GetGames()
        {
            int cantidad = ObtenerCantidadJuegos();
            if (cantidad <= 0)
            {
                return new List<GameViewModel>();
            }

            JuegoLocal[] juegosNativos = new JuegoLocal[cantidad];
            int copiados = CopiarJuegos(juegosNativos, juegosNativos.Length);
            List<GameViewModel> games = new List<GameViewModel>(copiados);

            for (int i = 0; i < copiados; i++)
            {
                JuegoLocal juego = juegosNativos[i];
                games.Add(new GameViewModel
                {
                    GameId = Marshal.PtrToStringUni(juego.id) ?? string.Empty,
                    GameName = Marshal.PtrToStringUni(juego.nombre) ?? string.Empty,
                    Launcher = Marshal.PtrToStringUni(juego.origen) ?? string.Empty,
                    MicrosoftPackageFamilyName = Marshal.PtrToStringUni(juego.microsoftPackageFamilyName) ?? string.Empty,
                    MicrosoftApplicationId = Marshal.PtrToStringUni(juego.microsoftApplicationId) ?? string.Empty,
                    Installed = juego.instalado != 0,
                    EstimatedInstallSizeMb = juego.sizeMb > 0 ? juego.sizeMb : null
                });
            }

            Debug.WriteLine($"Cantidad de juegos copiados: {copiados}");

            return games;
        }
    }
}
