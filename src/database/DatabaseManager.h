
#pragma once

#include <QSqlDatabase>
#include <QString>

class DatabaseManager
{
public:
    DatabaseManager();

    bool connect();
    bool createTables();
    bool initializeDatabase();
    QSqlDatabase database() const;

private:
    QSqlDatabase m_database;
};
