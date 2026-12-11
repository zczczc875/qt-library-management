-- 在已建表的空白演示库运行一次。账号仅作为借阅数据的测试身份。
PRAGMA foreign_keys = ON;

BEGIN IMMEDIATE;

INSERT OR ROLLBACK INTO users (id, username, display_name, password_hash, role, is_active) VALUES
    (1, 'demo-admin', '演示管理员', '!demo-login-unconfigured!', 'admin', 1),
    (2, 'demo-reader-a', '演示读者甲', '!demo-login-unconfigured!', 'reader', 1),
    (3, 'demo-reader-b', '演示读者乙', '!demo-login-unconfigured!', 'reader', 1),
    (4, 'demo-reader-disabled', '已停用演示读者', '!demo-login-unconfigured!', 'reader', 0);

INSERT OR ROLLBACK INTO books (id, code, title, author, total_count, available_count, is_active) VALUES
    (1, 'DEMO-001', '星港图书馆', '顾小舟', 2, 1, 1),
    (2, 'DEMO-002', '松风拾页', '陆青禾', 1, 0, 1),
    (3, 'DEMO-003', '旧城书房', '林远帆', 1, 1, 0);

INSERT OR ROLLBACK INTO loans (id, book_id, reader_id, borrowed_at, returned_at) VALUES
    (1, 1, 2, '2026-12-01T05:10:00Z', NULL),
    (2, 2, 3, '2026-12-01T05:15:00Z', NULL),
    (3, 3, 4, '2026-11-30T05:00:00Z', '2026-12-01T05:00:00Z');

COMMIT;
