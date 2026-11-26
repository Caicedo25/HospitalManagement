#ifndef PATIENTEDITDIALOG_H
#define PATIENTEDITDIALOG_H

#include <QDate>
#include <QDialog>
#include <QString>

class QLineEdit;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;

struct PatientData
{
    int id = 0;
    QString name;
    QString idCard;
    int sex = 1;
    QDate dob;
    double height = 0.0;
    double weight = 0.0;
    QString mobile;
    int age = 0;
};

// 新增 / 编辑患者信息对话框，负责界面字段的有效性校验。
class PatientEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PatientEditDialog(QWidget *parent = nullptr);
    PatientEditDialog(const PatientData &data, QWidget *parent = nullptr);

    PatientData patientData() const;

protected:
    void accept() override;

private:
    void buildUi();
    void updateAgeHint();
    int calculateAge(const QDate &date) const;

    PatientData m_data;
    bool m_editMode;
    QLineEdit *m_idEdit;
    QLineEdit *m_nameEdit;
    QLineEdit *m_idCardEdit;
    QComboBox *m_sexBox;
    QDateEdit *m_dobEdit;
    QDoubleSpinBox *m_heightBox;
    QDoubleSpinBox *m_weightBox;
    QLineEdit *m_mobileEdit;
    QLabel *m_ageHint;
};

#endif // PATIENTEDITDIALOG_H
