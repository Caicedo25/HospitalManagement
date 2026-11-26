#include "dbmanager.h"

#include <QCryptographicHash>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const char *kDefaultHost = "127.0.0.1";
const char *kDefaultPort = "3306";
const char *kDefaultDatabase = "hospital_db";
const char *kDefaultUser = "root";
const char *kDefaultPassword = "Liu898250228";
const char *kConnectionName = "hospital_connection";
}

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager manager;
    return manager;
}

DatabaseManager::DatabaseManager()
{
}

bool DatabaseManager::openDatabase()
{
    // 允许通过环境变量临时覆盖连接参数，便于演示“数据库连接失败”等异常场景。
    const QString host = qEnvironmentVariable("HOSPITAL_DB_HOST", QString::fromLatin1(kDefaultHost));
    const QString portText = qEnvironmentVariable("HOSPITAL_DB_PORT", QString::fromLatin1(kDefaultPort));
    const QString databaseName = qEnvironmentVariable("HOSPITAL_DB_NAME", QString::fromLatin1(kDefaultDatabase));
    const QString user = qEnvironmentVariable("HOSPITAL_DB_USER", QString::fromLatin1(kDefaultUser));
    const QString password = qEnvironmentVariable("HOSPITAL_DB_PASSWORD", QString::fromLatin1(kDefaultPassword));

    m_connectionInfo = QString("%1:%2 / %3").arg(host, portText, databaseName);

    if (!QSqlDatabase::isDriverAvailable("QMYSQL")) {
        m_lastError = QStringLiteral("QMYSQL 驱动插件不可用，请检查 plugins/sqldrivers/qsqlmysql.dll 是否已部署。");
        return false;
    }

    bool portOk = false;
    const int port = portText.toInt(&portOk);

    if (QSqlDatabase::contains(kConnectionName))
        m_db = QSqlDatabase::database(kConnectionName, false);
    else
        m_db = QSqlDatabase::addDatabase("QMYSQL", kConnectionName);

    m_db.setHostName(host);
    m_db.setPort(portOk ? port : 3306);
    m_db.setDatabaseName(databaseName);
    m_db.setUserName(user);
    m_db.setPassword(password);
    m_db.setConnectOptions("MYSQL_OPT_CONNECT_TIMEOUT=5");

    m_lastError.clear();
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text().trimmed();
        if (m_lastError.isEmpty())
            m_lastError = QStringLiteral("驱动未返回具体错误信息。");
        return false;
    }

    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("SET NAMES utf8"))) {
        m_lastError = query.lastError().text().trimmed();
        m_db.close();
        return false;
    }
    return true;
}

void DatabaseManager::closeDatabase()
{
    if (m_db.isOpen())
        m_db.close();
}

QSqlDatabase DatabaseManager::database() const
{
    return m_db;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

QString DatabaseManager::connectionInfo() const
{
    return m_connectionInfo;
}

bool DatabaseManager::writeLog(int userId, const QString &event)
{
    if (!m_db.isOpen())
        return false;

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("INSERT INTO history (user_id, event) VALUES (?, ?)"));
    if (userId > 0)
        query.addBindValue(userId);
    else
        query.addBindValue(QVariant(QVariant::Int));
    query.addBindValue(event);
    return query.exec();
}

QString DatabaseManager::hashPassword(const QString &plain)
{
    return QString::fromLatin1(
                QCryptographicHash::hash(plain.toUtf8(), QCryptographicHash::Sha256).toHex());
}
