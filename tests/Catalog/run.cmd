@echo off
setlocal
pushd "%~dp0"
set "src=..\..\src\FloppyView\FloppyView\Services\GameProvider\GamesProviderC"
if not exist obj mkdir obj
cl /nologo /c /TC /Foobj\sqlite3.obj "%src%\ThirdParty\SQLite\sqlite3.c" || exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /I"%src%" /Foobj\ /Feobj\seed.exe Seed.cpp "%src%\Database\SQLiteDatabase.cpp" "%src%\Database\TextNormalize.cpp" "%src%\Repositories\SQLiteGameRepository.cpp" "%src%\Services\GameSyncService.cpp" obj\sqlite3.obj /link normaliz.lib shell32.lib ole32.lib uuid.lib || exit /b 1
dotnet run --project CatalogTests.csproj -- "%CD%\obj\seed.exe"
set result=%errorlevel%
popd
exit /b %result%
