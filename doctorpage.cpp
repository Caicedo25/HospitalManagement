#include "doctorpage.h"
#include "dbmanager.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QSqlRecord>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

namespace {

// 新增 / 编辑医生对话框。
class DoctorEditDialog : public QDialog
{
public:
    DoctorEditDialog(const QString &title, const QString &employeeNo,
                     const QString &name, int departmentId, QWidget *parent)
        : QDialog(parent)
    {
        setWindowTitle(title);
        setObjectName(QStringLiteral("doctorEditDialog"));
        setMinimumWidth(400);

        QVBoxLayout *root = new QVBoxLayout(this);
        root->setContentsMargins(24, 20, 24, 20);
        root->setSpacing(12);

        QLabel *heading = new QLabel(title, this);
        heading->setObjectName(QStringLiteral("dialogTitle"));
        root->addWidget(heading);

        QFormLayout *form = new QFormLayout;
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->setSpacing(10);

        m_employeeNoEdit = new QLineEdit(this);
        m_employeeNoEdit->setPlaceholderText(QStringLiteral("例如：D005"));
        m_employeeNoEdit->setText(employeeNo);

        m_nameEdit = new QLineEdit(this);
        m_nameEdit->setPlaceholderText(QStringLiteral("医生姓名"));
        m_nameEdit->setText(name);

        m_departmentBox = new QComboBox(this);
        QSqlQuery query(DatabaseManager::instance().database());
        query.exec(QStringLiteral("SELECT id, name FROM department ORDER BY id"));
        while (query.next())
            m_departmentBox->addItem(query.value(1).toString(), query.value(0).toInt());
        const int index = m_departmentBox->findData(departmentId);
        if (index >= 0)
            m_departmentBox->setCurrentIndex(index);

        form->addRow(QStringLiteral("工号："), m_employeeNoEdit);
        form->addRow(QStringLiteral("姓名："), m_nameEdit);
        form->addRow(QStringLiteral("科室："), m_departmentBox);
        root->addLayout(form);

        QDialogButtonBox *buttons = new QDialogButtonBox(this);
        QPushButton *saveButton = buttons->addButton(QStringLiteral("保存"), QDialogButtonBox::AcceptRole);
        QPushButton *cancelButton = buttons->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
        Q_UNUSED(cancelButton)
        saveButton->setObjectName(QStringLiteral("primaryButton"));
        saveButton->setDefault(true);
        root->addWidget(buttons);

        connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
            if (m_employeeNoEdit->text().trimmed().isEmpty()) {
                QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("请填写医生工号。"));
                m_employeeNoEdit->setFocus();
                return;
            }
            if (m_nameEdit->text().trimmed().isEmpty()) {
                QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("请填写医生姓名。"));
                m_nameEdit->setFocus();
                return;
            }
            if (m_departmentBox->count() == 0) {
                QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("请先创建科室。"));
                return;
            }
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        m_nameEdit->setFocus();
    }

    QString employeeNo() const { return m_employeeNoEdit->text().trimmed(); }
    QString doctorName() const { return m_nameEdit->text().trimmed(); }
    int departmentId() const { return m_departmentBox->currentData().toInt(); }

private:
    QLineEdit *m_employeeNoEdit;
    QLineEdit *m_nameEdit;
    QComboBox *m_departmentBox;
};

QPushButton *createButton(const QString &text, const QString &objectName, QWidget *parent)
{
    QPushButton *button = new QPushButton(text, parent);
    if (!objectName.isEmpty())
        button->setObjectName(objectName);
    return button;
}

} // namespace

DoctorPage::DoctorPage(int userId, QWidget *parent)
    : QWidget(parent)
    , m_userId(userId)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 12, 18, 16);
    layout->setSpacing(8);

    QToolBar *toolBar = new QToolBar(this);
    toolBar->setMovable(false);
    toolBar->setFloatable(false);
    QPushButton *addButton = createButton(QStringLiteral("添加医生"), QStringLiteral("primaryButton"), this);
    QPushButton *editButton = createButton(QStringLiteral("修改"), QString(), this);
    QPushButton *deleteButton = createButton(QStringLiteral("删除"), QStringLiteral("dangerButton"), this);
    QPushButton *refreshButton = createButton(QStringLiteral("刷新"), QString(), this);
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

    connect(addButton, &QPushButton::clicked, this, [this]() { addDoctor(); });
    connect(editButton, &QPushButton::clicked, this, [this]() { editDoctor(); });
    connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteDoctor(); });
    connect(refreshButton, &QPushButton::clicked, this, [this]() { refresh(); });
    connect(m_view, &QTableView::doubleClicked, this, [this]() { editDoctor(); });

    refresh();
}

