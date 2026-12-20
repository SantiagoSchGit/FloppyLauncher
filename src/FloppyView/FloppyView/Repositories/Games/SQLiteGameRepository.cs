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
        Task.Run(() => Read(new GameQuery(Platform: platform, PageSize: 1), accountId, id, token)
            .Games.SingleOrDefault(), token);

    private GamePage Read(GameQuery query, string? accountId, string? id, CancellationToken token)
    {
        ArgumentOutOfRangeException.ThrowIfLessThan(query.PageNumber, 1);
        ArgumentOutOfRangeException.ThrowIfLessThan(query.PageSize, 1);
        if (!File.Exists(path)) return new GamePage([], 0, query.PageNumber, query.PageSize);

        using var db = new SqliteConnection(new SqliteConnectionStringBuilder
        {
            DataSource = path, Mode = SqliteOpenMode.ReadOnly, DefaultTimeout = 5, Pooling = false
        }.ToString());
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
        Filter("platform", query.Platform);
        Filter("account_id", accountId);
        Filter("game_id", id);
        Filter("installed", query.Installed);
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
        cmd.CommandText = """
            SELECT platform, account_id, game_id, name, installed, installed_size_mb, store_size_mb,
                   coalesce(microsoft_package_family_name,''), coalesce(microsoft_application_id,'')
            """ + from + " ORDER BY normalized_name, platform, account_id, game_id LIMIT @limit OFFSET @offset";
        cmd.Parameters.AddWithValue("@limit", query.PageSize);
        cmd.Parameters.AddWithValue("@offset", (long)(query.PageNumber - 1) * query.PageSize);
        var games = new List<Game>();
        using (var rows = cmd.ExecuteReader())
        {
            while (rows.Read())
            {
                token.ThrowIfCancellationRequested();
                games.Add(new Game(rows.GetString(0), rows.GetString(1), rows.GetString(2),
                    rows.GetString(3), rows.GetBoolean(4), rows.IsDBNull(5) ? null : rows.GetInt64(5),
                    rows.IsDBNull(6) ? null : rows.GetInt32(6), rows.GetString(7), rows.GetString(8)));
            }
        }
        tx.Commit();
        return new GamePage(games, total, query.PageNumber, query.PageSize);
    }
}
