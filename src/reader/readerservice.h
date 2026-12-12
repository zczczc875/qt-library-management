#ifndef READERSERVICE_H
#define READERSERVICE_H

// 读者端唯一依赖的业务接口（草案 v0.1）
//
// 2 号的界面只依赖这个抽象类，不认识数据库，也不认识 1/3 号的具体实现。
// 联调时由 1 号 / 3 号提供实现，2 号只改 demo_main.cpp 里 new 哪一个对象。
//
//    searchBooks  ← 1 号提供
//    borrowBook / returnBook / listLoans ← 3 号提供

#include "common/librarytypes.h"

class ReaderService
{
public:
    virtual ~ReaderService() = default;

    /// 按书名、作者或业务编号查询。读者视角只返回在架图书。
    virtual lib::Result<QList<lib::BookInfo>>
    searchBooks(const lib::UserSession &session, const QString &keyword) = 0;

    /// 借书。只传内部图书 ID，读者身份取自会话。
    virtual lib::VoidResult
    borrowBook(const lib::UserSession &session, int bookId) = 0;

    /// 还书。只传借阅记录 ID，归属与状态由业务层校验。
    virtual lib::VoidResult
    returnBook(const lib::UserSession &session, int loanId) = 0;

    /// 查借阅记录。读者视角只返回自己的记录。
    virtual lib::Result<QList<lib::LoanInfo>>
    listLoans(const lib::UserSession &session) = 0;
};

#endif // READERSERVICE_H
