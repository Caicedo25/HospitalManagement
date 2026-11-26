#include "mainwindow.h"
#include "dbmanager.h"
#include "departmentpage.h"
#include "doctorpage.h"
#include "historypage.h"
#include "patientpage.h"

#include <QCloseEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QStackedWidget>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

namespace {
const QString kPageTitles[] = {
    QStringLiteral("欢迎"),
    QStringLiteral("患者管理"),
    QStringLiteral("医生管理"),
    QStringLiteral("科室管理"),
    QStringLiteral("操作记录")
};
}

MainWindow::MainWindow(int userId, const QString &fullname, QWidget *parent)
    : QMainWindow(parent)
    , m_userId(userId)
    , m_fullname(fullname)
{
    setWindowTitle(QStringLiteral("医院诊疗信息管理系统"));
    resize(1120, 720);
    setMinimumSize(980, 640);

    QWidget *central = new QWidget(this);
    central->setObjectName(QStringLiteral("mainCentral"));
    QVBoxLayout *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    root->addWidget(createTopBar());

    m_stack = new QStackedWidget(central);
    m_stack->addWidget(createWelcomePage());
    m_patientPage = new PatientPage(userId, m_stack);
    m_doctorPage = new DoctorPage(userId, m_stack);
    m_departmentPage = new DepartmentPage(userId, m_stack);
    m_historyPage = new HistoryPage(m_stack);
    m_stack->addWidget(m_patientPage);
    m_stack->addWidget(m_doctorPage);
    m_stack->addWidget(m_departmentPage);
    m_stack->addWidget(m_historyPage);
    root->addWidget(m_stack, 1);

    setCentralWidget(central);
    switchToPage(0);
}

QWidget *MainWindow::createTopBar()
{
    QWidget *bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("topBar"));
    bar->setFixedHeight(58);

    QHBoxLayout *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(16, 8, 16, 8);
    layout->setSpacing(12);

    m_backButton = new QToolButton(bar);
    m_backButton->setObjectName(QStringLiteral("backButton"));
    m_backButton->setIcon(style()->standardIcon(QStyle::SP_ArrowBack));
    m_backButton->setIconSize(QSize(20, 20));
    m_backButton->setToolTip(QStringLiteral("返回欢迎页"));
    m_backButton->setCursor(Qt::PointingHandCursor);
    m_backButton->setVisible(false);

    m_titleLabel = new QLabel(QStringLiteral("欢迎"), bar);
    m_titleLabel->setObjectName(QStringLiteral("pageTitle"));

    m_userLabel = new QLabel(QStringLiteral("当前用户：%1").arg(m_fullname), bar);
    m_userLabel->setObjectName(QStringLiteral("userLabel"));

    QLabel *developerLabel = new QLabel(QStringLiteral("开发者：刘金煌　学号：2024414290121"), bar);
    developerLabel->setObjectName(QStringLiteral("devLabel"));

    QPushButton *logoutButton = new QPushButton(QStringLiteral("退出登录"), bar);
    logoutButton->setObjectName(QStringLiteral("linkButton"));
    logoutButton->setCursor(Qt::PointingHandCursor);

    layout->addWidget(m_backButton);
    layout->addWidget(m_titleLabel);
    layout->addStretch();
    layout->addWidget(m_userLabel);
    layout->addWidget(developerLabel);
    layout->addWidget(logoutButton);

    connect(m_backButton, &QToolButton::clicked, this, [this]() { switchToPage(0); });
    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::logout);
    return bar;
}

