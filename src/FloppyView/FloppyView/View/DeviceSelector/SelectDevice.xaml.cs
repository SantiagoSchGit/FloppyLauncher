using CommunityToolkit.WinUI.Helpers;
using FloppyView.Common;
using FloppyView.View;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Navigation;
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Text;

namespace FloppyView
{
    public sealed partial class SelectDevice : Page, IPageTitleProvider
    {
        public string PageTitle => "Seleccionar memoria";

        public List<DeviceViewModel> DeviceList { get; set; } = new List<DeviceViewModel>();
        public GameViewModel? SelectedGame { get; set; } = null;

        public SelectDevice()
        {
            DeviceList = FloppyView.Common.ServiceLocator.Instance.DeviceProvider.GetDevices();
            InitializeComponent();
        }

        private void DeviceCardView_Tapped(object sender, TappedRoutedEventArgs e)
        {
            if (sender is DeviceCardView card)
            {
                int index = ItemsRepeater.GetElementIndex(card);
                if (index >= 0)
                {
                    Debug.WriteLine($"Tarjeta seleccionada: índice {index}, dispositivo {DeviceList[index].DeviceName}");
                    Debug.WriteLine($"Juego en uso: {SelectedGame?.GameName}");
                    if (SelectedGame is not null)
                    {
                        int result = ServiceLocator.Instance.FloppyWriter.writeFloppy(SelectedGame, DeviceList[index]);
                        Debug.WriteLine($"Resultado de escritura: {result}");

                        MostrarResultadoCreacion(result, SelectedGame);

                        if (result == 0) {
                            Frame.Navigate(typeof(MainPage));
                        }

                    }
                }
            }
        }

        private static void MostrarResultadoCreacion(int result, GameViewModel juego)
        {
            var mainWindow = (Application.Current as App)?.MainWindow;
            if (mainWindow is null)
            {
                return;
            }

            switch (result)
            {
                case 0:
                    mainWindow.ShowInfoBar(
                        $"Juego {juego.GameName} creado con éxito.",
                        InfoBarSeverity.Success,
                        "Creación completada");
                    break;
                case 1:
                    mainWindow.ShowInfoBar(
                        "La memoria seleccionada ya no está disponible.",
                        InfoBarSeverity.Error,
                        "Memoria no disponible");
                    break;
                case 2:
                    mainWindow.ShowInfoBar(
                        "No se pudieron reemplazar game.json o game.floppy.",
                        InfoBarSeverity.Error,
                        "No se pudieron reemplazar los archivos");
                    break;
                case 3:
                    mainWindow.ShowInfoBar(
                        "No se pudieron escribir los archivos en la memoria.",
                        InfoBarSeverity.Error,
                        "Error de escritura");
                    break;
                case -1:
                    mainWindow.ShowInfoBar(
                        $"No hay un generador configurado para {juego.Launcher}.",
                        InfoBarSeverity.Error,
                        "Origen no compatible");
                    break;
                default:
                    mainWindow.ShowInfoBar(
                        $"El módulo de creación devolvió el código {result}.",
                        InfoBarSeverity.Error,
                        "No se pudo crear");
                    break;
            }
        }

        protected override void OnNavigatedTo(NavigationEventArgs e)
        {
            base.OnNavigatedTo(e);
            if (e.Parameter is GameViewModel game)
            {
                SelectedGame = game;
                Debug.WriteLine($"Juego seleccionado: {SelectedGame.GameName}");
            }
        }

        private void BackButton_Click(object sender, RoutedEventArgs e)
        {
            if(Frame.CanGoBack)
            {
                Frame.GoBack();
            }
        }
    }
}
