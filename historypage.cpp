#include "historypage.h"
#include "dbmanager.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 12, 18, 16);
    layout->setSpacing(8);

    QToolBar *toolBar = new QToolBar(this);
    toolBar->setMovable(false);
    toolBar->setFloatable(false);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("按用户或操作内容查询"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setFixedWidth(260);

    QPushButton *searchButton = new QPushButton(QStringLiteral("查询"), this);
    searchButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    toolBar->addWidget(m_searchEdit);
    toolBar->addWidget(searchButton);
    toolBar->addWidget(refreshButton);
    layout->addWidget(toolBar);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    layout->addWidget(m_statusLabel);

    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("dataView"));
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setHighlightSections(false);
    layout->addWidget(m_view, 1);

    m_model = new QSqlQueryModel(this);
    m_view->setModel(m_model);

    connect(searchButton, &QPushButton::clicked, this, [this]() { refresh(); });
    connect(refreshButton, &QPushButton::clicked, this, [this]() {
        m_searchEdit->clear();
        refresh();
    });
    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() { refresh(); });

    refresh();
}

void HistoryPage::refresh()
{
    QString keyword = m_searchEdit->text().trimmed();
    keyword.replace(QLatin1Char('\''), QStringLiteral("''"));

    QString sql = QStringLiteral(
                "SELECT h.id, IFNULL(u.fullname, '系统') AS user_name, h.event, "
                "DATE_FORMAT(h.timestamp, '%Y-%m-%d %H:%i:%s') AS time_text "
                "FROM history h LEFT JOIN users u ON h.user_id = u.id ");
    if (!keyword.isEmpty())
        sql += QStringLiteral("WHERE u.fullname LIKE '%%1%' OR h.event LIKE '%%1%' ").arg(keyword);
    sql += QStringLiteral("ORDER BY h.id DESC LIMIT 300");

    QSqlQuery query(DatabaseManager::instance().database());
    if (!query.exec(sql)) {
        m_statusLabel->setText(QStringLiteral("查询操作记录失败：%1").arg(query.lastError().text()));
        return;
    }

    m_model->setQuery(query);
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("操作用户"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("操作内容"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("操作时间"));

    QHeaderView *header = m_view->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(1, QHeaderView::Fixed);
    header->setSectionResizeMode(2, QHeaderView::Stretch);
    header->setSectionResizeMode(3, QHeaderView::Fixed);
    m_view->setColumnWidth(1, 130);
    m_view->setColumnWidth(3, 180);

    const int count = m_model->rowCount();
    m_statusLabel->setStyleSheet(QStringLiteral("color: #4a5a70;"));
    if (count == 0 && !keyword.isEmpty())
        m_statusLabel->setText(QStringLiteral("未找到与“%1”相关的操作记录。").arg(m_searchEdit->text().trimmed()));
    else if (count == 0)
        m_statusLabel->setText(QStringLiteral("暂无操作记录。"));
    else
        m_statusLabel->setText(QStringLiteral("显示最近 %1 条操作记录（最多 300 条）。").arg(count));
}
