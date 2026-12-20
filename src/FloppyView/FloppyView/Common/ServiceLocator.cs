using FloppyView.Services.DeviceProvider;
using FloppyView.Services.FloppyWriter;
using FloppyView.Services.FloppyWriter.FloppyWriterC;
using FloppyView.Services.GameSync;
using FloppyView.Repositories.Games;

namespace FloppyView.Common;

internal sealed class ServiceLocator
{
    public static ServiceLocator Instance { get; } = new();

    public IGameRepository Games { get; } = new SQLiteGameRepository();
    public IGameSyncService GameSync { get; } = new NativeGameSyncService();
    public IDeviceProvider DeviceProvider { get; } = new DeviceProviderC();
    public IFloppyWriter FloppyWriter { get; } = new FloppyWriterC();

    private ServiceLocator() { }
}
