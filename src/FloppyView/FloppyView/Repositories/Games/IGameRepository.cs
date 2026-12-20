namespace FloppyView.Repositories.Games;

public sealed record IDTextPair<T>(T Id, string Text);

internal sealed record Game(string Platform, string AccountId, string Id, string Name,
    bool Installed, bool? Owned, long? InstalledSizeMb, int? StoreSizeMb, string PackageFamily, string ApplicationId);

public enum OwnershipFilter { All, Owned, NotOwned, Unknown }

internal sealed record GameQuery(string? Search = null, int? PlatformId = null,
    bool? Installed = null, int PageNumber = 1, int PageSize = 30, OwnershipFilter Ownership = OwnershipFilter.All);

internal sealed record GamePage(IReadOnlyList<Game> Games, int TotalResults, int PageNumber, int PageSize)
{
    public int TotalPages => (int)Math.Ceiling((double)TotalResults / PageSize);
}

internal interface IGameRepository
{
    Task<IReadOnlyList<IDTextPair<int>>> GetPlatformsAsync(CancellationToken token = default);
    Task<GamePage> FindAsync(GameQuery query, CancellationToken token = default);
    Task<Game?> GetByIdAsync(string platform, string accountId, string id, CancellationToken token = default);
}
