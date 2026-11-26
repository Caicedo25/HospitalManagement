#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QSqlQueryModel;
class QTableView;

// 操作记录页（选做）：查询用户登录及患者 / 医生 / 科室维护记录。
class HistoryPage : public QWidget
{
public:
    explicit HistoryPage(QWidget *parent = nullptr);

    void refresh();

private:
    QSqlQueryModel *m_model;
    QTableView *m_view;
    QLineEdit *m_searchEdit;
    QLabel *m_statusLabel;
};

#endif // HISTORYPAGE_H
