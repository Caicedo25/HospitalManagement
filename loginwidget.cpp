#include "loginwidget.h"
#include "dbmanager.h"

#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

namespace {

// 注册对话框：仅在本文件内部使用，因此不单独建立类文件。
class RegisterDialog : public QDialog
{
public:
    explicit RegisterDialog(QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("注册新用户"));
        setObjectName(QStringLiteral("registerDialog"));
        setMinimumWidth(380);

        QVBoxLayout *root = new QVBoxLayout(this);
        root->setContentsMargins(24, 20, 24, 20);
        root->setSpacing(12);

        QLabel *title = new QLabel(QStringLiteral("创建系统账号"), this);
        title->setObjectName(QStringLiteral("dialogTitle"));
        root->addWidget(title);

        QFormLayout *form = new QFormLayout;
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->setSpacing(10);

        m_fullnameEdit = new QLineEdit(this);
        m_fullnameEdit->setPlaceholderText(QStringLiteral("例如：张三"));
        m_usernameEdit = new QLineEdit(this);
        m_usernameEdit->setPlaceholderText(QStringLiteral("登录名，至少 3 个字符"));
        m_passwordEdit = new QLineEdit(this);
        m_passwordEdit->setEchoMode(QLineEdit::Password);
        m_passwordEdit->setPlaceholderText(QStringLiteral("密码，至少 6 位"));
        m_confirmEdit = new QLineEdit(this);
        m_confirmEdit->setEchoMode(QLineEdit::Password);
        m_confirmEdit->setPlaceholderText(QStringLiteral("再次输入密码"));

        form->addRow(QStringLiteral("姓名："), m_fullnameEdit);
        form->addRow(QStringLiteral("用户名："), m_usernameEdit);
        form->addRow(QStringLiteral("密码："), m_passwordEdit);
        form->addRow(QStringLiteral("确认密码："), m_confirmEdit);
        root->addLayout(form);

        m_statusLabel = new QLabel(this);
        m_statusLabel->setObjectName(QStringLiteral("formStatus"));
        m_statusLabel->setWordWrap(true);
        root->addWidget(m_statusLabel);

        QHBoxLayout *buttons = new QHBoxLayout;
        buttons->addStretch();
        QPushButton *cancelButton = new QPushButton(QStringLiteral("取消"), this);
        QPushButton *okButton = new QPushButton(QStringLiteral("注册"), this);
        okButton->setObjectName(QStringLiteral("primaryButton"));
        okButton->setDefault(true);
        buttons->addWidget(cancelButton);
        buttons->addWidget(okButton);
        root->addLayout(buttons);

        connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
        connect(okButton, &QPushButton::clicked, this, [this]() { submit(); });
        connect(m_confirmEdit, &QLineEdit::returnPressed, this, [this]() { submit(); });
    }

    QString username() const
    {
        return m_usernameEdit->text().trimmed();
    }

private:
    void submit()
    {
        const QString fullname = m_fullnameEdit->text().trimmed();
        const QString username = m_usernameEdit->text().trimmed();
        const QString password = m_passwordEdit->text();
        const QString confirm = m_confirmEdit->text();

        if (fullname.isEmpty()) {
            showError(QStringLiteral("请填写姓名。"));
            m_fullnameEdit->setFocus();
            return;
        }
        if (username.size() < 3) {
            showError(QStringLiteral("用户名至少需要 3 个字符。"));
            m_usernameEdit->setFocus();
            return;
        }
        if (!QRegularExpression(QStringLiteral("^[A-Za-z0-9_]+$")).match(username).hasMatch()) {
            showError(QStringLiteral("用户名只能包含字母、数字或下划线。"));
            m_usernameEdit->setFocus();
            return;
        }
        if (password.size() < 6) {
            showError(QStringLiteral("密码至少需要 6 位。"));
            m_passwordEdit->setFocus();
            return;
        }
        if (password != confirm) {
            showError(QStringLiteral("两次输入的密码不一致。"));
            m_confirmEdit->setFocus();
            return;
        }

        QSqlQuery check(DatabaseManager::instance().database());
        check.prepare(QStringLiteral("SELECT COUNT(*) FROM users WHERE username = ?"));
        check.addBindValue(username);
        if (!check.exec() || !check.next()) {
            showError(QStringLiteral("查询用户信息失败：%1").arg(check.lastError().text()));
            return;
        }
        if (check.value(0).toInt() > 0) {
            showError(QStringLiteral("该用户名已被注册，请更换后重试。"));
            m_usernameEdit->setFocus();
            return;
        }

        QSqlQuery query(DatabaseManager::instance().database());
        query.prepare(QStringLiteral("INSERT INTO users (fullname, username, password) VALUES (?, ?, ?)"));
        query.addBindValue(fullname);
        query.addBindValue(username);
        query.addBindValue(DatabaseManager::hashPassword(password));
        if (!query.exec()) {
            showError(QStringLiteral("注册失败：%1").arg(query.lastError().text()));
            return;
        }

        QMessageBox::information(this, QStringLiteral("注册成功"),
                                 QStringLiteral("账号 %1 已创建，请返回登录界面登录。").arg(username));
        accept();
    }

    void showError(const QString &text)
    {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #d93025;"));
        m_statusLabel->setText(text);
    }

