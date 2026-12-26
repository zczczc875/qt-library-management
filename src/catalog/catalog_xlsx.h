#pragma once

#include <QList>
#include <QStringList>

namespace CatalogXlsx {

struct Row {
    int number = 0; // 工作表中的原始行号，从 1 开始。
    QStringList cells;
    QString error;
};

// 读取第一张工作表（含表头），跳过空行，按单元格坐标保留中间空列。
bool read(const QString &path, QList<Row> *rows, QString *error);

// 以纯文本保存所有单元格，避免把用户输入作为 Excel 公式执行。
bool write(const QString &path, const QStringList &headers, const QList<QStringList> &data,
           QString *error);

} // namespace CatalogXlsx
