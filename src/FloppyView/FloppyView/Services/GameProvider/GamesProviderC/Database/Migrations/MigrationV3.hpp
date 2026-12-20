#pragma once

// V1 y V2 usan el código como clave. Migrar ambas directamente, sin reconstruir dos veces.
inline constexpr const char* MigracionEsquemaV3 = R"SQL(
DROP VIEW IF EXISTS installation_options;
DROP VIEW game_catalog_v1;
CREATE TABLE IF NOT EXISTS platforms(id TEXT PRIMARY KEY, display_name TEXT NOT NULL);
ALTER TABLE platforms RENAME TO old_platforms;
ALTER TABLE games RENAME TO old_games;
ALTER TABLE sync_state RENAME TO old_sync_state;
ALTER TABLE active_accounts RENAME TO old_active_accounts;

CREATE TABLE platforms (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    code TEXT NOT NULL COLLATE NOCASE UNIQUE CHECK(length(trim(code)) > 0),
    display_name TEXT NOT NULL CHECK(length(trim(display_name)) > 0)
);

INSERT INTO platforms(code, display_name) VALUES
    ('steam', 'Steam'), ('epic', 'Epic Games'), ('microsoft_store', 'Microsoft Store');

-- Respetar los textos de V2 y registrar códigos adicionales encontrados en V1.
INSERT INTO platforms(code, display_name)
SELECT lower(id), display_name FROM old_platforms WHERE true
ORDER BY id DESC
ON CONFLICT(code) DO UPDATE SET display_name=excluded.display_name;

INSERT INTO platforms(code, display_name)
SELECT lower(platform), platform FROM (
    SELECT platform FROM old_games
    UNION SELECT platform FROM old_sync_state
    UNION SELECT platform FROM old_active_accounts
) WHERE true ON CONFLICT(code) DO NOTHING;

CREATE TABLE games (
    platform_id INTEGER NOT NULL REFERENCES platforms(id),
    account_id TEXT NOT NULL DEFAULT '',
    game_id TEXT NOT NULL,
    name TEXT NOT NULL,
    normalized_name TEXT NOT NULL,
    installed INTEGER NOT NULL DEFAULT FALSE CHECK (installed IN (FALSE, TRUE)),
    owned INTEGER CHECK (owned IN (FALSE, TRUE)),
    install_path TEXT,
    image_path TEXT,
    installed_size_mb INTEGER,
    store_size_mb INTEGER,
    microsoft_package_family_name TEXT,
    microsoft_application_id TEXT,
    updated_at INTEGER NOT NULL,
    PRIMARY KEY (platform_id, account_id, game_id)
);

CREATE TABLE sync_state (
    platform_id INTEGER NOT NULL REFERENCES platforms(id),
    account_id TEXT NOT NULL DEFAULT '',
    source TEXT NOT NULL,
    last_success_at INTEGER,
    last_attempt_at INTEGER NOT NULL,
    last_status TEXT NOT NULL,
    PRIMARY KEY (platform_id, account_id, source)
);

CREATE TABLE active_accounts (
    platform_id INTEGER NOT NULL PRIMARY KEY REFERENCES platforms(id),
    account_id TEXT NOT NULL
);

INSERT INTO games
SELECT p.id, g.account_id, g.game_id, g.name, g.normalized_name, g.installed, g.owned,
       g.install_path, g.image_path, g.installed_size_mb, g.store_size_mb,
       g.microsoft_package_family_name, g.microsoft_application_id, g.updated_at
FROM old_games g JOIN platforms p ON p.code=g.platform;

INSERT INTO sync_state
SELECT p.id, s.account_id, s.source, s.last_success_at, s.last_attempt_at, s.last_status
FROM old_sync_state s JOIN platforms p ON p.code=s.platform;

INSERT INTO active_accounts
SELECT p.id, a.account_id FROM old_active_accounts a JOIN platforms p ON p.code=a.platform;

DROP TABLE old_games;
DROP TABLE old_sync_state;
DROP TABLE old_active_accounts;
DROP TABLE old_platforms;

CREATE INDEX games_platform_game ON games(platform_id, game_id);
CREATE INDEX games_platform_installed ON games(platform_id, installed);
CREATE INDEX games_installed ON games(installed);
CREATE INDEX games_normalized_name ON games(normalized_name);

-- Superponer las instalaciones locales sin duplicar los juegos de la cuenta activa.
CREATE VIEW game_catalog_v1 AS
SELECT p.code AS platform, g.platform_id, g.account_id, g.game_id, g.name, g.normalized_name,
       COALESCE(local.installed,g.installed) AS installed, g.owned,
       COALESCE(local.install_path,g.install_path) AS install_path,
       COALESCE(local.image_path,g.image_path) AS image_path,
       COALESCE(local.installed_size_mb,g.installed_size_mb) AS installed_size_mb,
       COALESCE(g.store_size_mb,local.store_size_mb) AS store_size_mb,
       g.microsoft_package_family_name, g.microsoft_application_id, g.updated_at
FROM games g JOIN platforms p ON p.id=g.platform_id
LEFT JOIN active_accounts a ON a.platform_id=g.platform_id
LEFT JOIN games local ON local.platform_id=g.platform_id AND local.game_id=g.game_id
    AND local.account_id='' AND local.installed=TRUE
WHERE g.account_id=COALESCE(a.account_id,'')
   OR (g.account_id='' AND g.installed=TRUE AND NOT EXISTS (
       SELECT 1 FROM games own WHERE own.platform_id=g.platform_id
       AND own.account_id=a.account_id AND own.game_id=g.game_id));
)SQL";
