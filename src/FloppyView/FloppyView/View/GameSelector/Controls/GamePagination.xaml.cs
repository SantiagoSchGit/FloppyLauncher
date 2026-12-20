using FloppyView.Repositories.Games;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace FloppyView;

public sealed partial class GamePagination : UserControl
{
    private static readonly int[] Options = [15, 30, 60, 100];
    private bool updating = true;
    private int current = 1;
    private int total = -1;
    internal event Action<int, int>? Changed;

    public GamePagination()
    {
        InitializeComponent();
        Sizes.ItemsSource = Options.Select(size => size.ToString()).ToArray();
        Sizes.SelectedIndex = Array.IndexOf(Options, 30);
    }

    internal void Update(GamePage page)
    {
        updating = true;
        current = page.PageNumber;
        Sizes.SelectedIndex = Array.IndexOf(Options, page.PageSize);
        if (total != page.TotalPages)
        {
            total = page.TotalPages;
            Pages.ItemsSource = Enumerable.Range(1, total).Select(n => $"{n} de {total}").ToList();
        }
        Pages.SelectedIndex = total == 0 ? -1 : current - 1;
        Pages.IsEnabled = total > 1;
        Previous.IsEnabled = current > 1;
        Next.IsEnabled = current < total;
        updating = false;
    }

    private void GoPrevious(object sender, RoutedEventArgs e) => Navigate(current - 1);
    private void GoNext(object sender, RoutedEventArgs e) => Navigate(current + 1);

    private void PageSelected(object sender, SelectionChangedEventArgs e) => Navigate(Pages.SelectedIndex + 1);

    private void Navigate(int number)
    {
        if (!updating && number >= 1 && number <= total && current != number)
            Changed?.Invoke(number, Options[Sizes.SelectedIndex]);
    }

    private void SizeSelected(object sender, SelectionChangedEventArgs e)
    {
        if (!updating && Sizes.SelectedIndex >= 0)
            Changed?.Invoke(1, Options[Sizes.SelectedIndex]);
    }

    private void OnResize(object sender, SizeChangedEventArgs e) =>
        SizeLabel.Visibility = e.NewSize.Width < 460 ? Visibility.Collapsed : Visibility.Visible;
}
