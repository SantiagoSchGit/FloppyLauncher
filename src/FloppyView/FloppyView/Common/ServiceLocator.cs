using FloppyView.Services.DeviceProvider;
using FloppyView.Services.FloppyWriter;
using FloppyView.Services.FloppyWriter.FloppyWriterC;
using FloppyView.Services.GameProvider;

namespace FloppyView.Common;

internal sealed class ServiceLocator
{
    public static ServiceLocator Instance { get; } = new();

    public IGamesProvider GamesProvider { get; } = new GamesProviderC();
    public IDeviceProvider DeviceProvider { get; } = new DeviceProviderC();
    public IFloppyWriter FloppyWriter { get; } = new FloppyWriterC();

    private ServiceLocator() { }
}
