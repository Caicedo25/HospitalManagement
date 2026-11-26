#include "patientpage.h"
#include "dbmanager.h"
#include "patienteditdialog.h"

#include <QColor>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>
#include <QVariant>

namespace {

// 性别列代理：下拉框编辑，数据库存储 0（女）/ 1（男）。
class SexDelegate : public QStyledItemDelegate
{
public:
    explicit SexDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &,
                          const QModelIndex &) const override
    {
        QComboBox *editor = new QComboBox(parent);
        editor->addItem(QStringLiteral("女"), 0);
        editor->addItem(QStringLiteral("男"), 1);
        return editor;
    }

    void setEditorData(QWidget *editor, const QModelIndex &index) const override
    {
        QComboBox *combo = qobject_cast<QComboBox *>(editor);
        if (!combo)
            return;
        combo->setCurrentIndex(combo->findData(index.data(Qt::EditRole).toInt()));
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override
    {
        QComboBox *combo = qobject_cast<QComboBox *>(editor);
        if (!combo)
            return;
        model->setData(index, combo->currentData().toInt(), Qt::EditRole);
    }
};

// 出生日期列代理：日历控件编辑。
class BirthDateDelegate : public QStyledItemDelegate
{
public:
    explicit BirthDateDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &,
                          const QModelIndex &) const override
    {
        QDateEdit *editor = new QDateEdit(parent);
        editor->setCalendarPopup(true);
        editor->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
        editor->setMaximumDate(QDate::currentDate());
        return editor;
    }

    void setEditorData(QWidget *editor, const QModelIndex &index) const override
    {
        QDateEdit *dateEdit = qobject_cast<QDateEdit *>(editor);
        if (!dateEdit)
            return;
        const QDate date = index.data(Qt::EditRole).toDate();
        dateEdit->setDate(date.isValid() ? date : QDate(1990, 1, 1));
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override
    {
        QDateEdit *dateEdit = qobject_cast<QDateEdit *>(editor);
        if (!dateEdit)
            return;
        model->setData(index, dateEdit->date(), Qt::EditRole);
    }
};

// 身高 / 体重列代理：限定范围的小数输入框。
class DecimalDelegate : public QStyledItemDelegate
{
public:
    explicit DecimalDelegate(const QString &suffix, QObject *parent = nullptr)
        : QStyledItemDelegate(parent), m_suffix(suffix) {}

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &,
                          const QModelIndex &) const override
    {
        QDoubleSpinBox *editor = new QDoubleSpinBox(parent);
        editor->setRange(0.0, 300.0);
        editor->setDecimals(1);
        editor->setSuffix(m_suffix);
        return editor;
    }

    void setEditorData(QWidget *editor, const QModelIndex &index) const override
    {
        QDoubleSpinBox *spinBox = qobject_cast<QDoubleSpinBox *>(editor);
        if (!spinBox)
            return;
        spinBox->setValue(index.data(Qt::EditRole).toDouble());
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override
    {
        QDoubleSpinBox *spinBox = qobject_cast<QDoubleSpinBox *>(editor);
        if (!spinBox)
            return;
        model->setData(index, spinBox->value(), Qt::EditRole);
    }

private:
    QString m_suffix;
};

} // namespace

PatientTableModel::PatientTableModel(QObject *parent, const QSqlDatabase &db)
    : QSqlTableModel(parent, db)
{
}

QVariant PatientTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    // 注意：这里必须使用无参 record()。QSqlQueryModel::record(row) 内部会回调
    // 虚函数 data()，在此处会造成无限递归导致栈溢出。
    const QString field = record().fieldName(index.column());
    const QVariant rawValue = QSqlTableModel::data(index, Qt::DisplayRole);

    if (role == Qt::DisplayRole) {
        if (field == QStringLiteral("sex"))
            return rawValue.toInt() == 1 ? QStringLiteral("男") : QStringLiteral("女");
        if (field == QStringLiteral("dob"))
            return rawValue.toDate().toString(QStringLiteral("yyyy-MM-dd"));
        if (field == QStringLiteral("height") || field == QStringLiteral("weight"))
            return QString::number(rawValue.toDouble(), 'f', 1);
        if (field == QStringLiteral("age"))
            return QStringLiteral("%1 岁").arg(rawValue.toInt());
    } else if (role == Qt::TextAlignmentRole) {
        return QVariant(int(Qt::AlignCenter));
    } else if (role == Qt::ForegroundRole) {
        if (field == QStringLiteral("sex"))
            return QColor(rawValue.toInt() == 1 ? QStringLiteral("#1565c0")
                                                : QStringLiteral("#c2185b"));
    }

    return QSqlTableModel::data(index, role);
}

