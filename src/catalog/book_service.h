#pragma once

#include "catalog/catalog_types.h"
#include "common/session.h"

#include <QSqlDatabase>
#include <QString>
#include <QStringList>

struct BookImportRow {
    int number = 0;
    QStringList values;
    QString error;
    bool existing = false;
};

struct BookImportResult {
    int added = 0;
    int updated = 0;
    int rejected = 0;
    QString error;
    QString errorFile;
    QList<BookImportRow> rows;

    bool ok() const { return error.isEmpty(); }
};

// 书目服务：1 号模块的唯一业务入口。
//
// 职责边界（与 project-plan.md 一致）：
//  - 维护 books 表资料：编号、书名、作者、馆藏总量、在架状态。
//  - 库存的「借出 / 归还」写入属于 3 号，本类只调整馆藏总量并保证已借数量不变。
//  - 所有写操作在事务内完成，失败回滚。
class CatalogService {
public:
    explicit CatalogService(QSqlDatabase database);

    // 书目查询：匹配书名、作者或业务编号；读者结果只含在架图书。
    // includeInactive 仅对管理员生效。
    BookListResult searchBooks(const UserSession &session,
                               const QString &keyword,
                               bool includeInactive = false) const;

    BookResult getBook(const UserSession &session, int bookId) const;

    // 新增图书：可借量 = 馆藏总量，编号唯一（不区分大小写）。
    BookResult addBook(const UserSession &session, const BookDraft &draft);

    // 按编号新增或更新。预览只读，执行时重新校验实时库存。
    static QStringList importHeaders();
    BookImportResult importExcel(const UserSession &session, const QString &path,
                                 bool preview = false);

    // 编辑图书资料（编号 / 书名 / 作者），不改变库存。
    BookResult updateBook(const UserSession &session, int bookId, const BookDraft &draft);

    // 调整馆藏总量：保留已借数量；新总量低于已借数量时失败。
    BookResult setTotalCount(const UserSession &session, int bookId, int newTotalCount);

    // 下架 / 恢复上架：有未归还记录时不允许下架。
    OperationResult setBookActive(const UserSession &session, int bookId, bool active);

private:
    static QString validateDraft(const BookDraft &draft);
    static OperationResult requireAdmin(const UserSession &session);
    BookRecord loadBook(int bookId, BusinessError *error, QString *message) const;

    QSqlDatabase m_db;
};
