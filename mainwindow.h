#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QLabel;
class QStackedWidget;
class QToolButton;
class PatientPage;
class DoctorPage;
class DepartmentPage;
class HistoryPage;

// 主界面：顶部工具栏 + QStackedWidget 多页面切换。
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(int userId, const QString &fullname, QWidget *parent = nullptr);

signals:
    void logoutRequested();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QWidget *createTopBar();
    QWidget *createWelcomePage();
    void switchToPage(int index);
    void refreshWelcomeStats();
    void logout();

    int m_userId;
    QString m_fullname;
    QStackedWidget *m_stack;
    QLabel *m_titleLabel;
    QToolButton *m_backButton;
    QLabel *m_userLabel;
    QLabel *m_statsLabel;
    PatientPage *m_patientPage;
    DoctorPage *m_doctorPage;
    DepartmentPage *m_departmentPage;
    HistoryPage *m_historyPage;
};

#endif // MAINWINDOW_H