QVariant PatientTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        const QString field = record().fieldName(section);
        if (field == QStringLiteral("id")) return QStringLiteral("编号");
        if (field == QStringLiteral("name")) return QStringLiteral("姓名");
        if (field == QStringLiteral("id_card")) return QStringLiteral("身份证号");
        if (field == QStringLiteral("sex")) return QStringLiteral("性别");
        if (field == QStringLiteral("dob")) return QStringLiteral("出生日期");
        if (field == QStringLiteral("height")) return QStringLiteral("身高(cm)");
        if (field == QStringLiteral("weight")) return QStringLiteral("体重(kg)");
        if (field == QStringLiteral("mobile_phone")) return QStringLiteral("手机号");
        if (field == QStringLiteral("age")) return QStringLiteral("年龄");
        if (field == QStringLiteral("created_timestamp")) return QStringLiteral("建档时间");
    }
    return QSqlTableModel::headerData(section, orientation, role);
}

PatientPage::PatientPage(int userId, QWidget *parent)
    : QWidget(parent)
    , m_userId(userId)
    , m_submitting(false)
{
    setupUi();
    setupDelegates();
    refresh();
}

void PatientPage::setupUi()
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 12, 18, 16);
    layout->setSpacing(8);

    QToolBar *toolBar = new QToolBar(this);
    toolBar->setMovable(false);
    toolBar->setFloatable(false);
    toolBar->setIconSize(QSize(16, 16));

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("输入姓名 / 身份证号 / 手机号"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setFixedWidth(260);
    toolBar->addWidget(m_searchEdit);

    QPushButton *findButton = new QPushButton(QStringLiteral("查找"), this);
    findButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton *resetButton = new QPushButton(QStringLiteral("重置"), this);
    QPushButton *addButton = new QPushButton(QStringLiteral("添加"), this);
    QPushButton *editButton = new QPushButton(QStringLiteral("修改"), this);
    QPushButton *deleteButton = new QPushButton(QStringLiteral("删除"), this);
    deleteButton->setObjectName(QStringLiteral("dangerButton"));

    toolBar->addWidget(findButton);
    toolBar->addWidget(resetButton);
    toolBar->addSeparator();
    toolBar->addWidget(addButton);
    toolBar->addWidget(editButton);
    toolBar->addWidget(deleteButton);
    layout->addWidget(toolBar);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    layout->addWidget(m_statusLabel);

    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("dataView"));
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked
                            | QAbstractItemView::SelectedClicked
                            | QAbstractItemView::EditKeyPressed);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setStretchLastSection(false);
    m_view->setWordWrap(false);
    layout->addWidget(m_view, 1);

    m_model = new PatientTableModel(this, DatabaseManager::instance().database());
    m_model->setTable(QStringLiteral("patient"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setSort(0, Qt::AscendingOrder);
    m_model->select();
    m_view->setModel(m_model);

    m_view->setColumnWidth(0, 70);    // 编号
    m_view->setColumnWidth(2, 200);   // 身份证号（18 位需完整显示）
    m_view->setColumnWidth(3, 70);    // 性别
    m_view->setColumnWidth(4, 120);   // 出生日期
    m_view->setColumnWidth(5, 100);   // 身高
    m_view->setColumnWidth(6, 100);   // 体重
    m_view->setColumnWidth(7, 150);   // 手机号
    m_view->setColumnWidth(8, 80);    // 年龄
    // 姓名列占据剩余宽度，避免把“年龄”等短列拉得很宽
    m_view->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_view->setColumnHidden(m_model->fieldIndex(QStringLiteral("created_timestamp")), true);

    connect(findButton, &QPushButton::clicked, this, &PatientPage::applyFilter);
    connect(resetButton, &QPushButton::clicked, this, &PatientPage::resetFilter);
    connect(addButton, &QPushButton::clicked, this, &PatientPage::addPatient);
    connect(editButton, &QPushButton::clicked, this, &PatientPage::editPatient);
    connect(deleteButton, &QPushButton::clicked, this, &PatientPage::deletePatient);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientPage::applyFilter);
    connect(m_model, &QSqlTableModel::dataChanged, this, &PatientPage::handleModelDataChanged);
}

