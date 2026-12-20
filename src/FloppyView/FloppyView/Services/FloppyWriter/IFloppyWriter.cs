namespace FloppyView.Services.FloppyWriter;

internal record InstallPrompt(string Destination, string Instructions, string? InputLabel);
internal delegate Task<string?> AskForInstallation(InstallPrompt prompt);

internal interface IFloppyWriter
{
    bool CanInstall(GameViewModel game);

    // null indica que el usuario canceló antes de escribir en la memoria.
    Task<int?> CreateAsync(GameViewModel game, DeviceViewModel device, bool install,
        AskForInstallation ask);
}
