using FloppyView.Repositories.Games;
using Microsoft.Data.Sqlite;
using System.Diagnostics;
using System.Runtime.CompilerServices;

static void Check(bool result, [CallerArgumentExpression(nameof(result))] string? expression = null)
{
    if (!result) throw new InvalidOperationException($"Falló la comprobación: {expression}");
}

var dir = Directory.CreateTempSubdirectory("Floppy-ñ-");
try
{
    var file = Path.Combine(dir.FullName, "catálogo.db");
    var repo = new SQLiteGameRepository(file);
    Check((await repo.FindAsync(new())).TotalResults == 0 && !File.Exists(file));
    Check((await repo.GetPlatformsAsync()).Count == 0);
    var legacyFile = Path.Combine(dir.FullName, "legacy.db");
    var v2File = Path.Combine(dir.FullName, "v2.db");
    using var seed = Process.Start(new ProcessStartInfo(args.Single()) { ArgumentList = {file, legacyFile, v2File} })!;
    await seed.WaitForExitAsync();
    Check(seed.ExitCode == 0);
    var legacy = new SQLiteGameRepository(legacyFile);
    Check((await legacy.GetPlatformsAsync()).Any(x => x.Text == "legacy"));
    var v2 = new SQLiteGameRepository(v2File);
    var migratedId = (await v2.GetPlatformsAsync()).Single(x => x.Text == "Anterior V2").Id;
    Check((await v2.FindAsync(new(PlatformId: migratedId))).Games.Single().Id == "7");
    Check((await legacy.GetByIdAsync("legacy", "A", "7")) is { Name: "Anterior", Owned: true });
    var platforms = await repo.GetPlatformsAsync();
    Check(platforms.Select(x => x.Text).SequenceEqual(["Epic Games", "Microsoft Store", "Steam"]));
    int steam = platforms.Single(x => x.Text == "Steam").Id;
    Check((await repo.FindAsync(new(PlatformId: platforms[0].Id, Installed: false))).TotalResults == 1);
    Check((await repo.GetByIdAsync("STEAM", "A", "1")) is { Installed: true, Owned: true });
    Check((await repo.GetByIdAsync("microsoft_store", "", "1")) is { Installed: true, Owned: null });
    Check((await repo.FindAsync(new("ORT", steam, true, Ownership: OwnershipFilter.Owned))).Games.Single().Id == "1");
    Check((await repo.FindAsync(new("tal 2", steam, false, Ownership: OwnershipFilter.Owned))).TotalResults == 1);
    Check((await repo.FindAsync(new("dia", steam, true, Ownership: OwnershipFilter.Unknown))).TotalResults == 1);
    Check((await repo.FindAsync(new(Ownership: OwnershipFilter.NotOwned))).TotalResults == 0);
    var all = await repo.FindAsync(new());
    Check(all.TotalResults == 5);
    Check((await repo.FindAsync(new(PlatformId:steam, Installed:true))).TotalResults == 2);
    Check((await repo.FindAsync(new(Installed:false))).TotalResults == 2);
    Check((await repo.FindAsync(new("DIA 100%_O'Brien"))).TotalResults == 1);
    Check((await repo.FindAsync(new("%"))).TotalResults == 1);
    Check((await repo.FindAsync(new("_"))).TotalResults == 1);
    Check((await repo.FindAsync(new("Other account"))).TotalResults == 0);
    Check((await repo.GetByIdAsync("epic","","1")) is { Installed:false, StoreSizeMb:777 });
    Check((await repo.GetByIdAsync("microsoft_store","","1")) is { PackageFamily:"Family", ApplicationId:"App" });
    var first = await repo.FindAsync(new("portal", steam, PageSize:1));
    var next = await repo.FindAsync(new("portal", steam, PageNumber:2, PageSize:1));
    Check(first.TotalPages == 2 && first.Games.Single().Id == "1" && next.Games.Single().Id == "3");
    var last = await repo.FindAsync(new(PageNumber:3, PageSize:2));
    Check(last is { PageNumber:3, TotalPages:3, TotalResults:5 } && last.Games.Count == 1);
    var reduced = await repo.FindAsync(new("portal", steam, PageNumber:3, PageSize:2));
    Check(reduced is { PageNumber:1, TotalPages:1 } && reduced.Games.Count == 2);
    var empty = await repo.FindAsync(new("no match", PageNumber:5, PageSize:2));
    Check(empty is { PageNumber:1, TotalPages:0 } && empty.Games.Count == 0);
    using var writer = new SqliteConnection(new SqliteConnectionStringBuilder { DataSource=file, Pooling=false }.ToString());
    writer.Open();
    using var status = writer.CreateCommand();
    status.CommandText = "SELECT last_status FROM sync_state WHERE platform_id=(SELECT id FROM platforms WHERE code='microsoft_store') AND source='installed'";
    Check((string?)status.ExecuteScalar() == "empty");
    status.CommandText = "SELECT last_status FROM sync_state WHERE platform_id=(SELECT id FROM platforms WHERE code='steam') AND source='library' AND account_id=''";
    Check((string?)status.ExecuteScalar() == "failed");
    status.CommandText = "SELECT count(*) FROM games WHERE platform_id=(SELECT id FROM platforms WHERE code='steam') AND account_id='B' AND owned=1";
    Check((long)status.ExecuteScalar()! == 1);
    status.CommandText = "PRAGMA foreign_keys=ON";
    status.ExecuteNonQuery();
    foreach (var change in new[] { "installed=2", "owned=3", "platform_id=-1" })
    {
        status.CommandText = "UPDATE games SET " + change;
        try { status.ExecuteNonQuery(); throw new InvalidOperationException(change); }
        catch (SqliteException ex) when (ex.SqliteErrorCode == 19) { }
    }
    status.CommandText = "SELECT count(*) FROM sqlite_master WHERE name='installation_options'";
    Check((long)status.ExecuteScalar()! == 0);
    status.CommandText = "UPDATE platforms SET display_name='Nueva etiqueta' WHERE code='STEAM'";
    Check(status.ExecuteNonQuery() == 1);
    Check((await repo.GetPlatformsAsync()).Contains(new(steam, "Nueva etiqueta")));
    Check((await repo.FindAsync(new(PlatformId:steam))).TotalResults == 3);
    status.CommandText = "PRAGMA journal_mode";
    Check((string?)status.ExecuteScalar() == "wal");
    using var tx = writer.BeginTransaction();
    using var cmd = writer.CreateCommand();
    cmd.Transaction = tx;
    cmd.CommandText = "UPDATE games SET owned=FALSE WHERE game_id='2'";
    cmd.ExecuteNonQuery();
    tx.Commit();
    Check((await repo.FindAsync(new("100%", steam, true, Ownership: OwnershipFilter.NotOwned))).TotalResults == 1);
    Check((await repo.FindAsync(new("100%", steam, true, Ownership: OwnershipFilter.Unknown))).TotalResults == 0);
    using var rollback = writer.BeginTransaction();
    cmd.Transaction = rollback;
    cmd.CommandText = "DELETE FROM games";
    cmd.ExecuteNonQuery();
    Check((await repo.FindAsync(new())).TotalResults == 5);
    rollback.Rollback();
    Console.WriteLine("OK: migraciones V1 y V2 a V3, opciones, restricciones, sincronización nativa, persistencia, filtros, cuentas, paginación y lectura concurrente");
}
finally { dir.Delete(true); }
