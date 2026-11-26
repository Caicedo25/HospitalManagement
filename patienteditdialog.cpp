#include "patienteditdialog.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

PatientEditDialog::PatientEditDialog(QWidget *parent)
    : QDialog(parent)
    , m_editMode(false)
{
    buildUi();
}

PatientEditDialog::PatientEditDialog(const PatientData &data, QWidget *parent)
    : QDialog(parent)
    , m_data(data)
    , m_editMode(true)
{
    buildUi();
}

void PatientEditDialog::buildUi()
{
    setWindowTitle(m_editMode ? QStringLiteral("编辑患者信息") : QStringLiteral("新增患者信息"));
    setObjectName(QStringLiteral("patientEditDialog"));
    setMinimumWidth(430);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(12);

    QLabel *title = new QLabel(m_editMode ? QStringLiteral("编辑患者信息")
                                          : QStringLiteral("新增患者信息"), this);
    title->setObjectName(QStringLiteral("dialogTitle"));
    root->addWidget(title);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setSpacing(10);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setReadOnly(true);
    m_idEdit->setText(m_editMode ? QString::number(m_data.id)
                                 : QStringLiteral("保存后由系统自动生成"));

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("必填，患者姓名"));
    m_nameEdit->setText(m_data.name);

    m_idCardEdit = new QLineEdit(this);
    m_idCardEdit->setPlaceholderText(QStringLiteral("必填，18 位身份证号"));
    m_idCardEdit->setMaxLength(18);
    m_idCardEdit->setText(m_data.idCard);

    m_sexBox = new QComboBox(this);
    m_sexBox->addItem(QStringLiteral("女"), 0);
    m_sexBox->addItem(QStringLiteral("男"), 1);
    m_sexBox->setCurrentIndex(qMax(0, m_sexBox->findData(m_editMode ? m_data.sex : 1)));

    m_dobEdit = new QDateEdit(this);
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setMaximumDate(QDate::currentDate());
    m_dobEdit->setDate(m_editMode && m_data.dob.isValid() ? m_data.dob : QDate(1990, 1, 1));

    m_ageHint = new QLabel(this);
    m_ageHint->setObjectName(QStringLiteral("hintLabel"));

    m_heightBox = new QDoubleSpinBox(this);
    m_heightBox->setRange(0.0, 250.0);
    m_heightBox->setDecimals(1);
    m_heightBox->setSuffix(QStringLiteral(" cm"));
    m_heightBox->setValue(m_editMode ? m_data.height : 170.0);

    m_weightBox = new QDoubleSpinBox(this);
    m_weightBox->setRange(0.0, 300.0);
    m_weightBox->setDecimals(1);
    m_weightBox->setSuffix(QStringLiteral(" kg"));
    m_weightBox->setValue(m_editMode ? m_data.weight : 60.0);

    m_mobileEdit = new QLineEdit(this);
    m_mobileEdit->setPlaceholderText(QStringLiteral("必填，11 位手机号"));
    m_mobileEdit->setMaxLength(11);
    m_mobileEdit->setText(m_data.mobile);

    form->addRow(QStringLiteral("ID："), m_idEdit);
    form->addRow(QStringLiteral("姓名："), m_nameEdit);
    form->addRow(QStringLiteral("身份证："), m_idCardEdit);
    form->addRow(QStringLiteral("性别："), m_sexBox);
    form->addRow(QStringLiteral("出生日期："), m_dobEdit);
    form->addRow(QString(), m_ageHint);
    form->addRow(QStringLiteral("身高："), m_heightBox);
    form->addRow(QStringLiteral("体重："), m_weightBox);
    form->addRow(QStringLiteral("手机号："), m_mobileEdit);

    root->addLayout(form);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(this);
    QPushButton *saveButton = buttonBox->addButton(QStringLiteral("保存"), QDialogButtonBox::AcceptRole);
    QPushButton *cancelButton = buttonBox->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
    saveButton->setDefault(true);
    root->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &PatientEditDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &PatientEditDialog::reject);
    connect(m_dobEdit, &QDateEdit::dateChanged, this, [this]() { updateAgeHint(); });

    updateAgeHint();
    m_nameEdit->setFocus();
}

void PatientEditDialog::updateAgeHint()
{
    m_ageHint->setText(QStringLiteral("年龄：%1 岁（根据出生日期自动计算）")
                       .arg(calculateAge(m_dobEdit->date())));
}

int PatientEditDialog::calculateAge(const QDate &date) const
{
    if (!date.isValid())
        return 0;
    const QDate today = QDate::currentDate();
    int age = today.year() - date.year();
    if (today < date.addYears(age))
        --age;
    return qMax(0, age);
}

void PatientEditDialog::accept()
{
    const QString name = m_nameEdit->text().trimmed();
    const QString idCard = m_idCardEdit->text().trimmed().toUpper();
    const QString mobile = m_mobileEdit->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("请填写患者姓名。"));
        m_nameEdit->setFocus();
        return;
    }
    if (!QRegularExpression(QStringLiteral("^\\d{17}[0-9X]$")).match(idCard).hasMatch()) {
        QMessageBox::warning(this, QStringLiteral("校验失败"),
                             QStringLiteral("身份证号格式不正确，应为 18 位（末位可为 X）。"));
        m_idCardEdit->setFocus();
        return;
    }
    if (!QRegularExpression(QStringLiteral("^1\\d{10}$")).match(mobile).hasMatch()) {
        QMessageBox::warning(this, QStringLiteral("校验失败"),
                             QStringLiteral("手机号格式不正确，应为 11 位数字且以 1 开头。"));
        m_mobileEdit->setFocus();
        return;
    }
    if (m_heightBox->value() <= 0.0) {
        QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("身高必须大于 0。"));
        m_heightBox->setFocus();
        return;
    }
    if (m_weightBox->value() <= 0.0) {
        QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("体重必须大于 0。"));
        m_weightBox->setFocus();
        return;
    }

    m_data.id = m_editMode ? m_data.id : 0;
    m_data.name = name;
    m_data.idCard = idCard;
    m_data.sex = m_sexBox->currentData().toInt();
    m_data.dob = m_dobEdit->date();
    m_data.height = m_heightBox->value();
    m_data.weight = m_weightBox->value();
    m_data.mobile = mobile;
    m_data.age = calculateAge(m_data.dob);

    QDialog::accept();
}

PatientData PatientEditDialog::patientData() const
{
    return m_data;
}
