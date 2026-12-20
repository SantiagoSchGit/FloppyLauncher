using FloppyView.Repositories.Games;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace FloppyView;

public sealed partial class GameFilters : UserControl
{
    internal GameSelectionViewModel Model { get; } = new();
    internal event Action<bool>? Changed;
    private IReadOnlyList<IDTextPair<int>> platforms = [];
    private bool updating = true;

    public GameFilters()
    {
        InitializeComponent();
        Installation.ItemsSource = Model.InstallationOptions.Select(x => x.Text).ToList();
        Ownership.ItemsSource = Model.OwnershipOptions.Select(x => x.Text).ToList();
        Installation.SelectedIndex = Ownership.SelectedIndex = 0;
        SetPlatforms([]);
    }

    internal void SetPlatforms(IReadOnlyList<IDTextPair<int>> options)
    {
        if (!updating && platforms.SequenceEqual(options)) return;
        updating = true;
        platforms = options;
        Platforms.ItemsSource = options.Select(x => x.Text).Prepend("Todas").ToList();
        Platforms.SelectedIndex = options.ToList().FindIndex(x => x.Id == Model.SelectedPlatformId) + 1;
        Model.SelectedPlatformId = Platforms.SelectedIndex > 0 ? platforms[Platforms.SelectedIndex - 1].Id : null;
        updating = false;
    }

    private void FilterChanged(object sender, SelectionChangedEventArgs e) => ApplySelection();

    private void ApplySelection()
    {
        if (updating || Platforms.SelectedIndex < 0 || Installation.SelectedIndex < 0 || Ownership.SelectedIndex < 0) return;
        Model.SelectedPlatformId = Platforms.SelectedIndex == 0 ? null : platforms[Platforms.SelectedIndex - 1].Id;
        Model.Installed = Model.InstallationOptions[Installation.SelectedIndex].Id;
        Model.Ownership = Model.OwnershipOptions[Ownership.SelectedIndex].Id;
        Changed?.Invoke(false);
    }

    private void SearchChanged(object sender, TextChangedEventArgs e)
    {
        if (updating || Model.SearchText == Search.Text) return;
        Model.SearchText = Search.Text;
        Changed?.Invoke(true);
    }

    private void ClearFilters(object sender, RoutedEventArgs e)
    {
        updating = true;
        Search.Text = Model.SearchText = string.Empty;
        Platforms.SelectedIndex = Installation.SelectedIndex = Ownership.SelectedIndex = 0;
        updating = false;
        ApplySelection();
    }

    private void ResizeSelectors(object sender, SizeChangedEventArgs e)
    {
        bool narrow = e.NewSize.Width < 480;
        var controls = new[] { Platforms, Installation, Ownership };
        for (int i = 0; i < controls.Length; i++)
        {
            Grid.SetColumn(controls[i], narrow ? 0 : i);
            Grid.SetColumnSpan(controls[i], narrow ? 3 : 1);
            Grid.SetRow(controls[i], narrow ? i : 0);
        }
        Selectors.RowSpacing = narrow ? 6 : 0;
    }
}
