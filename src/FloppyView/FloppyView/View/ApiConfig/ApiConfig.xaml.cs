using FloppyView.Common;
using FloppyView.View;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace FloppyView.View.ApiConfig
{
    public sealed partial class ApiConfig : Page, IPageTitleProvider
    {
        public string PageTitle => "API Configuration";

        public ApiConfig()
        {
            InitializeComponent();
        }

        private void SaveApiKeysButton_Click(object sender, RoutedEventArgs e)
        {
            var apiKeys = new List<KeyValuePair<string, string>>
            {
                new KeyValuePair<string, string>("Steam", SteamApiKeyTextBox.Text),
                new KeyValuePair<string, string>("Epic", EpicApiKeyTextBox.Text)
            };

            global::FloppyView.Common.ApiSaver.ApiSaver.SaveApiKeys(apiKeys);

            var mainWindow = (Application.Current as App)?.MainWindow;
            mainWindow?.ShowInfoBar("API keys saved successfully.", InfoBarSeverity.Success);
            Frame.Navigate(typeof(MainPage));
        }
    }
}
