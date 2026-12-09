# Qt 图书馆管理系统

软件工程初级实训课程项目。四人协作完成一个 Windows 桌面程序，覆盖图书管理、读者查询、借书和还书。

**当前阶段：账号模块初版可运行。** 项目统一使用 C++、Qt 6 Widgets 和 SQLite。四号已完成登录、角色分流与管理员读者管理原型；书目、借还和 SQLite 仓储等待对应模块接入。首轮联调目标仍是跑通「管理员录入图书 → 读者登录查书 → 借出 → 归还 → 核对库存和记录」。

| 成员 | 负责模块 |
| --- | --- |
| 1 号 | 管理员图书管理、全馆借阅记录页面 |
| 2 号 | 读者端查书、借还操作、个人借阅记录页面 |
| 3 号 | SQLite 表结构、借还业务、库存一致性 |
| 4 号 | 登录、角色分流、管理员读者管理 |

[查看完整分工、模块边界、接口和验收标准](docs/project-plan.md)

## 当前实现

- 登录窗口、错误提示和已停用账号拦截。
- PBKDF2-SHA256 带盐密码哈希。
- `UserSession` 统一会话与管理员/读者角色分流。
- 管理员读者列表、搜索、新增、编辑、停用和启用。
- 未归还图书读者禁止停用的业务钩子。
- SQLite 账号仓储适配，等待三号的数据库连接初始化后直接注入。
- 登录页、管理员工作台和读者工作台统一使用用户提供的馆舍照片作为直接背景；界面采用米白页头、青绿背景和砖红导航。
- 账号服务单元测试。

账号接口、演示账号和 SQLite 接入约定见 [账号与会话接口说明](docs/accounts-interface.md)。

当前界面截图见 [docs/screenshots](docs/screenshots)。

注册、勾选后的免密自动登录和验证码属于后续范围扩展，接口与数据库影响见 [PR_DESCRIPTION.md](PR_DESCRIPTION.md)。

## 本地运行

无需安装 Qt，直接双击项目根目录的 `run-app.cmd`，或运行：

```text
dist/qt-library-management/qt-library-management.exe
```

演示账号：

| 身份 | 用户名 | 密码 |
| --- | --- | --- |
| 管理员 | `admin` | `Admin123` |
| 读者 | `reader` | `Reader123` |
| 已停用读者 | `disabled_reader` | `Reader123` |
| 借阅中读者 | `loan_reader` | `Reader123` |

使用 Qt Creator 打开 `qt-library-management.pro`，选择 Qt 6 Kit 后构建运行。命令行构建示例：

```powershell
qmake qt-library-management.pro
mingw32-make
```

账号测试工程位于 `tests/accounts/accounts_tests.pro`。
