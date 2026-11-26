#include "dbmanager.h"
#include "loginwidget.h"
#include "mainwindow.h"

#include <QApplication>
#include <QFont>
#include <QMessageBox>
#include <QScreen>
#include <QStyleFactory>

static QString applicationStyleSheet()
{
    return QStringLiteral(R"(
/* ============ 全局 ============ */
QWidget {
    font-family: "Microsoft YaHei", "PingFang SC", "Segoe UI", sans-serif;
    font-size: 14px;
    color: #23344d;
}
QLabel#appTitle {
    font-size: 24px;
    font-weight: bold;
    color: #1c3f7a;
}
QLabel#appSubtitle {
    font-size: 12px;
    color: #8a9bb3;
}
QLabel#fieldLabel {
    color: #556a85;
    font-size: 13px;
}
QLabel#footerLabel, QLabel#hintLabel {
    color: #8a9bb3;
    font-size: 12px;
}
QLabel#formStatus {
    font-size: 13px;
}
QLabel#dialogTitle {
    font-size: 18px;
    font-weight: bold;
    color: #1c3f7a;
}

/* ============ 登录界面 ============ */
QWidget#loginRoot {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                stop:0 #e8f1ff, stop:1 #f7fbff);
}
QFrame#loginCard {
    background: #ffffff;
    border: 1px solid #dbe6f5;
    border-radius: 14px;
}

/* ============ 输入控件 ============ */
QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox {
    background: #ffffff;
    border: 1px solid #c9d6e8;
    border-radius: 6px;
    padding: 7px 10px;
    min-height: 20px;
    selection-background-color: #2f6fed;
}
QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus {
    border: 1px solid #2f6fed;
}
QLineEdit:read-only {
    background: #f2f5fa;
    color: #7c8ea8;
}
QComboBox::drop-down, QDateEdit::drop-down {
    border: none;
    width: 22px;
}
QComboBox QAbstractItemView {
    background: #ffffff;
    border: 1px solid #c9d6e8;
    selection-background-color: #d9e7ff;
}

/* ============ 按钮 ============ */
QPushButton {
    background: #ffffff;
    border: 1px solid #c9d6e8;
    border-radius: 6px;
    padding: 7px 16px;
    color: #2b4368;
    min-height: 20px;
}
QPushButton:hover {
    background: #eef4ff;
    border-color: #9dbcf5;
}
QPushButton:pressed {
    background: #dde9ff;
}
QPushButton#primaryButton {
    background: #2f6fed;
    border: 1px solid #2f6fed;
    color: #ffffff;
    font-weight: bold;
}
QPushButton#primaryButton:hover {
    background: #1f5fd9;
    border-color: #1f5fd9;
}
QPushButton#primaryButton:pressed {
    background: #1a51bd;
}
QPushButton#dangerButton {
    background: #e55353;
    border: 1px solid #e55353;
    color: #ffffff;
}
QPushButton#dangerButton:hover {
    background: #d33f3f;
    border-color: #d33f3f;
}
QPushButton#linkButton {
    background: transparent;
    border: none;
    color: #2f6fed;
    padding: 4px 8px;
}
QPushButton#linkButton:hover {
    color: #1a51bd;
    text-decoration: underline;
}

/* ============ 主界面 ============ */
QWidget#mainCentral {
    background: #f4f8fd;
}
QWidget#topBar {
    background: #ffffff;
    border-bottom: 1px solid #e1e9f4;
}
QToolButton#backButton {
    background: #eef4ff;
    border: 1px solid #d4e2fb;
    border-radius: 6px;
    color: #2f6fed;
    font-size: 18px;
    min-width: 34px;
    min-height: 34px;
}
QToolButton#backButton:hover {
    background: #dde9ff;
}
QLabel#pageTitle {
    font-size: 18px;
    font-weight: bold;
    color: #1c3f7a;
}
QLabel#userLabel {
    color: #4a5a70;
}
QLabel#devLabel {
    color: #8a9bb3;
    font-size: 12px;
}
QLabel#welcomeTitle {
    font-size: 28px;
    font-weight: bold;
    color: #1c3f7a;
}
QLabel#welcomeSubtitle {
    font-size: 15px;
    color: #7c8ea8;
}
QLabel#statsLabel {
    font-size: 14px;
    color: #4a5a70;
}
QPushButton#cardButton {
    background: #ffffff;
    border: 1px solid #dbe6f5;
    border-radius: 12px;
    font-size: 16px;
    color: #23344d;
    padding: 12px;
}
QPushButton#cardButton:hover {
    border: 1px solid #2f6fed;
    background: #f5f9ff;
}

