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
    using var seed = Process.Start(new ProcessStartInfo(args.Single()) { ArgumentList = {file} })!;
    await seed.WaitForExitAsync();
    Check(seed.ExitCode == 0);
    var all = await repo.FindAsync(new());
    Check(all.TotalResults == 5);
    Check((await repo.FindAsync(new(Platform:"steam", Installed:true))).TotalResults == 2);
    Check((await repo.FindAsync(new(Installed:false))).TotalResults == 2);
    Check((await repo.FindAsync(new("DIA 100%_O'Brien"))).TotalResults == 1);
    Check((await repo.FindAsync(new("%"))).TotalResults == 1);
    Check((await repo.FindAsync(new("_"))).TotalResults == 1);
    Check((await repo.FindAsync(new("Other account"))).TotalResults == 0);
    Check((await repo.GetByIdAsync("epic","","1")) is { Installed:false, StoreSizeMb:777 });
    Check((await repo.GetByIdAsync("microsoft_store","","1")) is { PackageFamily:"Family", ApplicationId:"App" });
    var first = await repo.FindAsync(new("portal", "steam", PageSize:1));
    var next = await repo.FindAsync(new("portal", "steam", PageNumber:2, PageSize:1));
    Check(first.TotalPages == 2 && first.Games.Single().Id == "1" && next.Games.Single().Id == "3");
    using var writer = new SqliteConnection(new SqliteConnectionStringBuilder { DataSource=file, Pooling=false }.ToString());
    writer.Open();
    using var status = writer.CreateCommand();
    status.CommandText = "SELECT last_status FROM sync_state WHERE platform='microsoft_store' AND source='installed'";
    Check((string?)status.ExecuteScalar() == "empty");
    status.CommandText = "SELECT last_status FROM sync_state WHERE platform='steam' AND source='library' AND account_id=''";
    Check((string?)status.ExecuteScalar() == "failed");
    status.CommandText = "SELECT count(*) FROM games WHERE platform='steam' AND account_id='B' AND owned=1";
    Check((long)status.ExecuteScalar()! == 1);
    status.CommandText = "PRAGMA journal_mode";
    Check((string?)status.ExecuteScalar() == "wal");
    using var tx = writer.BeginTransaction();
    using var cmd = writer.CreateCommand();
    cmd.Transaction = tx;
    cmd.CommandText = "DELETE FROM games";
    cmd.ExecuteNonQuery();
    Check((await repo.FindAsync(new())).TotalResults == 5);
    tx.Rollback();
    Console.WriteLine("OK: sincronización nativa, persistencia, filtros, cuentas, paginación y lectura concurrente");
}
finally { dir.Delete(true); }
