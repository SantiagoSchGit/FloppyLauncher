using CommunityToolkit.WinUI.Helpers;
using FloppyView.Common;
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
    public sealed partial class SelectDevice : Page
    {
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
                        ServiceLocator.Instance.FloppyWriter.writeFloppy(SelectedGame, DeviceList[index]);
                    }
                }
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
