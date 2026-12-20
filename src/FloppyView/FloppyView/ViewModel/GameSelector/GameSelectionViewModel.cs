using FloppyView.Repositories.Games;
using CommunityToolkit.Mvvm.ComponentModel;

namespace FloppyView;

public partial class GameSelectionViewModel : ObservableObject
{
    [ObservableProperty]
    public partial string SearchText { get; set; } = string.Empty;

    [ObservableProperty]
    public partial int? SelectedPlatformId { get; set; }

    public IReadOnlyList<IDTextPair<OwnershipFilter>> OwnershipOptions { get; } = new IDTextPair<OwnershipFilter>[]
    {
        new(OwnershipFilter.All, "Todos"),
        new(OwnershipFilter.Owned, "Adquiridos"),
        new(OwnershipFilter.NotOwned, "No adquiridos"),
        new(OwnershipFilter.Unknown, "Sin datos")
    };

    [ObservableProperty]
    public partial OwnershipFilter Ownership { get; set; }

    public IReadOnlyList<IDTextPair<bool?>> InstallationOptions { get; } = new IDTextPair<bool?>[]
    {
        new(null, "Todos"),
        new(true, "Instalados"),
        new(false, "No instalados")
    };

    [ObservableProperty]
    public partial bool? Installed { get; set; }

    [ObservableProperty]
    public partial int PageNumber { get; set; } = 1;

    [ObservableProperty]
    public partial int PageSize { get; set; } = 30;

    [ObservableProperty]
    public partial int TotalResults { get; set; }

    internal GameQuery CreateQuery() => new(SearchText, SelectedPlatformId, Installed,
        PageNumber, PageSize, Ownership);

    partial void OnPageSizeChanged(int value) => PageNumber = 1;

    partial void OnOwnershipChanged(OwnershipFilter value) => PageNumber = 1;
    partial void OnSearchTextChanged(string value) => PageNumber = 1;
    partial void OnSelectedPlatformIdChanged(int? value) => PageNumber = 1;
    partial void OnInstalledChanged(bool? value) => PageNumber = 1;
}
