#ifndef DOCTORPAGE_H
#define DOCTORPAGE_H

#include <QWidget>

class QLabel;
class QSqlQueryModel;
class QTableView;

// 医生管理页（选做）：显示医生与所属科室，支持新增、修改、删除。
class DoctorPage : public QWidget
{
public:
    explicit DoctorPage(int userId, QWidget *parent = nullptr);

    void refresh();

private:
    void addDoctor();
    void editDoctor();
    void deleteDoctor();
    int selectedDoctorId() const;

    int m_userId;
    QSqlQueryModel *m_model;
    QTableView *m_view;
    QLabel *m_statusLabel;
};

#endif // DOCTORPAGE_H
