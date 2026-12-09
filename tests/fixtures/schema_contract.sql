-- 测试 / 演示用建表脚本。
-- 正式结构由 3 号在 db/schema.sql 维护，这里按 docs/project-plan.md 的字段草案落地，
-- 仅用于 1 号课程设计模块的自动化测试与界面演示；联调时替换为该文件的副本。

PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS books (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    code            TEXT    NOT NULL UNIQUE COLLATE NOCASE,
    title           TEXT    NOT NULL,
    author          TEXT    NOT NULL,
    total_count     INTEGER NOT NULL DEFAULT 0 CHECK (total_count >= 0),
    available_count INTEGER NOT NULL DEFAULT 0
                            CHECK (available_count >= 0 AND available_count <= total_count),
    is_active       INTEGER NOT NULL DEFAULT 1 CHECK (is_active IN (0, 1))
);

CREATE TABLE IF NOT EXISTS users (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    username      TEXT    NOT NULL UNIQUE COLLATE NOCASE,
    display_name  TEXT    NOT NULL,
    password_hash TEXT    NOT NULL,
    role          TEXT    NOT NULL CHECK (role IN ('admin', 'reader')),
    is_active     INTEGER NOT NULL DEFAULT 1 CHECK (is_active IN (0, 1))
);

CREATE TABLE IF NOT EXISTS loans (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    book_id     INTEGER NOT NULL REFERENCES books (id),
    reader_id   INTEGER NOT NULL REFERENCES users (id),
    borrowed_at TEXT    NOT NULL,
    returned_at TEXT    NULL
);

-- 同一读者同一书目同时只能有一笔未归还记录。
CREATE UNIQUE INDEX IF NOT EXISTS ux_loans_open
    ON loans (book_id, reader_id) WHERE returned_at IS NULL;

CREATE INDEX IF NOT EXISTS ix_loans_reader ON loans (reader_id);
CREATE INDEX IF NOT EXISTS ix_loans_book ON loans (book_id);
