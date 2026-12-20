using FloppyView.Services.DeviceProvider;
using FloppyView.Services.GameProvider;
using System.Runtime.InteropServices;
using System.Text;

namespace FloppyView.Services.FloppyWriter.FloppyWriterC;

internal sealed class FloppyWriterC : IFloppyWriter
{
    private const string Library = "ExternalStorageCatalog.dll";
    private const int PromptRequested = 9;

    [DllImport(Library, EntryPoint = "floppyCanInstall", CallingConvention = CallingConvention.Cdecl)]
    private static extern int CanInstallNative(JuegoLocal game);

    [DllImport(Library, EntryPoint = "floppyCreate", CallingConvention = CallingConvention.Cdecl,
        CharSet = CharSet.Unicode, ExactSpelling = true)]
    private static extern int CreateNative(JuegoLocal game, ExternalStorage device, int install,
        string? input, [In, Out] StringBuilder volume, StringBuilder destination,
        StringBuilder instructions, StringBuilder label);

    public bool CanInstall(GameViewModel game)
    {
        using JuegoLocal native = new(game);
        return CanInstallNative(native) != 0;
    }

    public async Task<int?> CreateAsync(GameViewModel game, DeviceViewModel device,
        bool install, AskForInstallation ask)
    {
        using JuegoLocal native = new(game);
        using ExternalStorage storage = new(device);
        var volume = new StringBuilder(64);
        var destination = new StringBuilder(1024);
        var instructions = new StringBuilder(1024);
        var label = new StringBuilder(256);

        Task<int> InvokeAsync(string? input) => Task.Run(() => CreateNative(native, storage,
            install ? 1 : 0, input, volume, destination, instructions, label));

        int result = await InvokeAsync(null);
        if (result != PromptRequested) return result;

        string? answer = await ask(new InstallPrompt(destination.ToString(),
            instructions.ToString(), label.Length == 0 ? null : label.ToString()));
        if (answer is null) return null;
        return await InvokeAsync(answer);
    }
}
