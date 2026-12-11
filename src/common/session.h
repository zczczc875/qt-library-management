#pragma once

#include <QString>

// 共享会话类型（草案）。
// 正式版本由 4 号在 src/accounts/ 提供；字段与语义需在第一次联调前与 3 号、4 号确认。
// 1 号模块只依赖：userId 是否有效、role 是否为 admin。
enum class UserRole {
    Unknown = 0,
    Admin = 1,
    Reader = 2,
};

struct UserSession {
    int userId = 0;
    UserRole role = UserRole::Unknown;
    QString displayName;

    bool isValid() const { return userId > 0 && role != UserRole::Unknown; }
    bool isAdmin() const { return role == UserRole::Admin; }
    bool isReader() const { return role == UserRole::Reader; }
};
