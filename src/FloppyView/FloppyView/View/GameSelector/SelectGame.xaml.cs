using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.WinUI.Helpers;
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
            try
            {
                GamesList = await Task.Run(ServiceLocator.Instance.GamesProvider.GetGames);
                ItemsRepeater.ItemsSource = GamesList;
            }
            catch (Exception ex)
            {
                (Application.Current as App)?.MainWindow?.ShowInfoBar(ex.Message, InfoBarSeverity.Error);
            }
            finally { CatalogProgress.IsActive = false; }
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