void DoctorPage::refresh()
{
    QSqlQuery query(DatabaseManager::instance().database());
    query.exec(QStringLiteral("SELECT d.id, d.employee_no, d.name, "
                              "IFNULL(dp.name, '未分配') AS department_name, d.department_id "
                              "FROM doctor d LEFT JOIN department dp ON d.department_id = dp.id "
                              "ORDER BY d.id"));
    if (query.lastError().isValid()) {
        m_statusLabel->setText(QStringLiteral("查询医生信息失败：%1").arg(query.lastError().text()));
        return;
    }

    m_model->setQuery(query);
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("工号"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("所属科室"));

    m_view->setColumnWidth(0, 70);
    m_view->setColumnWidth(1, 130);
    m_view->setColumnWidth(2, 150);
    m_view->setColumnHidden(4, true);
    // 科室名称作为文本列占据剩余宽度，其余列保持固定宽度
    m_view->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    const int count = m_model->rowCount();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #4a5a70;"));
    if (count == 0)
        m_statusLabel->setText(QStringLiteral("暂无医生记录，请点击“添加医生”录入。"));
    else
        m_statusLabel->setText(QStringLiteral("共 %1 名医生，双击行可修改。").arg(count));
}

int DoctorPage::selectedDoctorId() const
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return -1;
    return m_model->record(rows.first().row()).value(0).toInt();
}

void DoctorPage::addDoctor()
{
    QSqlQuery checkDepartment(DatabaseManager::instance().database());
    if (checkDepartment.exec(QStringLiteral("SELECT COUNT(*) FROM department")) && checkDepartment.next()
            && checkDepartment.value(0).toInt() == 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("当前没有科室信息，请先在“科室管理”中添加科室。"));
        return;
    }

    DoctorEditDialog dialog(QStringLiteral("新增医生"), QString(), QString(), 0, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery duplicate(DatabaseManager::instance().database());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM doctor WHERE employee_no = ?"));
    duplicate.addBindValue(dialog.employeeNo());
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("新增失败"),
                             QStringLiteral("工号 %1 已存在。").arg(dialog.employeeNo()));
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("INSERT INTO doctor (employee_no, name, department_id) VALUES (?, ?, ?)"));
    query.addBindValue(dialog.employeeNo());
    query.addBindValue(dialog.doctorName());
    query.addBindValue(dialog.departmentId());
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("新增失败"),
                              QStringLiteral("写入数据库失败：\n%1").arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().writeLog(m_userId,
                                         QStringLiteral("新增医生：%1（工号 %2）")
                                         .arg(dialog.doctorName(), dialog.employeeNo()));
    refresh();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("新增医生“%1”成功。").arg(dialog.doctorName()));
}

void DoctorPage::editDoctor()
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要修改的医生。"));
        return;
    }

    const QSqlRecord record = m_model->record(rows.first().row());
    const int id = record.value(0).toInt();
    DoctorEditDialog dialog(QStringLiteral("编辑医生"),
                            record.value(1).toString(),
                            record.value(2).toString(),
                            record.value(4).toInt(),
                            this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery duplicate(DatabaseManager::instance().database());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM doctor WHERE employee_no = ? AND id <> ?"));
    duplicate.addBindValue(dialog.employeeNo());
    duplicate.addBindValue(id);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("修改失败"),
                             QStringLiteral("工号 %1 已被其他医生使用。").arg(dialog.employeeNo()));
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("UPDATE doctor SET employee_no = ?, name = ?, department_id = ? WHERE id = ?"));
    query.addBindValue(dialog.employeeNo());
    query.addBindValue(dialog.doctorName());
    query.addBindValue(dialog.departmentId());
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("修改失败"),
                              QStringLiteral("更新数据库失败：\n%1").arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().writeLog(m_userId,
                                         QStringLiteral("修改医生信息：%1（ID:%2）")
                                         .arg(dialog.doctorName()).arg(id));
    refresh();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("医生“%1”的信息已更新。").arg(dialog.doctorName()));
}

void DoctorPage::deleteDoctor()
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要删除的医生。"));
        return;
    }

    const QSqlRecord record = m_model->record(rows.first().row());
    const int id = record.value(0).toInt();
    const QString name = record.value(2).toString();

    QMessageBox box(QMessageBox::Warning, QStringLiteral("确认删除"),
                    QStringLiteral("确定要删除医生“%1”（编号 %2）吗？").arg(name).arg(id),
                    QMessageBox::NoButton, this);
    QPushButton *deleteButton = box.addButton(QStringLiteral("删除"), QMessageBox::DestructiveRole);
    QPushButton *cancelButton = box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    box.setDefaultButton(cancelButton);
    box.exec();
    if (box.clickedButton() != deleteButton)
        return;

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("DELETE FROM doctor WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("删除医生失败：\n%1").arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().writeLog(m_userId,
                                         QStringLiteral("删除医生：%1（ID:%2）").arg(name).arg(id));
    refresh();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("已删除医生“%1”。").arg(name));
}
