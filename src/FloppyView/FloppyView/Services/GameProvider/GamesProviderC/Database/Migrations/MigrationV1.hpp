#pragma once

// Esquema inicial. user_version pasa a 1 en la misma transacción.
//
// Índices:
// - games_platform_game (platform, game_id) cubre la clave lógica y el filtro
//   por plataforma. La clave primaria lleva account_id en el medio, así que no
//   sirve para buscar solo por plataforma y juego.
// - games_platform_installed cubre el filtro plataforma + instalación.
// - games_installed cubre el filtro de instalación sin plataforma.
// - games_normalized_name ordena el catálogo y puede acelerar un LIKE 'texto%'.
//
// Un LIKE '%texto%' no usa el índice B-tree de normalized_name: SQLite recorre
// las filas que ya dejaron pasar los demás filtros. La búsqueda de la interfaz
// es por subcadena y normaliza mayúsculas y acentos antes de consultar.
inline constexpr const char* MigracionEsquemaV1 = R"SQL(
CREATE TABLE games (
    platform TEXT NOT NULL,
    account_id TEXT NOT NULL DEFAULT '',
    game_id TEXT NOT NULL,
    name TEXT NOT NULL,
    normalized_name TEXT NOT NULL,
    installed INTEGER NOT NULL DEFAULT 0,
    owned INTEGER,
    install_path TEXT,
    image_path TEXT,
    installed_size_mb INTEGER,
    store_size_mb INTEGER,
    microsoft_package_family_name TEXT,
    microsoft_application_id TEXT,
    updated_at INTEGER NOT NULL,
    PRIMARY KEY (platform, account_id, game_id)
);

CREATE TABLE sync_state (
    platform TEXT NOT NULL,
    account_id TEXT NOT NULL DEFAULT '',
    source TEXT NOT NULL,
    last_success_at INTEGER,
    last_attempt_at INTEGER NOT NULL,
    last_status TEXT NOT NULL,
    PRIMARY KEY (platform, account_id, source)
);

CREATE INDEX games_platform_game ON games(platform, game_id);
CREATE INDEX games_platform_installed ON games(platform, installed);
CREATE INDEX games_installed ON games(installed);
CREATE INDEX games_normalized_name ON games(normalized_name);

CREATE TABLE active_accounts(platform TEXT PRIMARY KEY, account_id TEXT NOT NULL);

-- Superponer las instalaciones locales sin duplicar los juegos de la cuenta activa.
CREATE VIEW game_catalog_v1 AS
SELECT g.platform, g.account_id, g.game_id, g.name, g.normalized_name,
       COALESCE(local.installed,g.installed) AS installed, g.owned,
       COALESCE(local.install_path,g.install_path) AS install_path,
       COALESCE(local.image_path,g.image_path) AS image_path,
       COALESCE(local.installed_size_mb,g.installed_size_mb) AS installed_size_mb,
       COALESCE(g.store_size_mb,local.store_size_mb) AS store_size_mb,
       g.microsoft_package_family_name, g.microsoft_application_id, g.updated_at
FROM games g
LEFT JOIN active_accounts a ON a.platform=g.platform
LEFT JOIN games local ON local.platform=g.platform AND local.game_id=g.game_id
    AND local.account_id='' AND local.installed=1
WHERE g.account_id=COALESCE(a.account_id,'')
   OR (g.account_id='' AND g.installed=1 AND NOT EXISTS (
       SELECT 1 FROM games own WHERE own.platform=g.platform
       AND own.account_id=a.account_id AND own.game_id=g.game_id));
)SQL";
