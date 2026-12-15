using FloppyView.View;
using FloppyView.View.ApiConfig;
using Microsoft.UI.Xaml.Controls;

namespace FloppyView
{
    public sealed partial class MainPage : Page, IPageTitleProvider
    {
        public string PageTitle => "Inicio";

        public MainPage()
        {
            InitializeComponent();

            // TODO: Add your initialization logic here.
        }

        private void OpenGameSelector_Click(object sender, Microsoft.UI.Xaml.RoutedEventArgs e)
        {
            Frame.Navigate(typeof(SelectGame));
        }

        private void OpenApiConfig_Click(object sender, Microsoft.UI.Xaml.RoutedEventArgs e)
        {
            Frame.Navigate(typeof(ApiConfig));
        }
    }
}
