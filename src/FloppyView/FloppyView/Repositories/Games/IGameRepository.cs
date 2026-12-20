namespace FloppyView.Repositories.Games;

internal sealed record Game(string Platform, string AccountId, string Id, string Name,
    bool Installed, long? InstalledSizeMb, int? StoreSizeMb, string PackageFamily, string ApplicationId);

internal sealed record GameQuery(string? Search = null, string? Platform = null,
    bool? Installed = null, int PageNumber = 1, int PageSize = 30);

internal sealed record GamePage(IReadOnlyList<Game> Games, int TotalResults, int PageNumber, int PageSize)
{
    public int TotalPages => (int)Math.Ceiling((double)TotalResults / PageSize);
}

internal interface IGameRepository
{
    Task<GamePage> FindAsync(GameQuery query, CancellationToken token = default);
    Task<Game?> GetByIdAsync(string platform, string accountId, string id, CancellationToken token = default);
}
