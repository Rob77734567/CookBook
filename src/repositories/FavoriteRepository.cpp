
#include "FavoriteRepository.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

FavoriteRepository::FavoriteRepository(
    const QSqlDatabase &database
)
    : m_database(database)
{
}

bool FavoriteRepository::isFavorite(int recipeId) const
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        SELECT 1
        FROM favorites
        WHERE recipe_id = :recipeId
    )");

    query.bindValue(":recipeId", recipeId);

    if (!query.exec()) {
        qCritical() << "Favorite check error:"
                    << query.lastError().text();
        return false;
    }

    return query.next();
}

bool FavoriteRepository::add(int recipeId)
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        INSERT OR IGNORE INTO favorites (recipe_id)
        VALUES (:recipeId)
    )");

    query.bindValue(":recipeId", recipeId);

    if (!query.exec()) {
        qCritical() << "Add favorite error:"
                    << query.lastError().text();
        return false;
    }

    return true;
}

bool FavoriteRepository::remove(int recipeId)
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        DELETE FROM favorites
        WHERE recipe_id = :recipeId
    )");

    query.bindValue(":recipeId", recipeId);

    if (!query.exec()) {
        qCritical() << "Remove favorite error:"
                    << query.lastError().text();
        return false;
    }

    return true;
}
