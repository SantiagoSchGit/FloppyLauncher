using FloppyView.Common;
using FloppyView.View;
using FloppyView.Services.FloppyWriter;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Navigation;

namespace FloppyView
{
    public sealed partial class SelectDevice : Page, IPageTitleProvider
    {
        private readonly IFloppyWriter writer = ServiceLocator.Instance.FloppyWriter;
        private bool busy;
        public string PageTitle => "Seleccionar memoria";
        public List<DeviceViewModel> DeviceList { get; } = ServiceLocator.Instance.DeviceProvider.GetDevices();
        public GameViewModel? SelectedGame { get; private set; }

        public SelectDevice() => InitializeComponent();

        protected override void OnNavigatedTo(NavigationEventArgs e)
        {
            base.OnNavigatedTo(e);
            SelectedGame = e.Parameter as GameViewModel;
            InstallGameCheckBox.IsChecked = false;
            UpdateAvailability();
        }

        private void UpdateAvailability()
        {
            bool available = SelectedGame is { } game && writer.CanInstall(game);
            InstallGameCheckBox.IsEnabled = available;
            if (!available) InstallGameCheckBox.IsChecked = false;
            ToolTipService.SetToolTip(InstallGameCheckBox, available
                ? "Instalar el juego en la memoria seleccionada."
                : "No hay un instalador disponible o configurado para este juego.");
        }

        private async void DeviceCardView_Tapped(object sender, TappedRoutedEventArgs e)
        {
            if (busy || SelectedGame is not { } game || sender is not DeviceCardView card)
                return;
            int index = ItemsRepeater.GetElementIndex(card);
            if (index < 0 || index >= DeviceList.Count) return;

            int? result;
            busy = true;
            IsEnabled = false;
            BusyIndicator.IsActive = true;
            try
            {
                result = await writer.CreateAsync(game, DeviceList[index],
                    InstallGameCheckBox.IsChecked == true, prompt => ConfirmAsync(game, prompt));
            }
            catch (Exception ex)
            {
                (Application.Current as App)?.MainWindow?.ShowInfoBar(
                    ex.Message, InfoBarSeverity.Error, "No se pudo completar la creación");
                return;
            }
            finally
            {
                busy = false;
                IsEnabled = true;
                BusyIndicator.IsActive = false;
                UpdateAvailability();
            }

            if (result is null) return;
            MostrarResultadoCreacion(result.Value, game);
            if (result == 0) Frame.Navigate(typeof(MainPage));
        }

        private async Task<string?> ConfirmAsync(GameViewModel game, InstallPrompt prompt)
        {
            var size = new TextBlock { TextWrapping = TextWrapping.Wrap, DataContext = game };
            size.SetBinding(TextBlock.TextProperty, new Microsoft.UI.Xaml.Data.Binding
            {
                Path = new PropertyPath(nameof(GameViewModel.InstallSizeText))
            });
            var content = new StackPanel { Spacing = 12 };
            content.Children.Add(new TextBlock
            {
                TextWrapping = TextWrapping.Wrap,
                Text = $"Destino: {prompt.Destination}\n{prompt.Instructions}"
            });
            content.Children.Add(size);
            TextBox? field = null;
            if (prompt.InputLabel is string label)
            {
                field = new TextBox { Header = label };
                content.Children.Add(field);
            }

            var dialog = new ContentDialog
            {
                XamlRoot = XamlRoot,
                Title = $"Instalar {game.GameName}",
                Content = content,
                PrimaryButtonText = "Instalar",
                CloseButtonText = "Cancelar"
            };
            if (await dialog.ShowAsync() != ContentDialogResult.Primary) return null;
            return field?.Text.Trim() ?? string.Empty;
        }

        protected override void OnNavigatingFrom(NavigatingCancelEventArgs e)
        {
            base.OnNavigatingFrom(e);
            if (busy) e.Cancel = true;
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
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                    mainWindow.ShowInfoBar(result switch
                    {
                        4 => "El instalador ya no está disponible.",
                        5 => "Revisá los datos ingresados.",
                        6 => "No hay suficiente espacio libre en la memoria.",
                        7 => "El instalador no pudo completar la descarga. Revisá la sesión y los permisos.",
                        _ => "No se pudo verificar la instalación en la memoria."
                    }, InfoBarSeverity.Error, "No se instaló el juego");
                    break;
                case 11:
                    mainWindow.ShowInfoBar("El instalador ya tiene registrado este juego en otra ubicación. No se modificó esa copia.",
                        InfoBarSeverity.Warning, "Otra instalación registrada");
                    break;
                case 10:
                    mainWindow.ShowInfoBar(
                        "Ya existe una carpeta o un manifiesto de este juego. No se reemplazó. Si ya está instalado, desmarcá la instalación para crear solo el booter.",
                        InfoBarSeverity.Warning, "Conflicto en la biblioteca");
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

        private void BackButton_Click(object sender, RoutedEventArgs e)
        {
            if(Frame.CanGoBack)
            {
                Frame.GoBack();
            }
        }
    }
}
