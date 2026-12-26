# 图书管理系统展示优化完成记录（管理员端与读者端）

日期：2026-12-26　|　依据：`图书管理系统展示优化清单_管理员端与读者端.md`　|　基线：`main` `9e5d7d3`

## 1. 完成情况

### 1.1 管理员端（本次改动）

| 清单要求 | 实现 |
| --- | --- |
| 管理员“借阅记录”增加应还时间、超期状态/天数列 | `AdminLoanPage` 由 7 列扩为 8 列：记录号、图书编号、书名、读者、借出时间、**应还时间**、归还时间、**状态**。未归还但超期显示红色“超期 N 天”，未超期显示橙色“未归还”，已归还显示绿色“已归还” |
| 超期记录使用红色/橙色状态标识 | 超期红色 `#c62828`、未还橙色 `#ef6c00`、已还绿色 `#2e7d32`；状态项 tooltip 给出超期提醒 |
| 管理员借阅页增加筛选：全部 / 仅未归还 / 仅超期 / 仅已归还 | 新增筛选下拉框（`loanFilterCombo`），按当前 `listLoans` 结果过滤；仅超期只取未归还且已超期记录 |
| 顶部统计栏显示全馆借阅总数、当前未还数量、当前超期数量 | 顶部汇总：`全馆共 N 笔借阅，当前未还 M 笔，超期 K 笔`；筛选时追加当前显示笔数 |
| “借还办理”归还列表显示应还时间和超期天数 | `AdminCirculationPage` 未还记录表增加“应还时间”“超期状态”两列，超期显示红色“超期 N 天” |
| 表格列宽和状态颜色更统一、日期不被截断 | 管理员两张表的时间列显示“月-日”，完整 ISO 时间放在 tooltip；列宽按实际内容调整，长书名/读者名配合 tooltip 查看完整内容 |

### 1.2 读者端（最新 `main` 已具备，本次复核并补充截图）

最新 `main`（PR #19/#20 集成）已经实现清单的读者端要求，本次未重复改动读者代码，仅复核并重新截图：

- “我的借阅”：应还时间列、剩余天数/超期天数（超期红色）、仅超期筛选、在借/超期/总记录汇总、未归还优先排序；
- “图书查询”：进入即默认展示在架图书，支持分类、仅看可借、组合筛选、分页（每页 10 条）、排序与重置；
- 读者侧数据来自 3 号 `LoanRecord.dueAt/isOverdue/overdueDays` 与书目分类字段，界面与新库/旧库迁移后的数据一致。

## 2. 改动文件

- `src/catalog/admin_loan_page.h`、`src/catalog/admin_loan_page.cpp`：8 列表格、日期/超期显示、筛选、顶部统计。
- `src/catalog/admin_circulation_page.cpp`：归还列表增加应还时间与超期状态列。
- `tests/tst_catalog_ui.cpp`：`loanPageRendersRecords` 更新为 8 列与筛选断言，并断言顶部统计文案。

## 3. 自动化测试结果

环境：Windows 11 x64、Qt 6.12.0 `mingw_64`、MinGW GCC 13.1.0、CMake 3.30.5 + Ninja；基线 `main` `9e5d7d3`。

```text
tst_catalog             18 passed, 0 failed
tst_catalog_ui          13 passed, 0 failed
tst_reader              24 passed, 0 failed
tst_admin_circulation    6 passed, 0 failed
```

CTest 中 `catalog_service`、`catalog_ui`、`accounts`、`reader`、`circulation_rollback`、`admin_circulation`
等 6 组通过；`tst_accounts_ui`、`tst_library_integration`、`tst_demo_catalog`、`tst_circulation_due_statistics`
在本机开发沙箱中因 `QTemporaryDir` 新建目录 ACL 限制失败（SQLite 无法写入临时目录），与本轮展示改动无关，
评审环境可复跑全部 10 组。

## 4. 截图说明

以下截图均从 `main` `9e5d7d3` + 本 PR 改动的真实程序截取，使用最新四位学号演示账号：
管理员张永昌 `25334162`、读者洪祥 `25334044`（密码为本人学号）。为展示超期样式，截图使用的临时演示库
把一笔未还记录的应还日期调整为已过期；仓库内 `db/demo-data.sql` 未修改。

管理员借阅记录：

![管理员借阅记录：应还时间、超期状态、顶部统计与筛选](images/admin-loans-due.png)

管理员借还办理（归还列表包含应还时间/超期状态）：

![管理员借还办理](images/admin-circulation.png)

读者图书查询（默认浏览、分类、仅看可借、分页）：

![读者图书查询](images/reader-search-default.png)

读者我的借阅（应还时间、超期提示与统计）：

![读者我的借阅](images/reader-my-loans-due.png)

## 5. 未纳入本轮

续借、预约、罚金、多分馆、单册条码、手机端、云端同步不在清单要求内，本轮未做。
