#ifndef LOGINWIDGET_H
#define LOGINWIDGET_H

#include <QWidget>

class QLineEdit;
class QLabel;

// 登录界面：校验用户名与密码，成功后通知主界面。
class LoginWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LoginWidget(QWidget *parent = nullptr);

    void resetForLogout();

signals:
    void loginSucceeded(int userId, const QString &fullname);

private:
    void attemptLogin();
    void openRegisterDialog();

    QLineEdit *m_userEdit;
    QLineEdit *m_passwordEdit;
    QLabel *m_statusLabel;
};

#endif // LOGINWIDGET_H
