using Microsoft.UI.Xaml.Controls;

namespace FloppyView;

public sealed partial class GameCardView : UserControl
{
    public GameCardView()
    {
        InitializeComponent();
        Loaded += (_, _) => RefreshStorage();
        DataContextChanged += (_, _) => RefreshStorage();
    }

    private async void RefreshStorage()
    {
        if (!IsLoaded || DataContext is not GameViewModel game) return;
        await Common.ServiceLocator.Instance.GamesProvider.LoadStorageAsync(game);
    }
}