void PatientPage::setupDelegates()
{
    m_view->setItemDelegateForColumn(m_model->fieldIndex(QStringLiteral("sex")), new SexDelegate(this));
    m_view->setItemDelegateForColumn(m_model->fieldIndex(QStringLiteral("dob")), new BirthDateDelegate(this));
    m_view->setItemDelegateForColumn(m_model->fieldIndex(QStringLiteral("height")),
                                     new DecimalDelegate(QStringLiteral(" cm"), this));
    m_view->setItemDelegateForColumn(m_model->fieldIndex(QStringLiteral("weight")),
                                     new DecimalDelegate(QStringLiteral(" kg"), this));
}

void PatientPage::refresh()
{
    m_model->select();
    updateStatus();
}

void PatientPage::applyFilter()
{
    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        m_model->setFilter(QString());
    } else {
        QString escaped = keyword;
        escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
        m_model->setFilter(QStringLiteral("name LIKE '%%1%' OR id_card LIKE '%%1%' OR mobile_phone LIKE '%%1%'")
                           .arg(escaped));
    }
    refresh();
}

void PatientPage::resetFilter()
{
    m_searchEdit->clear();
    m_model->setFilter(QString());
    refresh();
    m_searchEdit->setFocus();
}

void PatientPage::updateStatus()
{
    const int count = m_model->rowCount();
    const QString keyword = m_searchEdit->text().trimmed();

    if (count == 0 && !keyword.isEmpty()) {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #d97706;"));
        m_statusLabel->setText(QStringLiteral("未找到与“%1”匹配的患者记录，请更换关键字或点击“重置”。")
                               .arg(keyword));
    } else if (count == 0) {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #6b7a90;"));
        m_statusLabel->setText(QStringLiteral("暂无患者记录，请点击“添加”录入第一位患者。"));
    } else {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #4a5a70;"));
        if (keyword.isEmpty())
            m_statusLabel->setText(QStringLiteral("共 %1 条患者记录，双击单元格可直接修改。" ).arg(count));
        else
            m_statusLabel->setText(QStringLiteral("查询到 %1 条与“%2”匹配的患者记录。").arg(count).arg(keyword));
    }
}

int PatientPage::selectedPatientId() const
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return -1;
    return m_model->record(rows.first().row()).value(QStringLiteral("id")).toInt();
}

void PatientPage::selectPatientById(int id)
{
    const int idColumn = m_model->fieldIndex(QStringLiteral("id"));
    for (int row = 0; row < m_model->rowCount(); ++row) {
        if (m_model->record(row).value(idColumn).toInt() == id) {
            m_view->selectRow(row);
            m_view->scrollTo(m_model->index(row, 0));
            return;
        }
    }
}

void PatientPage::addPatient()
{
    PatientEditDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const PatientData data = dialog.patientData();

    QSqlQuery check(DatabaseManager::instance().database());
    check.prepare(QStringLiteral("SELECT COUNT(*) FROM patient WHERE id_card = ?"));
    check.addBindValue(data.idCard);
    if (check.exec() && check.next() && check.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("新增失败"),
                             QStringLiteral("身份证号 %1 已存在，不能重复建档。").arg(data.idCard));
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("INSERT INTO patient (id_card, name, sex, dob, height, weight, mobile_phone, age) "
                                 "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(data.idCard);
    query.addBindValue(data.name);
    query.addBindValue(data.sex);
    query.addBindValue(data.dob.toString(QStringLiteral("yyyy-MM-dd")));
    query.addBindValue(data.height);
    query.addBindValue(data.weight);
    query.addBindValue(data.mobile);
    query.addBindValue(data.age);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("新增失败"),
                              QStringLiteral("写入数据库失败：\n%1").arg(query.lastError().text()));
        return;
    }

    const int newId = query.lastInsertId().toInt();
    DatabaseManager::instance().writeLog(m_userId,
                                         QStringLiteral("新增患者：%1（ID:%2）").arg(data.name).arg(newId));
    refresh();
    selectPatientById(newId);
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("新增成功：%1，患者编号 %2。").arg(data.name).arg(newId));
}

