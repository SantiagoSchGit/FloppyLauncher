using System.IO;
using Microsoft.Data.Sqlite;
using System.Globalization;
using System.Text;

namespace FloppyView.Repositories.Games;

internal sealed class SQLiteGameRepository : IGameRepository
{
    private readonly string path;

    public SQLiteGameRepository(string? databasePath = null)
    {
        path = databasePath ?? Environment.GetEnvironmentVariable("FLOPPY_CATALOG_DB")
            ?? Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "FloppyLauncher", "catalog.db");
    }

    private static string Normalize(string input)
    {
        var text = new string(input.Normalize(NormalizationForm.FormKD)
            .Where(c => CharUnicodeInfo.GetUnicodeCategory(c) != UnicodeCategory.NonSpacingMark)
            .ToArray()).ToLowerInvariant();
        return string.Join(" ", text.Split([' ', '\t', '\r', '\n'], StringSplitOptions.RemoveEmptyEntries));
    }

    public Task<GamePage> FindAsync(GameQuery query, CancellationToken token = default) =>
        Task.Run(() => Read(query, null, null, token), token);

    public Task<Game?> GetByIdAsync(string platform, string accountId, string id, CancellationToken token = default) =>
        Task.Run(() => Read(new GameQuery(PageSize: 1), accountId, id, token, platform)
            .Games.SingleOrDefault(), token);

    public Task<IReadOnlyList<IDTextPair<int>>> GetPlatformsAsync(CancellationToken token = default) =>
        Task.Run<IReadOnlyList<IDTextPair<int>>>(() =>
        {
            if (!File.Exists(path)) return [];
            using var db = CreateConnection();
            db.Open();
            using var cmd = db.CreateCommand();
            // La primera lectura puede preceder a la migración del escritor nativo.
            cmd.CommandText = "PRAGMA user_version";
            if (Convert.ToInt32(cmd.ExecuteScalar()) < 3) return [];
            cmd.CommandText = "SELECT id, display_name FROM platforms ORDER BY display_name COLLATE NOCASE, id";
            using var rows = cmd.ExecuteReader();
            var options = new List<IDTextPair<int>>();
            while (rows.Read())
            {
                token.ThrowIfCancellationRequested();
                options.Add(new(rows.GetInt32(0), rows.GetString(1)));
            }
            return options;
        }, token);

    private SqliteConnection CreateConnection() => new(new SqliteConnectionStringBuilder
    {
        DataSource = path, Mode = SqliteOpenMode.ReadOnly, DefaultTimeout = 5, Pooling = false
    }.ToString());

    private GamePage Read(GameQuery query, string? accountId, string? id, CancellationToken token, string? platform = null)
    {
        ArgumentOutOfRangeException.ThrowIfLessThan(query.PageNumber, 1);
        ArgumentOutOfRangeException.ThrowIfLessThan(query.PageSize, 1);
        if (!File.Exists(path)) return new GamePage([], 0, 1, query.PageSize);

        using var db = CreateConnection();
        db.Open();
        using var tx = db.BeginTransaction(deferred: true);
        using var cmd = db.CreateCommand();
        cmd.Transaction = tx;
        var filters = new List<string>();
        void Filter(string column, object? value)
        {
            if (value is null) return;
            filters.Add(column + " = @" + column);
            cmd.Parameters.AddWithValue("@" + column, value);
        }
        Filter("platform_id", query.PlatformId);
        Filter("platform", platform);
        Filter("account_id", accountId);
        Filter("game_id", id);
        Filter("installed", query.Installed);
        switch (query.Ownership)
        {
            case OwnershipFilter.Owned: Filter("owned", true); break;
            case OwnershipFilter.NotOwned: Filter("owned", false); break;
            case OwnershipFilter.Unknown: filters.Add("owned IS NULL"); break;
        }
        if (!string.IsNullOrWhiteSpace(query.Search))
        {
            // instr interpreta %, _ y comillas como caracteres literales.
            filters.Add("instr(normalized_name, @search) > 0");
            cmd.Parameters.AddWithValue("@search", Normalize(query.Search));
        }
        string from = " FROM game_catalog_v1";
        if (filters.Count > 0) from += " WHERE " + string.Join(" AND ", filters);
        cmd.CommandText = "SELECT COUNT(*)" + from;
        int total = Convert.ToInt32(cmd.ExecuteScalar());
        // La sincronización puede haber eliminado la última página desde la consulta anterior.
        int lastPage = total == 0 ? 1 : 1 + (total - 1) / query.PageSize;
        int pageNumber = Math.Min(query.PageNumber, lastPage);
        cmd.CommandText = """
            SELECT platform, account_id, game_id, name, installed, installed_size_mb, store_size_mb,
                   coalesce(microsoft_package_family_name,''), coalesce(microsoft_application_id,''), owned
            """ + from + " ORDER BY normalized_name, platform, account_id, game_id LIMIT @limit OFFSET @offset";
        cmd.Parameters.AddWithValue("@limit", query.PageSize);
        cmd.Parameters.AddWithValue("@offset", (long)(pageNumber - 1) * query.PageSize);
        var games = new List<Game>();
        using (var rows = cmd.ExecuteReader())
        {
            while (rows.Read())
            {
                token.ThrowIfCancellationRequested();
                games.Add(new Game(rows.GetString(0), rows.GetString(1), rows.GetString(2),
                    rows.GetString(3), rows.GetBoolean(4), rows.IsDBNull(9) ? null : rows.GetBoolean(9),
                    rows.IsDBNull(5) ? null : rows.GetInt64(5),
                    rows.IsDBNull(6) ? null : rows.GetInt32(6), rows.GetString(7), rows.GetString(8)));
            }
        }
        tx.Commit();
        return new GamePage(games, total, pageNumber, query.PageSize);
    }
}