    QLineEdit *m_fullnameEdit;
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QLineEdit *m_confirmEdit;
    QLabel *m_statusLabel;
};

} // namespace

LoginWidget::LoginWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("loginRoot"));
    setWindowTitle(QStringLiteral("登录 - 医院诊疗信息管理系统"));
    setFixedSize(560, 500);

    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 36, 40, 24);
    outer->addStretch();

    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setMaximumWidth(440);

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(36, 28, 36, 24);
    cardLayout->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("医院诊疗信息管理系统"), card);
    title->setObjectName(QStringLiteral("appTitle"));
    title->setAlignment(Qt::AlignCenter);
    QLabel *subtitle = new QLabel(QStringLiteral("Hospital Patient Information Management System"), card);
    subtitle->setObjectName(QStringLiteral("appSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);

    cardLayout->addWidget(title);
    cardLayout->addWidget(subtitle);
    cardLayout->addSpacing(10);

    QLabel *userLabel = new QLabel(QStringLiteral("用户名"), card);
    userLabel->setObjectName(QStringLiteral("fieldLabel"));
    m_userEdit = new QLineEdit(card);
    m_userEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_userEdit->setText(QStringLiteral("admin"));
    m_userEdit->setClearButtonEnabled(true);

    QLabel *passwordLabel = new QLabel(QStringLiteral("密    码"), card);
    passwordLabel->setObjectName(QStringLiteral("fieldLabel"));
    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setClearButtonEnabled(true);

    cardLayout->addWidget(userLabel);
    cardLayout->addWidget(m_userEdit);
    cardLayout->addWidget(passwordLabel);
    cardLayout->addWidget(m_passwordEdit);

    m_statusLabel = new QLabel(card);
    m_statusLabel->setObjectName(QStringLiteral("formStatus"));
    m_statusLabel->setMinimumHeight(22);
    m_statusLabel->setWordWrap(true);
    cardLayout->addWidget(m_statusLabel);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->setSpacing(12);
    QPushButton *registerButton = new QPushButton(QStringLiteral("注册"), card);
    registerButton->setObjectName(QStringLiteral("linkButton"));
    QPushButton *loginButton = new QPushButton(QStringLiteral("登 录"), card);
    loginButton->setObjectName(QStringLiteral("primaryButton"));
    loginButton->setDefault(true);
    loginButton->setMinimumHeight(38);
    registerButton->setMinimumHeight(38);
    buttons->addWidget(registerButton);
    buttons->addWidget(loginButton, 2);

    cardLayout->addSpacing(4);
    cardLayout->addLayout(buttons);

    QLabel *hint = new QLabel(QStringLiteral("默认账号：admin    默认密码：123456"), card);
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setAlignment(Qt::AlignCenter);
    cardLayout->addSpacing(6);
    cardLayout->addWidget(hint);

    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();

    QLabel *footer = new QLabel(QStringLiteral("开发者：刘金煌    学号：2024414290121"), this);
    footer->setObjectName(QStringLiteral("footerLabel"));
    footer->setAlignment(Qt::AlignCenter);
    outer->addWidget(footer);

    connect(loginButton, &QPushButton::clicked, this, &LoginWidget::attemptLogin);
    connect(registerButton, &QPushButton::clicked, this, &LoginWidget::openRegisterDialog);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginWidget::attemptLogin);
}

void LoginWidget::resetForLogout()
{
    m_statusLabel->clear();
    m_passwordEdit->clear();
    m_userEdit->setFocus();
    m_userEdit->selectAll();
}

void LoginWidget::attemptLogin()
{
    const QString username = m_userEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #d93025;"));
        m_statusLabel->setText(QStringLiteral("用户名和密码均不能为空。"));
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("SELECT id, fullname, password FROM users WHERE username = ?"));
    query.addBindValue(username);
    if (!query.exec()) {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #d93025;"));
        m_statusLabel->setText(QStringLiteral("登录查询失败：%1").arg(query.lastError().text()));
        return;
    }

    if (!query.next()) {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #d93025;"));
        m_statusLabel->setText(QStringLiteral("用户名不存在，请检查后重试。"));
        m_passwordEdit->clear();
        return;
    }

    const int userId = query.value(0).toInt();
    const QString fullname = query.value(1).toString();
    const QString storedHash = query.value(2).toString();

    if (storedHash != DatabaseManager::hashPassword(password)) {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #d93025;"));
        m_statusLabel->setText(QStringLiteral("密码错误，请重新输入。"));
        m_passwordEdit->clear();
        m_passwordEdit->setFocus();
        return;
    }

    DatabaseManager::instance().writeLog(userId, QStringLiteral("用户登录系统"));
    m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
    m_statusLabel->setText(QStringLiteral("登录成功，正在进入系统……"));
    m_passwordEdit->clear();
    emit loginSucceeded(userId, fullname);
}

void LoginWidget::openRegisterDialog()
{
    RegisterDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        m_userEdit->setText(dialog.username());
        m_passwordEdit->clear();
        m_passwordEdit->setFocus();
        m_statusLabel->setStyleSheet(QStringLiteral("color: #1e7d32;"));
        m_statusLabel->setText(QStringLiteral("注册成功，请使用新账号登录。"));
    }
}
