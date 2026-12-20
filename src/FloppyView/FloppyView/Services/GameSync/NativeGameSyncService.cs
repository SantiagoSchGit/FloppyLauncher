using System.Runtime.InteropServices;

namespace FloppyView.Services.GameSync;

internal enum SyncResult { Success, Partial, InitializationError, DatabaseError, ProviderError, Busy }

internal interface IGameSyncService
{
    Task<SyncResult> SyncAsync();
    Task<bool> UpdateStorageAsync(string platform, string id);
}

internal sealed class NativeGameSyncService : IGameSyncService
{
    [DllImport("prueba.dll", EntryPoint = "sincronizarCatalogo", CallingConvention = CallingConvention.Cdecl)]
    private static extern SyncResult Sync();

    [DllImport("prueba.dll", EntryPoint = "actualizarEspacioTienda", ExactSpelling = true,
        CharSet = CharSet.Unicode, CallingConvention = CallingConvention.Cdecl)]
    private static extern int UpdateStorage(string platform, string id);

    private readonly object gate = new();
    private Task<SyncResult>? running;
    private DateTime retryAt;
    private readonly Dictionary<(string, string), Task<bool>> sizes = new();

    public Task<SyncResult> SyncAsync()
    {
        lock (gate)
        {
            if (running is { IsCompleted: false } || (running is { IsCompletedSuccessfully: true }
                && DateTime.UtcNow < retryAt)) return running;
            return running = Task.Run(() =>
            {
                var result = Sync();
                lock (gate) retryAt = DateTime.UtcNow.AddSeconds(result == SyncResult.Success ? 60 : 5);
                return result;
            });
        }
    }

    public Task<bool> UpdateStorageAsync(string platform, string id)
    {
        lock (gate)
        {
            var key = (platform, id);
            if (sizes.TryGetValue(key, out var task)) return task;
            return sizes[key] = Task.Run(() =>
            {
                try { return UpdateStorage(platform, id) == 1; }
                finally { lock (gate) sizes.Remove(key); }
            });
        }
    }
}
