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
        if (game.EstimatedInstallSizeMb.HasValue || game.StoreSpaceMb.HasValue ||
            game.Launcher is not ("steam" or "epic")) return;
        var services = Common.ServiceLocator.Instance;
        try
        {
            if (await services.GameSync.UpdateStorageAsync(game.Launcher, game.GameId))
            {
                var updated = await services.Games.GetByIdAsync(game.Launcher, game.AccountId, game.GameId);
                if (updated != null) game.StoreSpaceMb = updated.StoreSizeMb;
            }
        }
        catch (Exception error)
        {
            // El tamaño es opcional. El juego sigue disponible si la tienda falla.
            System.Diagnostics.Debug.WriteLine(error.Message);
        }
    }
}
