using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.WinUI.Helpers;
using FloppyView.View;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Navigation;
using System.Diagnostics;

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace FloppyView
{
    /// <summary>
    /// The application window. This hosts a Frame that displays pages. Add your
    /// UI and logic to MainPage.xaml / MainPage.xaml.cs instead of here so you
    /// can use Page features such as navigation events and the Loaded lifecycle.
    /// </summary>
    public sealed partial class MainWindow : Window
    {
        public MainWindow()
        {
            InitializeComponent();
            RootFrame.Navigated += RootFrame_Navigated;
        }

        private void RootFrame_Navigated(object sender, NavigationEventArgs e)
        {
            TitleTextBlock.Text = e.Content is IPageTitleProvider page
                ? page.PageTitle
                : "FloppyView";
        }

        public void NavigateTo(Type pageType)
        {
            RootFrame.Navigate(pageType);
        }

        public void ShowInfoBar(
            string message,
            InfoBarSeverity severity,
            string title = "")
        {
            OperationSucces.Title = title;
            OperationSucces.Message = message;
            OperationSucces.Severity = severity;
            OperationSucces.IsOpen = true;
        }
    }
}
