using FloppyView.Repositories.Games;
using FloppyView.Services.GameSync;
using FloppyView.Common;
using FloppyView.View;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Navigation;
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Text;

namespace FloppyView
{
    public sealed partial class SelectGame : Page, IPageTitleProvider
    {
        public string PageTitle => "Seleccionar juego";

        public List<GameViewModel> GamesList { get; set; } = new List<GameViewModel>();
        public SelectGame()
        {
            InitializeComponent();
            Loaded += LoadGames;
        }

        private async void LoadGames(object sender, RoutedEventArgs e)
        {
            Loaded -= LoadGames;
            var services = ServiceLocator.Instance;
            try
            {
                // El selector aún no tiene botones de paginación. Mantener accesible todo el catálogo.
                var query = new GameQuery(PageSize: int.MaxValue);
                GamePage? cached = null;
                try { cached = await services.Games.FindAsync(query); }
                catch (Microsoft.Data.Sqlite.SqliteException ex) when (ex.SqliteErrorCode == 1)
                {
                    // El escritor puede estar creando el esquema en otra ventana.
                    Debug.WriteLine(ex.Message);
                }
                if (cached is { TotalResults: > 0 })
                {
                    ShowGames(cached);
                    CatalogProgress.IsActive = false;
                }
                var result = await services.GameSync.SyncAsync();
                if (result is SyncResult.Success or SyncResult.Partial)
                {
                    var updated = await services.Games.FindAsync(query);
                    if (cached is null || !updated.Games.SequenceEqual(cached.Games)) ShowGames(updated);
                }
                if (result != SyncResult.Success && IsLoaded)
                {
                    var message = result switch
                    {
                        SyncResult.Partial => "Algunas bibliotecas no se pudieron actualizar.",
                        SyncResult.DatabaseError => "No se pudo actualizar la base de datos del catálogo.",
                        SyncResult.Busy => "Otra sincronización está en curso.",
                        _ => "No se pudo sincronizar el catálogo. Se conservan los datos anteriores."
                    };
                    (Application.Current as App)?.MainWindow?.ShowInfoBar(message, InfoBarSeverity.Warning);
                }
            }
            catch (Exception ex)
            {
                (Application.Current as App)?.MainWindow?.ShowInfoBar(ex.Message, InfoBarSeverity.Error);
            }
            finally { CatalogProgress.IsActive = false; }
        }

        private void ShowGames(GamePage page)
        {
            GamesList = page.Games.Select(game => new GameViewModel
            {
                GameId = game.Id, AccountId = game.AccountId, GameName = game.Name,
                Launcher = game.Platform, Installed = game.Installed,
                EstimatedInstallSizeMb = game.InstalledSizeMb, StoreSpaceMb = game.StoreSizeMb,
                MicrosoftPackageFamilyName = game.PackageFamily,
                MicrosoftApplicationId = game.ApplicationId
            }).ToList();
            ItemsRepeater.ItemsSource = GamesList;
        }

        private void GameCardView_Tapped(object sender, TappedRoutedEventArgs e)
        {
            if (sender is GameCardView card)
            {
                int index = ItemsRepeater.GetElementIndex(card);
                if (index >= 0)
                {

                    Frame.Navigate(typeof(SelectDevice), GamesList[index]);
                }
            }
        }

        private void BackButton_Click(object sender, RoutedEventArgs e)
        {
            if (Frame.CanGoBack)
            {
                Frame.GoBack();
            }
        }

    }
}
