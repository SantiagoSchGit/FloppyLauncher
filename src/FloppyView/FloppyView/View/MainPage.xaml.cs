using FloppyView.View;
using Microsoft.UI.Xaml.Controls;

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace FloppyView
{
    /// <summary>
    /// The main content page displayed inside the application window.
    /// Add your UI logic, event handlers, and data binding here.
    /// </summary>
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
    }
}