/* ============ 工具栏与表格 ============ */
QToolBar {
    background: transparent;
    border: none;
    spacing: 8px;
    padding: 4px 0;
}
QLabel#statusLabel {
    color: #4a5a70;
    padding: 2px;
}
QTableView#dataView {
    background: #ffffff;
    alternate-background-color: #f7faff;
    border: 1px solid #dbe6f5;
    border-radius: 6px;
    gridline-color: #edf2fa;
    selection-background-color: #d9e7ff;
    selection-color: #17325e;
}
QTableView#dataView::item {
    padding: 4px;
}
QHeaderView::section {
    background: #eef4ff;
    color: #274a80;
    padding: 7px 6px;
    border: none;
    border-right: 1px solid #dfe9f7;
    border-bottom: 1px solid #dfe9f7;
    font-weight: bold;
}
QTableView#dataView QTableCornerButton::section {
    background: #eef4ff;
    border: none;
}
QScrollBar:vertical {
    background: #f4f8fd;
    width: 10px;
    margin: 0;
}
QScrollBar::handle:vertical {
    background: #c9d6e8;
    border-radius: 5px;
    min-height: 30px;
}
QScrollBar::handle:vertical:hover {
    background: #a9bdd8;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0;
}

/* ============ 对话框 ============ */
QDialog {
    background: #ffffff;
}
QMessageBox {
    background: #ffffff;
}
)");
}

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QApplication app(argc, argv);
    QApplication::addLibraryPath(QCoreApplication::applicationDirPath() + QStringLiteral("/plugins"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei"), 10));
    app.setStyleSheet(applicationStyleSheet());
    app.setApplicationName(QStringLiteral("HospitalManagement"));
    app.setApplicationDisplayName(QStringLiteral("医院诊疗信息管理系统"));

    if (!DatabaseManager::instance().openDatabase()) {
        QMessageBox::critical(
                    nullptr, QStringLiteral("数据库连接失败"),
                    QStringLiteral("无法连接到医院数据库（%1）。\n\n错误信息：\n%2\n\n"
                                   "请检查：\n"
                                   "1. MySQL 服务是否已启动；\n"
                                   "2. 是否已执行 hospital_db.sql 创建数据库；\n"
                                   "3. QMYSQL 驱动插件与 libmysql.dll 是否已正确部署。")
                    .arg(DatabaseManager::instance().connectionInfo(),
                         DatabaseManager::instance().lastError()));
        return 1;
    }

    LoginWidget *loginWidget = new LoginWidget;
    const QRect screenGeometry = QApplication::primaryScreen()->availableGeometry();
    loginWidget->move(screenGeometry.center() - loginWidget->rect().center());

    MainWindow *mainWindow = nullptr;
    QObject::connect(loginWidget, &LoginWidget::loginSucceeded,
                     [&](int userId, const QString &fullname) {
        if (mainWindow)
            return;

        mainWindow = new MainWindow(userId, fullname);
        mainWindow->show();
        loginWidget->hide();

        QObject::connect(mainWindow, &MainWindow::logoutRequested, [&]() {
            loginWidget->resetForLogout();
            loginWidget->show();
            loginWidget->raise();
            loginWidget->activateWindow();
            if (mainWindow) {
                mainWindow->hide();
                mainWindow->deleteLater();
                mainWindow = nullptr;
            }
        });
    });

    loginWidget->show();
    const int result = app.exec();
    DatabaseManager::instance().closeDatabase();
    return result;
}
