using FloppyView.Repositories.Games;
using FloppyView.Services.GameSync;
using FloppyView.Common;
using FloppyView.View;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Navigation;
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace FloppyView
{
    public sealed partial class SelectGame : Page, IPageTitleProvider
    {
        public string PageTitle => "Seleccionar juego";

        public List<GameViewModel> GamesList { get; set; } = new List<GameViewModel>();
        private CancellationTokenSource? pending;
        private int loadVersion;
        private bool synchronizing;
        private IReadOnlyList<Game>? displayed;

        public SelectGame()
        {
            InitializeComponent();
            NavigationCacheMode = NavigationCacheMode.Enabled;
            Filters.Changed += async typing => await RefreshAsync(typing, true);
            Pager.Changed += async (number, size) =>
            {
                Filters.Model.PageSize = size;
                Filters.Model.PageNumber = number;
                await RefreshAsync(false, true);
            };
            Loaded += LoadGames;
            Unloaded += (_, _) =>
            {
                loadVersion++;
                pending?.Cancel();
            };
        }

        private async void LoadGames(object sender, RoutedEventArgs e)
        {
            int version = ++loadVersion;
            var services = ServiceLocator.Instance;
            synchronizing = true;
            CatalogProgress.IsActive = true;
            try
            {
                try
                {
                    var platforms = await services.Games.GetPlatformsAsync();
                    if (version != loadVersion) return;
                    Filters.SetPlatforms(platforms);
                    await RefreshAsync(false, false);
                }
                catch (Microsoft.Data.Sqlite.SqliteException ex) { Debug.WriteLine(ex.Message); }
                if (version != loadVersion) return;
                var result = await services.GameSync.SyncAsync();
                if (version != loadVersion) return;
                var updated = await services.Games.GetPlatformsAsync();
                if (version != loadVersion) return;
                synchronizing = false;
                Filters.SetPlatforms(updated);
                await RefreshAsync(false, false);
                if (version == loadVersion && result != SyncResult.Success && IsLoaded)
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
            finally
            {
                if (version == loadVersion)
                {
                    synchronizing = false;
                    CatalogProgress.IsActive = false;
                }
            }
        }

        private async Task RefreshAsync(bool typing, bool resetScroll)
        {
            pending?.Cancel();
            using var request = new CancellationTokenSource();
            pending = request;
            Pager.IsEnabled = false;
            try
            {
                if (typing) await Task.Delay(300, request.Token);
                var page = await ServiceLocator.Instance.Games.FindAsync(Filters.Model.CreateQuery(), request.Token);
                request.Token.ThrowIfCancellationRequested();
                resetScroll |= Filters.Model.PageNumber != page.PageNumber;
                Filters.Model.PageNumber = page.PageNumber;
                Filters.Model.TotalResults = page.TotalResults;
                Pager.Update(page);
                Pager.IsEnabled = page.TotalResults > 0;
                int first = (page.PageNumber - 1) * page.PageSize + 1;
                bool loading = synchronizing && page.TotalResults == 0;
                ResultCount.Text = loading ? "Cargando juegos…" :
                    page.TotalPages > 1 ? $"{first:N0}–{first + page.Games.Count - 1:N0} de {page.TotalResults:N0} juegos" :
                    page.TotalResults == 1 ? "1 juego" : $"{page.TotalResults:N0} juegos";
                EmptyMessage.Visibility = !loading && page.TotalResults == 0 ? Visibility.Visible : Visibility.Collapsed;
                if (displayed == null || !page.Games.SequenceEqual(displayed))
                {
                    ShowGames(page);
                    displayed = page.Games;
                }
                if (resetScroll) ResultsScroll.ChangeView(null, 0, null, true);
            }
            catch (OperationCanceledException) when (request.IsCancellationRequested) { }
            catch (Exception ex)
            {
                if (!request.IsCancellationRequested)
                {
                    ResultCount.Text = "No se pudo consultar el catálogo.";
                    (Application.Current as App)?.MainWindow?.ShowInfoBar(ex.Message, InfoBarSeverity.Error);
                }
            }
            finally
            {
                if (pending == request) pending = null;
            }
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
                if (index >= 0 && index < GamesList.Count)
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
