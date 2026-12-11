# 1 号模块测试记录

日期：2026-12-09　|　分支：本地开发（未提交）　|　模块：`src/catalog/`

## 1. 环境

| 项目 | 版本 / 路径 |
| --- | --- |
| 系统 | Windows 10/11 x64 |
| Qt | 6.12.0 `mingw_64`，`C:\Qt\6.12.0\mingw_64` |
| 编译器 | MinGW GCC 13.1.0（`C:\Qt\Tools\mingw1310_64`） |
| 构建 | CMake 3.30.5 + Ninja；另有 `tools/build-local.ps1` 直连 g++ 方案 |
| 数据库 | SQLite（Qt `QSQLITE` 驱动，随 Qt 安装） |
| 测试框架 | Qt Test 6.12.0 |

## 2. 构建与运行

推荐方式（普通 PowerShell）：

```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
cmake --build build
ctest --test-dir build --output-on-failure
```

在 DSH 沙箱终端里，CMake 的 `try_compile` 子进程会卡在 ABI 检测，因此本次验收使用直连脚本：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build-local.ps1 -Run
.\build-local\catalog_demo.exe            # 本地演示窗口
.\build-local\catalog_demo.exe --screenshot out.png --tab 1
```

脚本产物在 `build-local/`，数据库文件在 `.test-work/`，均不入库。

## 3. 结果汇总

```
18 passed, 0 failed   (tst_catalog      书目服务与库存规则)
 8 passed, 0 failed   (tst_catalog_ui   界面装配与渲染)
```

合计 22 个业务用例 + 4 个生命周期钩子，全部通过。

## 4. 服务层用例（`tests/tst_catalog.cpp`）

| 用例 | 验证点 | 结果 |
| --- | --- | --- |
| `addBookMakesItSearchable` | 新增后总量 = 可借量，读者可查到 | 通过 |
| `addBookRejectsDuplicateCodeIgnoringCase` | `B-2001` 与 `b-2001` 视为重复，提示可见 | 通过 |
| `addBookRequiresAdmin` | 读者 / 无效会话被拒绝（`PermissionDenied` / `NotAuthenticated`） | 通过 |
| `addBookValidatesFields` | 空书名、空编号、总量 0 被拒绝且不落库 | 通过 |
| `searchMatchesTitleAuthorAndCode` | 书名 / 作者 / 编号三路匹配，空关键字返回全部 | 通过 |
| `searchEscapesLikeWildcards` | `%`、`_` 按字面量匹配，不会误命中 | 通过 |
| `readerCannotSeeInactiveBooks` | 下架后读者查询、按 id 取书均不可见 | 通过 |
| `adminCanListInactiveBooks` | 管理员勾选"显示已下架"可看到，状态正确 | 通过 |
| `editingProfileKeepsStock` | 改书名 / 作者不影响库存 | 通过 |
| `raisingTotalKeepsBorrowedCount` | 总量 2→5 时已借 1 不变，可借 1→4；再降到 1 后可借 0 | 通过 |
| `totalBelowBorrowedIsRejected` | 已借 1 册时把总量改成 0 被拒绝，数据未变 | 通过 |
| `deactivateBlockedWhileLoanOpen` | 有未归还记录时下架返回 `HasActiveLoans` | 通过 |
| `deactivateAfterReturnKeepsHistory` | 归还后可下架，`loans` 行仍在，管理员仍可查到该书 | 通过 |
| `reactivateMakesBookVisibleAgain` | 恢复上架后读者重新可查 | 通过 |
| `failedInsertRollsBack` | 用触发器注入写入失败，返回 `DatabaseError` 且无脏数据 | 通过 |
| `invalidSessionIsRejected` | 有 id 无角色视为未登录 | 通过 |

## 5. 界面用例（`tests/tst_catalog_ui.cpp`）

| 用例 | 验证点 | 结果 |
| --- | --- | --- |
| `pageListsBooksWithStock` | 7 列齐全，馆藏 / 可借 / 借出 / 状态与库一致，默认隐藏已下架 | 通过 |
| `searchFiltersRows` | 搜索命中 1 行；无结果显示 0 行；清空恢复 | 通过 |
| `inactiveBooksHiddenUntilToggled` | 勾选后多出下架书目且状态为"已下架" | 通过 |
| `selectionDrivesButtons` | 未选中时三个按钮禁用；选中在架 / 下架行时按钮状态正确 | 通过 |
| `loanPageRendersRecords` | 借阅记录 5 列渲染，未归还显示"—"，汇总数字正确 | 通过 |
| `loanPageShowsFailureMessage` | 接口失败时清空表格并显示业务提示 | 通过 |

## 6. 界面截图

图书管理页（可借为 0 的行标红，下架书目默认隐藏）：

![图书管理页](images/catalog.png)

全馆借阅记录页（数据来自 `ILoanQuery` 契约）：

![全馆借阅记录页](images/loans.png)

## 7. 对应验收标准

| 规划中的验收点 | 覆盖用例 |
| --- | --- |
| 新增后可查询 | `addBookMakesItSearchable`、`pageListsBooksWithStock` |
| 重复编号有提示 | `addBookRejectsDuplicateCodeIgnoringCase` |
| 库存调整符合规则 | `raisingTotalKeepsBorrowedCount`、`totalBelowBorrowedIsRejected` |
| 下架后读者查不到该书 | `readerCannotSeeInactiveBooks`、`inactiveBooksHiddenUntilToggled` |
| 历史借阅仍可查 | `deactivateAfterReturnKeepsHistory` |

## 8. 已知限制

1. 建表脚本是**测试用契约副本**（`tests/fixtures/schema_contract.sql`），3 号的
   `db/schema.sql` 落地后应替换，并优先用 3 号的初始化脚本跑同一批用例。
2. `UserSession` 与错误码是 1 号起草的共享头，等 4 号、3 号的正式版本合并。
3. 全馆借阅页的数据源在演示程序里是临时 SQL 替身 `DemoTemporaryLoanQuery`，
   正式联调必须换成 3 号的 `listLoans`。
4. 暂无分页、排序切换、批量导入导出；书目列表按书名排序，中文按码位排序，
   未做拼音排序。
5. 未做并发压力测试；库存并发只依赖条件 `UPDATE` 与事务保护。
6. 界面文案是硬编码中文，未接 Qt 翻译文件。
