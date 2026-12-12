#pragma once

#include <QString>

// 共享业务错误类型（草案，待 3 号确认后并入公共头）。
// 约定：界面按枚举值判断结果，message 只用于显示，不参与逻辑判断。
enum class BusinessError {
    None = 0,
    NotAuthenticated,   // 会话无效或已过期
    PermissionDenied,   // 角色不允许该操作
    AccountDisabled,    // 账号已停用
    InvalidArgument,    // 输入不合法（空字段、越界数量等）
    DuplicateCode,      // 业务编号重复
    NotFound,           // 目标不存在
    BookInactive,       // 图书已下架
    NoStock,            // 可借数量为 0
    StockBelowBorrowed, // 新馆藏量低于已借出数量
    HasActiveLoans,     // 存在未归还记录
    DuplicateLoan,      // 同一读者已持有同一书目未归还记录
    LoanNotOwned,       // 借阅记录不属于当前读者
    AlreadyReturned,    // 记录已归还
    DatabaseError,      // 数据库执行失败
};

inline bool isSuccess(BusinessError error)
{
    return error == BusinessError::None;
}

// 统一的操作结果：失败时必带可显示的提示。
struct OperationResult {
    BusinessError error = BusinessError::None;
    QString message;

    bool ok() const { return isSuccess(error); }

    static OperationResult success() { return {}; }

    static OperationResult failure(BusinessError error, const QString &message)
    {
        return OperationResult{error, message};
    }
};