QWidget *MainWindow::createWelcomePage()
{
    QWidget *page = new QWidget(this);
    page->setObjectName(QStringLiteral("welcomePage"));

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(40, 50, 40, 40);
    layout->setSpacing(14);

    QLabel *title = new QLabel(QStringLiteral("欢迎使用医院诊疗信息管理系统"), page);
    title->setObjectName(QStringLiteral("welcomeTitle"));
    title->setAlignment(Qt::AlignCenter);

    QLabel *subtitle = new QLabel(QStringLiteral("请选择需要进入的功能模块"), page);
    subtitle->setObjectName(QStringLiteral("welcomeSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(26);

    QHBoxLayout *cards = new QHBoxLayout;
    cards->setSpacing(26);
    cards->addStretch();

    QPushButton *patientButton = new QPushButton(
                QStringLiteral("患者管理\n\n患者建档 · 查询 · 修改 · 删除"), page);
    patientButton->setObjectName(QStringLiteral("cardButton"));
    patientButton->setCursor(Qt::PointingHandCursor);

    QPushButton *doctorButton = new QPushButton(
                QStringLiteral("医生管理\n\n医生信息与科室归属维护"), page);
    doctorButton->setObjectName(QStringLiteral("cardButton"));
    doctorButton->setCursor(Qt::PointingHandCursor);

    QPushButton *departmentButton = new QPushButton(
                QStringLiteral("科室管理\n\n科室信息维护与统计"), page);
    departmentButton->setObjectName(QStringLiteral("cardButton"));
    departmentButton->setCursor(Qt::PointingHandCursor);

    const QSize cardSize(230, 145);
    patientButton->setFixedSize(cardSize);
    doctorButton->setFixedSize(cardSize);
    departmentButton->setFixedSize(cardSize);

    cards->addWidget(patientButton);
    cards->addWidget(doctorButton);
    cards->addWidget(departmentButton);
    cards->addStretch();
    layout->addLayout(cards);

    layout->addSpacing(18);
    m_statsLabel = new QLabel(page);
    m_statsLabel->setObjectName(QStringLiteral("statsLabel"));
    m_statsLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_statsLabel);

    QPushButton *historyButton = new QPushButton(QStringLiteral("查看操作记录 →"), page);
    historyButton->setObjectName(QStringLiteral("linkButton"));
    historyButton->setCursor(Qt::PointingHandCursor);
    QHBoxLayout *historyLayout = new QHBoxLayout;
    historyLayout->addStretch();
    historyLayout->addWidget(historyButton);
    historyLayout->addStretch();
    layout->addLayout(historyLayout);

    layout->addStretch();

    connect(patientButton, &QPushButton::clicked, this, [this]() { switchToPage(1); });
    connect(doctorButton, &QPushButton::clicked, this, [this]() { switchToPage(2); });
    connect(departmentButton, &QPushButton::clicked, this, [this]() { switchToPage(3); });
    connect(historyButton, &QPushButton::clicked, this, [this]() { switchToPage(4); });

    return page;
}

void MainWindow::switchToPage(int index)
{
    if (index < 0 || index >= m_stack->count())
        return;

    m_stack->setCurrentIndex(index);
    m_titleLabel->setText(kPageTitles[index]);
    m_backButton->setVisible(index != 0);

    switch (index) {
    case 0:
        refreshWelcomeStats();
        break;
    case 1:
        m_patientPage->refresh();
        break;
    case 2:
        m_doctorPage->refresh();
        break;
    case 3:
        m_departmentPage->refresh();
        break;
    case 4:
        m_historyPage->refresh();
        break;
    default:
        break;
    }
}

void MainWindow::refreshWelcomeStats()
{
    QSqlQuery query(DatabaseManager::instance().database());
    const QString sql = QStringLiteral(
                "SELECT (SELECT COUNT(*) FROM patient), "
                "(SELECT COUNT(*) FROM doctor), "
                "(SELECT COUNT(*) FROM department)");
    if (query.exec(sql) && query.next()) {
        m_statsLabel->setText(QStringLiteral("当前数据：患者 %1 人　·　医生 %2 人　·　科室 %3 个")
                              .arg(query.value(0).toInt())
                              .arg(query.value(1).toInt())
                              .arg(query.value(2).toInt()));
    } else {
        m_statsLabel->setText(QStringLiteral("数据统计加载失败：%1").arg(query.lastError().text()));
    }
}

void MainWindow::logout()
{
    QMessageBox box(QMessageBox::Question, QStringLiteral("退出登录"),
                    QStringLiteral("确定要退出当前账号并返回登录界面吗？"),
                    QMessageBox::NoButton, this);
    QPushButton *confirmButton = box.addButton(QStringLiteral("退出登录"), QMessageBox::AcceptRole);
    QPushButton *cancelButton = box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    box.setDefaultButton(cancelButton);
    box.exec();
    if (box.clickedButton() != confirmButton)
        return;

    DatabaseManager::instance().writeLog(m_userId, QStringLiteral("用户退出登录"));
    emit logoutRequested();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    DatabaseManager::instance().writeLog(m_userId, QStringLiteral("关闭系统"));
    QMainWindow::closeEvent(event);
}
