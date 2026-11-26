#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QSqlDatabase>
#include <QString>

// 数据库访问单例：负责建立 MySQL 连接、记录操作日志。
class DatabaseManager
{
public:
    static DatabaseManager &instance();

    bool openDatabase();
    void closeDatabase();

    QSqlDatabase database() const;
    QString lastError() const;
    QString connectionInfo() const;

    bool writeLog(int userId, const QString &event);

    static QString hashPassword(const QString &plain);

private:
    DatabaseManager();

    QSqlDatabase m_db;
    QString m_lastError;
    QString m_connectionInfo;
};

#endif // DBMANAGER_H
