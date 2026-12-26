# 读者端功能与交付包验收记录

2026 年 12 月 26 日，Windows 11 x64，Qt 6.9.3，MinGW GCC 13.1.0，Release。

本次在 `c251091` 上集成 [PR #19](https://github.com/zczczc875/qt-library-management/pull/19) 的 `50cffed`，本地应用版本为 `1c952e9`。上一版记录见 [导航精简与界面验收](final-test-record-17fc93c.md)。

## 读者端验收

- 图书查询默认列出 67 种在架图书。按关键字、分类和可借状态筛选后，对完整结果排序，每页显示 10 条。按书名升序连续翻完 7 页，书目编号无重复，末页显示 7 种。
- 读者会话无效时，查询页显示服务返回的错误。正常查询且没有匹配书目时显示无结果提示。
- 在“仅超期”视图中保持页面打开，测试借阅跨过应还时间后，超期计数由 0 变为 1，对应记录自动出现并标红。归还后保留归还时间。
- 模拟旧演示库已有 2 号“计算机”和 9 号“武侠”分类。连续两次初始化后，15 种武侠和 50 种世界名著分类正确，手工设置的“计算机”分类保持不变。

[读者端测试记录](test-report-2.md) 包含队友在 PR 中提供的界面截图。本轮使用自动化测试核对交互和数据。

## 构建与回归

qmake 和 CMake 两种 Release 工程均编译成功。CTest 10 组全部通过，打包时复测 10 组全部通过。逐项运行 Qt Test 共 99 条通过记录，含初始化和清理钩子，无失败或跳过。

| 测试程序 | 通过记录 |
| --- | ---: |
| `tst_accounts` | 7 |
| `tst_accounts_ui` | 6 |
| `tst_admin_circulation` | 6 |
| `tst_catalog` | 18 |
| `tst_catalog_ui` | 13 |
| `tst_circulation_due_statistics` | 8 |
| `tst_circulation_rollback` | 6 |
| `tst_demo_catalog` | 8 |
| `tst_library_integration` | 3 |
| `tst_reader` | 24 |

## Windows 运行包

将 ZIP 解压到独立目录，在 PATH 仅保留 Windows 系统路径、清除 Qt 插件路径变量的环境下，以新建临时库启动演示版。程序从包内加载 Qt6Core、qwindows 和 qsqlite。SQLite 完整性和外键检查通过，演示库有 68 种图书、1000 册，67 种在架。测试未改动用户数据库。

| 文件 | 字节 | SHA-256 |
| --- | ---: | --- |
| `qt-library-management-windows.zip` | 29,575,943 | `E2B4A5871D6AF10E046C6318B73C744C6FA18EC421CCB2DC1AB03F47399F40D1` |
| `qt-library-management.exe` | 3,824,353 | `BD75506C1D2F7404D78C1DB939315B6345C505563B22F880A82D2844BF916A4C` |

本轮只在本机验证了运行包的演示模式。第二台 Windows 电脑的人工验收仍待完成，见 [打包与启动验收](windows-packaging.md)。