void PatientPage::editPatient()
{
    const int id = selectedPatientId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要修改的患者记录。"));
        return;
    }

    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    const QSqlRecord record = m_model->record(rows.first().row());

    PatientData data;
    data.id = id;
    data.name = record.value(QStringLiteral("name")).toString();
    data.idCard = record.value(QStringLiteral("id_card")).toString();
    data.sex = record.value(QStringLiteral("sex")).toInt();
    data.dob = record.value(QStringLiteral("dob")).toDate();
    data.height = record.value(QStringLiteral("height")).toDouble();
    data.weight = record.value(QStringLiteral("weight")).toDouble();
    data.mobile = record.value(QStringLiteral("mobile_phone")).toString();
    data.age = record.value(QStringLiteral("age")).toInt();

    PatientEditDialog dialog(data, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const PatientData updated = dialog.patientData();

    QSqlQuery check(DatabaseManager::instance().database());
    check.prepare(QStringLiteral("SELECT COUNT(*) FROM patient WHERE id_card = ? AND id <> ?"));
    check.addBindValue(updated.idCard);
    check.addBindValue(id);
    if (check.exec() && check.next() && check.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("修改失败"),
                             QStringLiteral("身份证号 %1 已被其他患者使用。").arg(updated.idCard));
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("UPDATE patient SET id_card = ?, name = ?, sex = ?, dob = ?, "
                                 "height = ?, weight = ?, mobile_phone = ?, age = ? WHERE id = ?"));
    query.addBindValue(updated.idCard);
    query.addBindValue(updated.name);
    query.addBindValue(updated.sex);
    query.addBindValue(updated.dob.toString(QStringLiteral("yyyy-MM-dd")));
    query.addBindValue(updated.height);
    query.addBindValue(updated.weight);
    query.addBindValue(updated.mobile);
    query.addBindValue(updated.age);
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("修改失败"),
                              QStringLiteral("更新数据库失败：\n%1").arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().writeLog(m_userId,
                                         QStringLiteral("修改患者信息：%1（ID:%2）").arg(updated.name).arg(id));
    refresh();
    selectPatientById(id);
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("修改成功：%1 的信息已保存并刷新。").arg(updated.name));
}

void PatientPage::deletePatient()
{
    const int id = selectedPatientId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要删除的患者记录。"));
        return;
    }

    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    const QString name = m_model->record(rows.first().row()).value(QStringLiteral("name")).toString();

    QMessageBox box(QMessageBox::Warning, QStringLiteral("确认删除"),
                    QStringLiteral("确定要删除患者“%1”（编号 %2）的档案吗？\n删除后无法恢复。")
                    .arg(name).arg(id), QMessageBox::NoButton, this);
    QPushButton *deleteButton = box.addButton(QStringLiteral("删除"), QMessageBox::DestructiveRole);
    QPushButton *cancelButton = box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    box.setDefaultButton(cancelButton);
    box.exec();
    if (box.clickedButton() != deleteButton)
        return;

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("DELETE FROM patient WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("删除记录失败：\n%1").arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().writeLog(m_userId,
                                         QStringLiteral("删除患者：%1（ID:%2）").arg(name).arg(id));
    refresh();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("已删除患者“%1”，列表已刷新。").arg(name));
}

void PatientPage::handleModelDataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight,
                                         const QVector<int> &roles)
{
    Q_UNUSED(bottomRight)
    Q_UNUSED(roles)

    if (m_submitting || !topLeft.isValid())
        return;

    m_submitting = true;
    const QSqlRecord record = m_model->record(topLeft.row());
    const int id = record.value(QStringLiteral("id")).toInt();
    const QString name = record.value(QStringLiteral("name")).toString();

    if (!m_model->submitAll()) {
        QMessageBox::warning(this, QStringLiteral("保存失败"),
                             QStringLiteral("表格修改未能写入数据库：\n%1")
                             .arg(m_model->lastError().text()));
        m_model->revertAll();
    } else {
        DatabaseManager::instance().writeLog(m_userId,
                                             QStringLiteral("修改患者信息：%1（ID:%2，表格内编辑）")
                                             .arg(name).arg(id));
    }

    m_model->select();
    updateStatus();
    m_submitting = false;
}
