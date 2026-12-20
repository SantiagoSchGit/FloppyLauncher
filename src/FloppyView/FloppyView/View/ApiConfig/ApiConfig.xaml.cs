using FloppyView.Common;
using SettingsBridge = FloppyView.Common.ApiSaver.ApiSaver;
using FloppyView.View;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Windows.Storage.Pickers;
using WinRT.Interop;

namespace FloppyView.View.ApiConfig
{
    public sealed partial class ApiConfig : Page, IPageTitleProvider
    {
        public string PageTitle => "API Configuration";

        public ApiConfig()
        {
            InitializeComponent();
            var (key, savedSteamCmdPath, detectedSteamCmdPath, legendary) = SettingsBridge.Read();
            LegendaryPath.Text = legendary;
            SteamApiKeyBox.Password = key;
            if (detectedSteamCmdPath.Length > 0)
            {
                SteamCmdPathTextBox.Text = detectedSteamCmdPath;
                SteamCmdStatusTextBlock.Text = string.Equals(
                    detectedSteamCmdPath,
                    savedSteamCmdPath,
                    StringComparison.OrdinalIgnoreCase)
                    ? "Saved SteamCMD path found."
                    : "SteamCMD detected automatically. Save to remember this path.";
            }
            else
            {
                SteamCmdPathTextBox.Text = string.Empty;
                SteamCmdStatusTextBlock.Text = string.IsNullOrWhiteSpace(savedSteamCmdPath)
                    ? "SteamCMD was not found. Browse for steamcmd.exe if it is installed elsewhere."
                    : "The saved SteamCMD path is unavailable. Browse to locate steamcmd.exe again.";
            }
        }

        private async void BrowseSteamCmdButton_Click(object sender, RoutedEventArgs e)
        {
            var picker = new FileOpenPicker();
            picker.FileTypeFilter.Add(".exe");

            if ((Application.Current as App)?.MainWindow is not { } mainWindow)
            {
                return;
            }

            InitializeWithWindow.Initialize(
                picker,
                WindowNative.GetWindowHandle(mainWindow));

            var file = await picker.PickSingleFileAsync();
            if (file is null)
            {
                return;
            }

            SteamCmdPathTextBox.Text = file.Path;
            SteamCmdStatusTextBlock.Text = "SteamCMD selected. Save to remember this path.";
        }

        private async void BrowseLegendary_Click(object sender, RoutedEventArgs e)
        {
            if ((Application.Current as App)?.MainWindow is not { } window) return;
            var picker = new FileOpenPicker();
            picker.FileTypeFilter.Add(".exe");
            InitializeWithWindow.Initialize(picker, WindowNative.GetWindowHandle(window));
            var file = await picker.PickSingleFileAsync();
            if (file != null) LegendaryPath.Text = file.Path;
        }

        private async void EpicLogin_Click(object sender, RoutedEventArgs e)
        {
            string path = LegendaryPath.Text.Trim();
            EpicLogin.IsEnabled = false;
            try
            {
                int result = await Task.Run(() => SettingsBridge.Authenticate(path));
                string message = result switch
                {
                    1 => "Legendary finalizó. Guardá la configuración para cargar la biblioteca.",
                    -1 => "Seleccioná un archivo existente llamado legendary.exe o legendary_windows_x64.exe.",
                    _ => "La ruta es válida, pero Legendary no pudo completar el inicio de sesión."
                };
                (Application.Current as App)?.MainWindow?.ShowInfoBar(
                    message, result == 1 ? InfoBarSeverity.Success : InfoBarSeverity.Warning);
            }
            finally { EpicLogin.IsEnabled = true; }
        }

        private void SaveApiKeysButton_Click(object sender, RoutedEventArgs e)
        {
            var mainWindow = (Application.Current as App)?.MainWindow;
            if (SettingsBridge.Save(SteamApiKeyBox.Password, SteamCmdPathTextBox.Text, LegendaryPath.Text.Trim()) == 0)
            {
                mainWindow?.ShowInfoBar("No se pudo guardar la configuración. Revisá las rutas de SteamCMD y Legendary y los permisos.", InfoBarSeverity.Error);
                return;
            }
            mainWindow?.ShowInfoBar("Configuration saved successfully.", InfoBarSeverity.Success);
            Frame.Navigate(typeof(MainPage));
        }

        private void CancelButton_Click(object sender, RoutedEventArgs e)
        {
            Frame.Navigate(typeof(MainPage));
        }
    }
}
