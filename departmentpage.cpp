#include "departmentpage.h"
#include "dbmanager.h"

#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QSqlRecord>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

DepartmentPage::DepartmentPage(int userId, QWidget *parent)
    : QWidget(parent)
    , m_userId(userId)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 12, 18, 16);
    layout->setSpacing(8);

    QToolBar *toolBar = new QToolBar(this);
    toolBar->setMovable(false);
    toolBar->setFloatable(false);

    QPushButton *addButton = new QPushButton(QStringLiteral("添加科室"), this);
    addButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton *editButton = new QPushButton(QStringLiteral("修改名称"), this);
    QPushButton *deleteButton = new QPushButton(QStringLiteral("删除"), this);
    deleteButton->setObjectName(QStringLiteral("dangerButton"));
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), this);

    toolBar->addWidget(addButton);
    toolBar->addWidget(editButton);
    toolBar->addWidget(deleteButton);
    toolBar->addSeparator();
    toolBar->addWidget(refreshButton);
    layout->addWidget(toolBar);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    layout->addWidget(m_statusLabel);

    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("dataView"));
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setStretchLastSection(false);
    layout->addWidget(m_view, 1);

    m_model = new QSqlQueryModel(this);
    m_view->setModel(m_model);

    connect(addButton, &QPushButton::clicked, this, [this]() { addDepartment(); });
    connect(editButton, &QPushButton::clicked, this, [this]() { editDepartment(); });
    connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteDepartment(); });
    connect(refreshButton, &QPushButton::clicked, this, [this]() { refresh(); });

    refresh();
}

void DepartmentPage::refresh()
{
    QSqlQuery query(DatabaseManager::instance().database());
    query.exec(QStringLiteral("SELECT d.id, d.name, COUNT(doc.id) AS doctor_count "
                              "FROM department d LEFT JOIN doctor doc ON doc.department_id = d.id "
                              "GROUP BY d.id, d.name ORDER BY d.id"));
    if (query.lastError().isValid()) {
        m_statusLabel->setText(QStringLiteral("查询科室信息失败：%1").arg(query.lastError().text()));
        return;
    }

    m_model->setQuery(query);
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("医生人数"));

    m_view->setColumnWidth(0, 90);
    m_view->setColumnWidth(2, 120);
    // 科室名称占据剩余宽度，医生人数保持固定宽度
    m_view->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    const int count = m_model->rowCount();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #4a5a70;"));
    if (count == 0)
        m_statusLabel->setText(QStringLiteral("暂无科室记录，请点击“添加科室”录入。"));
    else
        m_statusLabel->setText(QStringLiteral("共 %1 个科室。删除科室前需先移除该科室下的医生。").arg(count));
}

int DepartmentPage::selectedDepartmentId() const
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return -1;
    return m_model->record(rows.first().row()).value(0).toInt();
}

void DepartmentPage::addDepartment()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("添加科室"),
                                               QStringLiteral("科室名称："), QLineEdit::Normal,
                                               QString(), &ok).trimmed();
    if (!ok || name.isEmpty()) {
        if (ok)
            QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("科室名称不能为空。"));
        return;
    }

    QSqlQuery duplicate(DatabaseManager::instance().database());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM department WHERE name = ?"));
    duplicate.addBindValue(name);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("添加失败"),
                             QStringLiteral("科室“%1”已存在。").arg(name));
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("INSERT INTO department (name) VALUES (?)"));
    query.addBindValue(name);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"),
                              QStringLiteral("写入数据库失败：\n%1").arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().writeLog(m_userId, QStringLiteral("新增科室：%1").arg(name));
    refresh();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("已新增科室“%1”。").arg(name));
}

void DepartmentPage::editDepartment()
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要修改的科室。"));
        return;
    }

    const QSqlRecord record = m_model->record(rows.first().row());
    const int id = record.value(0).toInt();
    const QString oldName = record.value(1).toString();

    bool ok = false;
    const QString newName = QInputDialog::getText(this, QStringLiteral("修改科室名称"),
                                                  QStringLiteral("科室名称："), QLineEdit::Normal,
                                                  oldName, &ok).trimmed();
    if (!ok || newName.isEmpty()) {
        if (ok)
            QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("科室名称不能为空。"));
        return;
    }
    if (newName == oldName)
        return;

    QSqlQuery duplicate(DatabaseManager::instance().database());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM department WHERE name = ? AND id <> ?"));
    duplicate.addBindValue(newName);
    duplicate.addBindValue(id);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("修改失败"),
                             QStringLiteral("科室“%1”已存在。").arg(newName));
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("UPDATE department SET name = ? WHERE id = ?"));
    query.addBindValue(newName);
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("修改失败"),
                              QStringLiteral("更新数据库失败：\n%1").arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().writeLog(m_userId,
                                         QStringLiteral("修改科室名称：%1 → %2").arg(oldName, newName));
    refresh();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("科室“%1”已更名为“%2”。").arg(oldName, newName));
}

void DepartmentPage::deleteDepartment()
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要删除的科室。"));
        return;
    }

    const QSqlRecord record = m_model->record(rows.first().row());
    const int id = record.value(0).toInt();
    const QString name = record.value(1).toString();
    const int doctorCount = record.value(2).toInt();

    if (doctorCount > 0) {
        QMessageBox::warning(this, QStringLiteral("无法删除"),
                             QStringLiteral("科室“%1”下还有 %2 名医生，请先调整医生所属科室。")
                             .arg(name).arg(doctorCount));
        return;
    }

    QMessageBox box(QMessageBox::Warning, QStringLiteral("确认删除"),
                    QStringLiteral("确定要删除空科室“%1”（编号 %2）吗？").arg(name).arg(id),
                    QMessageBox::NoButton, this);
    QPushButton *deleteButton = box.addButton(QStringLiteral("删除"), QMessageBox::DestructiveRole);
    QPushButton *cancelButton = box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    box.setDefaultButton(cancelButton);
    box.exec();
    if (box.clickedButton() != deleteButton)
        return;

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("DELETE FROM department WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("删除科室失败：\n%1").arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().writeLog(m_userId, QStringLiteral("删除科室：%1（ID:%2）").arg(name).arg(id));
    refresh();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("已删除科室“%1”。").arg(name));
}
