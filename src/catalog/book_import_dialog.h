#pragma once

#include "catalog/book_service.h"
#include <QDialog>
#include <QFileInfo>

class QPushButton;
class QLabel;
class QTableWidget;

class BookImportDialog : public QDialog {
public:
    BookImportDialog(CatalogService *service, const UserSession &session, QWidget *parent = nullptr);
    void previewFile(const QString &path);
    bool completed() const { return m_completed; }
    const BookImportResult &resultData() const { return m_result; }

private:
    void chooseFile();
    void saveTemplate();
    void confirm();
    void render(bool completed);

    CatalogService *m_service;
    UserSession m_session;
    QFileInfo m_source;
    BookImportResult m_result;
    bool m_completed = false;
    QLabel *m_filename;
    QLabel *m_summary;
    QLabel *m_note;
    QTableWidget *m_table;
    QPushButton *m_choose;
    QPushButton *m_template;
    QPushButton *m_import;
    QPushButton *m_open;
    QPushButton *m_close;
};
