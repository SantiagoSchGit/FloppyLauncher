#pragma once

// Se ejecuta dentro de la transacción de migración. Conservar los identificadores
// de plataforma que ya usan los proveedores y los archivos .floppy.
inline constexpr const char* MigracionEsquemaV2 = R"SQL(
CREATE TABLE platforms (
    id TEXT NOT NULL PRIMARY KEY,
    display_name TEXT NOT NULL CHECK (length(trim(display_name)) > 0)
);

INSERT INTO platforms(id, display_name) VALUES
    ('steam', 'Steam'),
    ('epic', 'Epic Games'),
    ('microsoft_store', 'Microsoft Store');

-- Conservar también plataformas antiguas sin juegos en la cuenta activa.
INSERT INTO platforms(id, display_name)
SELECT platform, platform FROM (
    SELECT platform FROM games
    UNION SELECT platform FROM sync_state
    UNION SELECT platform FROM active_accounts
) WHERE platform NOT IN (SELECT id FROM platforms);

DROP VIEW game_catalog_v1;
ALTER TABLE games RENAME TO games_v1;
ALTER TABLE sync_state RENAME TO sync_state_v1;
ALTER TABLE active_accounts RENAME TO active_accounts_v1;

CREATE TABLE games (
    platform TEXT NOT NULL REFERENCES platforms(id),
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
    PRIMARY KEY (platform, account_id, game_id)
);

CREATE TABLE sync_state (
    platform TEXT NOT NULL REFERENCES platforms(id),
    account_id TEXT NOT NULL DEFAULT '',
    source TEXT NOT NULL,
    last_success_at INTEGER,
    last_attempt_at INTEGER NOT NULL,
    last_status TEXT NOT NULL,
    PRIMARY KEY (platform, account_id, source)
);

CREATE TABLE active_accounts (
    platform TEXT NOT NULL PRIMARY KEY REFERENCES platforms(id),
    account_id TEXT NOT NULL
);

-- V2 conserva las columnas de V1 en el mismo orden.
INSERT INTO games SELECT * FROM games_v1;
INSERT INTO sync_state SELECT * FROM sync_state_v1;
INSERT INTO active_accounts SELECT * FROM active_accounts_v1;
DROP TABLE games_v1;
DROP TABLE sync_state_v1;
DROP TABLE active_accounts_v1;

CREATE INDEX games_platform_game ON games(platform, game_id);
CREATE INDEX games_platform_installed ON games(platform, installed);
CREATE INDEX games_installed ON games(installed);
CREATE INDEX games_normalized_name ON games(normalized_name);

-- Opciones de presentación. "Todos" es la ausencia de un filtro.
CREATE VIEW installation_options(id, display_name) AS
SELECT TRUE, 'Instalados' UNION ALL SELECT FALSE, 'No instalados';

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
    AND local.account_id='' AND local.installed=TRUE
WHERE g.account_id=COALESCE(a.account_id,'')
   OR (g.account_id='' AND g.installed=TRUE AND NOT EXISTS (
       SELECT 1 FROM games own WHERE own.platform=g.platform
       AND own.account_id=a.account_id AND own.game_id=g.game_id));
)SQL";
