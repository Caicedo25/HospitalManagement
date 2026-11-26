#ifndef DEPARTMENTPAGE_H
#define DEPARTMENTPAGE_H

#include <QWidget>

class QLabel;
class QSqlQueryModel;
class QTableView;

// 科室管理页（选做）：显示科室及医生数量，支持新增、改名、删除。
class DepartmentPage : public QWidget
{
public:
    explicit DepartmentPage(int userId, QWidget *parent = nullptr);

    void refresh();

private:
    void addDepartment();
    void editDepartment();
    void deleteDepartment();
    int selectedDepartmentId() const;

    int m_userId;
    QSqlQueryModel *m_model;
    QTableView *m_view;
    QLabel *m_statusLabel;
};

#endif // DEPARTMENTPAGE_H
