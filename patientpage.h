#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QSqlTableModel>
#include <QWidget>

class QLabel;
class QLineEdit;
class QTableView;

// 患者表模型：把数据库字段转换为中文表头，并对性别、日期、身高体重做显示格式化。
class PatientTableModel : public QSqlTableModel
{
    Q_OBJECT

public:
    PatientTableModel(QObject *parent, const QSqlDatabase &db);

    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
};

// 患者管理页：列表显示、关键字查询、新增、修改、删除。
class PatientPage : public QWidget
{
    Q_OBJECT

public:
    explicit PatientPage(int userId, QWidget *parent = nullptr);

    void refresh();

private:
    void setupUi();
    void setupDelegates();
    void applyFilter();
    void resetFilter();
    void addPatient();
    void editPatient();
    void deletePatient();
    void updateStatus();
    int selectedPatientId() const;
    void selectPatientById(int id);
    void handleModelDataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight,
                                const QVector<int> &roles);

    int m_userId;
    PatientTableModel *m_model;
    QTableView *m_view;
    QLineEdit *m_searchEdit;
    QLabel *m_statusLabel;
    bool m_submitting;
};

#endif // PATIENTPAGE_H
